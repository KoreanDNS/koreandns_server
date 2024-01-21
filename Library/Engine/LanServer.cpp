#include "stdafx.h"

#include <iostream>
#include <process.h>
#include <WS2tcpip.h>

#include "LanServer.h"
#include "SystemLog.h"

#pragma comment (lib, "ws2_32.lib")

#define CREATE_SESSION_ID(INDEX, SESSIONID) (((SESSIONID) << ((8)*(2))) | (INDEX))

LanServer::LanServer()
{
}

LanServer::~LanServer()
{
}

void LanServer::Init(SOCKET ListenSocket, int iWorkerThread, int iMaxUser)
{
	_ListenSocket = ListenSocket;
	_iWorkerThread = iWorkerThread;
	_iMaxUser = iMaxUser;
	_ui64SessionCount = 0;

	_lMonitor_AcceptTPS = 0;
	_lMonitor_AcceptTotal = 0;
	_lMonitor_RecvPacketTPS = 0;
	_lMonitor_SendPacketTPS = 0;
	_lMonitor_AcceptNow = 0;

	Packet::ObjectPool();
}

void LanServer::Start(SOCKET ListenSocket, int iWorkerThread, int iMaxUser)
{
	Init(ListenSocket, iWorkerThread, iMaxUser);
	InitThreadSetting();
}

void LanServer::Stop()
{
	if (_ListenSocket)
		closesocket(_ListenSocket);

	int iCount = _iWorkerThread;
	int i;
	for (i = 0; i < iCount; i++)
		PostQueuedCompletionStatus(_hIOPort, 0, NULL, nullptr);

	WaitForMultipleObjects(iCount, _hThread, TRUE, INFINITE);

	for (i = 0; i < iCount; i++)
		CloseHandle(_hThread[i]);
	CloseHandle(_hThread[i]);

	WSACleanup();
}

void LanServer::Disconnect(const UINT64 ui64SessionID)
{
	Session* pSession;
	if (FindSession(ui64SessionID, &pSession))
	{
		pSession->_bCancelIoExFlag = true;
		shutdown(pSession->socket_, SD_BOTH);
		CancelIoEx((HANDLE)pSession->socket_, NULL);
	}
}

UINT64 LanServer::GetClientCount()
{
	return _ui64SessionCount;
}

void LanServer::SendPacket(const UINT64 ui64SessionID, Packet* packet)
{
	Session* pSession;
	if (FindSession(ui64SessionID, &pSession))
	{
		if (pSession->_bCancelIoExFlag)
			return;

		/******************************************************************************************************************************************************************
		// AddRef가 Enqueue 기준으로 밑에 있냐 위에 있냐에 따라서 결과(버그)가 달라질 수 있다.
		// 1. AddRef()가 Enqueue 위에 있으면 정상적으로 동작
		// 2. AddRef()가 Enqueue 밑에 있으면 버그 발생
		// 버그 발생 이유 : (1)패킷이 Recv완료 통지가 발생하여 SendPaket에 도착하여 Enqueue에 넣었고 SendPost를 하였다.
		// 그리고 RecvPost를 하였고, Recv완료 통지랑 Send완료 통지가 올 것이고 Recv완료 통지에서 (2)패킷이 SendPaket에 도착하여 Enqueue에 내용을 넣었다.
		// 그리고 Ref를 하기전에 다른 스레드 Send 완료 통지에서 (1)패킷을 반납하고 SendPost를 해서 (2)패킷이 Enqueue에 넣은 내용을 보냈다.
		// 그리고 Send 완료 통지가 Ref를 1감소하고 반납을 하였다. 그 다음 아까전에~ 수행하였던 Recv완료 통지에서 (2)패킷이 Enqueue 다음에 Ref 1증가를 해서 다시 1이 되었다.
		// 그리고 마지막에 Ref를 차감하여 반납했지만 또 반납해서 똑같은 패킷이 2개가 되었다.
		// 똑같은 패킷이 다른 세션에서 2개 할당해서 2개가 동시에 Enqueue하거나 Dequeue하거나 하는 시점이 되거나..
		// 여러가지 문제로 인해서 크래쉬가 발생할 수도 있고, 다양한 버그가 나올 가능성이 충분히 존재한다.
		********************************************************************************************************************************************************************/
		ListQueueLF<Packet*>* pSendQ = &pSession->send_queue_;
		if (eSendQLimit::FULL < pSendQ->GetUseSize() + 1)
		{
			SYSTEM_LOG(SystemLog::kLogLevelFatal, "SessionID [%I64d] SendQ Size [%d]", ui64SessionID, pSendQ->GetUseSize());
			Disconnect(ui64SessionID);
			return;
		}

		packet->SetHeader_CustomShort(packet->GetPacketPayloadSize());
		packet->AddRef();
		//InterlockedIncrement(&pSession->_lIOCount);
		pSendQ->Enqueue(packet);
		SendPost(pSession);
		//PostQueuedCompletionStatus(_hIOPort, 1, (ULONG_PTR)pSession, &pSession->_SendPostOverLapped);
	}
}

void LanServer::InitThreadSetting()
{
	//초기 셋팅
	const int iMaxUser = _iMaxUser;
	_SessionArray = new Session[iMaxUser];

	for (WORD i = 0; i < iMaxUser; i++)
	{
		_SessionArray[i]._lIOCount = 0;
		_SessionIndexStack.push(i);
	}

	// IOCP 셋팅
	_hIOPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);

	// 워커스레드 생성
	int iWorkerThread = _iWorkerThread;
	int i;

	for (i = 0; i < iWorkerThread; i++)
		_hThread[i] = (HANDLE)_beginthreadex(NULL, 0, WorkerThread, this, 0, NULL);
	_hThread[i] = (HANDLE)_beginthreadex(NULL, 0, AcceptThread, this, 0, NULL);
}

void LanServer::SendPost(Session* pSession)
{
	//보낼 수 있는 상황이라면..
SENDPOST_INIT:
	if (pSession->_bCancelIoExFlag)
		return;

	if (TRUE == InterlockedCompareExchange(&pSession->_ulSendFlag, TRUE, FALSE))
		return;

	/************************************************************************************************************************************************
	// 보낼 데이터가 없었는데 있는 경우
	// 보낼 수 있는 상황인데 사이즈가 0인지 체크를 해서 보낼 수 없다면 안 보내야 한다.
	// 하지만 다시 사이즈를 한번 더 체크를 하는 이유는 멀티 태스킹 환경에서 다른 스레드가 즉 -> Recv완료 통지쪽에서 SendQ에 Enqueue를 하는 시점이면
	// 그 시점에 보낼 수 있는 상황이 되기 때문에 다시 보내는 역할을 해야 한다.
	// goto문 의도는 보내는 중 Flag를 다시 true로 변경하기 위해서 그리고 다른 스레드와 다시 누가 먼저 쓸지 경쟁을 해야 하므로..
	/************************************************************************************************************************************************/
	ListQueueLF<Packet*>* pCSendQ = &pSession->send_queue_;
	int iUseSize = pCSendQ->GetUseSize();
	if (iUseSize <= 0)
	{
		InterlockedExchange(&pSession->_ulSendFlag, false);
		if (0 == pCSendQ->GetUseSize()) return;
		else                            goto SENDPOST_INIT;
	}

	if (100 < iUseSize)
		iUseSize = 100;

	const int constiUseSize = iUseSize;

	//보낼 데이터가 존재한다면
	Packet* packet[100];
	for (int i = 0; i < constiUseSize; i++)
	{
		pCSendQ->Dequeue(&packet[i]);
		pSession->_CSendSaveStack.push(packet[i]);
	}

	WSABUF wsaBuf[100];
	int iwsaIndex;
	for (iwsaIndex = 0; iwsaIndex < constiUseSize; iwsaIndex++)
	{
		wsaBuf[iwsaIndex].buf = packet[iwsaIndex]->GetFrontBufferPtr();
		wsaBuf[iwsaIndex].len = packet[iwsaIndex]->GetPacketSize();
	}

	DWORD dwNumberOfByteSend;
	OVERLAPPED* pSendOverLapped = &pSession->_SendOverLapped;
	memset(pSendOverLapped, 0, sizeof(OVERLAPPED));

	InterlockedIncrement(&pSession->_lIOCount);
	if (WSASend(pSession->socket_, wsaBuf, iwsaIndex, &dwNumberOfByteSend, 0, pSendOverLapped, NULL))
	{
		const int iWSAGetLastError = WSAGetLastError();
		if (iWSAGetLastError != WSA_IO_PENDING)
		{
			if (WSAENOBUFS == iWSAGetLastError)
				SYSTEM_LOG(SystemLog::kLogLevelFatal, "SendPost");

			//메모리 부족으로 생기는 에러가 있다고 했다 그것도 나중에 처리 필수..
			shutdown(pSession->socket_, SD_BOTH);

			if (0 == InterlockedDecrement(&pSession->_lIOCount))
				Release(pSession);
		}
	}
	if (pSession->_bCancelIoExFlag)
		Disconnect(pSession->session_id_);
}

void LanServer::RecvPost(Session* pSession)
{
	if (pSession->_bCancelIoExFlag)
		return;

	WSABUF wsaBuf[2];
	int iwsaCount = 1;

	if (pSession->_bRecvZeroByte)
	{
		pSession->_bRecvZeroByte = false;

		StreamSQ* pCRecvQ = &pSession->recv_queue_;
		wsaBuf[0].buf = pCRecvQ->GetWriteBufferPtr();
		wsaBuf[0].len = pCRecvQ->GetNotBrokenPutSize();

		if (wsaBuf[0].len < (ULONG)pCRecvQ->GetFreeSize())
		{
			wsaBuf[1].buf = pCRecvQ->GetBufferPtr();
			wsaBuf[1].len = pCRecvQ->GetFreeSize() - wsaBuf[0].len;
			iwsaCount = 2;
		}
	}
	else
	{
		pSession->_bRecvZeroByte = true;

		wsaBuf[0].buf = NULL;
		wsaBuf[0].len = 0;
	}

	DWORD dwFlag = 0;

	OVERLAPPED* pOverLapped = &pSession->_RecvOverLapped;
	memset(pOverLapped, 0, sizeof(OVERLAPPED));

	InterlockedIncrement(&pSession->_lIOCount);
	if (WSARecv(pSession->socket_, wsaBuf, iwsaCount, NULL, &dwFlag, pOverLapped, NULL))
	{
		const int iWSAGetLastError = WSAGetLastError();
		if (iWSAGetLastError != WSA_IO_PENDING)
		{
			if (WSAENOBUFS == iWSAGetLastError)
				SYSTEM_LOG(SystemLog::kLogLevelFatal, "RecvPost");

			//에러..(소켓이 끊어졌을 수도 있고, 메모리 부족으로 일어날 수도 있다.)
			shutdown(pSession->socket_, SD_BOTH);

			if (0 == InterlockedDecrement(&pSession->_lIOCount))
				Release(pSession);
		}
	}
	if (pSession->_bCancelIoExFlag)
		Disconnect(pSession->session_id_);
}

unsigned int WINAPI LanServer::AcceptThread(PVOID param)
{
	((LanServer*)param)->OnAcceptThread();
	return 0;
}

void LanServer::OnAcceptThread()
{
	while (1)
	{
		Session* pSession = CreateSession();
		if (!pSession)
			break;

		CreateIoCompletionPort((HANDLE)pSession->socket_, _hIOPort, (ULONG_PTR)pSession, 0);

		OnClientJoin(pSession->session_id_);

		RecvPost(pSession);
		if (0 == InterlockedDecrement(&pSession->_lIOCount))
			Release(pSession);
	}
}

unsigned int WINAPI LanServer::WorkerThread(PVOID param)
{
	((LanServer*)param)->OnWorkerThread();
	return 0;
}

void LanServer::OnWorkerThread()
{
	while (1)
	{
		DWORD dwTransFerred = 0;
		Session* pSession = NULL;
		OVERLAPPED* OverLapped = NULL;

		GetQueuedCompletionStatus(_hIOPort, &dwTransFerred, (PULONG_PTR)&pSession, &OverLapped, INFINITE);

		if (0 == dwTransFerred && NULL == OverLapped)
		{
			//IOCP 자체적으로 에러 스레드 종료시켜야 함
			break;
		}

		if (OverLapped == &pSession->_RecvOverLapped)
		{
			if (0 == dwTransFerred && false == pSession->_bRecvZeroByte)
			{
				shutdown(pSession->socket_, SD_BOTH);
			}
			else
			{
				NetProcRecv(pSession, dwTransFerred);
				RecvPost(pSession);
			}
		}
		else if (OverLapped == &pSession->_SendOverLapped)
		{
			if (0 == dwTransFerred)
			{
				shutdown(pSession->socket_, SD_BOTH);
			}
			else
			{
				NetProcSend(pSession, dwTransFerred);
				/************************************************************************************************************************************************/
				// Send완료 통지쪽에 SendPost 있는 이유는 Recv완료통지쪽에서 보낼 데이터를 보내고 다시 Recv완료 통지가 오기를 기다리는데,
				// 그 시점에 Send완료 통지쪽에서 다시 보낼 수 있도록 플래그를 변경하기도 전에, Recv완료 통지가 먼저 다시 도착을 하여 보낼 데이터를 보내려고
				// 시도하지만 플래그가 보낼 수 없으므로 그 시점에 보낼 수가 없게 된다. 그러면 Send완료 통지쪽에 SendPost 호출 코드가 없으면 한텀 쉬는꼴이 되어 버린다.
				// 그래서 Send완료통지쪽에 SendPost를 넣었다.
				/************************************************************************************************************************************************/
				SendPost(pSession);
			}
		}

		if (0 == InterlockedDecrement(&pSession->_lIOCount))
			Release(pSession);
	}
}

LanServer::Session* LanServer::CreateSession()
{
	SOCKADDR_IN SockAddr;
	int iSockAddrLen = sizeof(SockAddr);
	SOCKET ClientSock = accept(_ListenSocket, (SOCKADDR*)&SockAddr, &iSockAddrLen);
	if (INVALID_SOCKET == ClientSock)
	{
		//종료 유도 하도록..
		return NULL;
	}

	WORD wIndex;
	if (_SessionIndexStack.pop(&wIndex))
	{
		InterlockedIncrement(&_lMonitor_AcceptTPS);
		InterlockedIncrement(&_lMonitor_AcceptTotal);
		InterlockedIncrement(&_lMonitor_AcceptNow);

		Session* pSession = &_SessionArray[wIndex];
		pSession->socket_ = ClientSock;

		UINT64 ui64SessionID = ++_ui64SessionCount;
		pSession->session_id_ = CREATE_SESSION_ID(wIndex, ui64SessionID); //왼쪽 6바이트 세션 아이디, 오른쪽 2바이트 배열 인덱스
		InterlockedIncrement(&pSession->_lIOCount);
		pSession->_ulSendFlag = FALSE;
		pSession->_bCancelIoExFlag = FALSE;
		pSession->_bRecvZeroByte = FALSE;

		WCHAR szIP[16];
		InetNtop(AF_INET, &SockAddr.sin_addr, szIP, 16);
		wmemcpy(pSession->_szIP, szIP, 16);
		pSession->_szIP[16] = '\0';

		return pSession;
	}

	return NULL;
}

void LanServer::Release(Session* pSession)
{
	WORD wIndex = WORD(pSession->session_id_);
	if (wIndex < _iMaxUser)
	{
		OnClientLeave(pSession->session_id_);
		closesocket(pSession->socket_);
		InterlockedDecrement(&_lMonitor_AcceptNow);

		Packet* packet;
		ListQueueLF<Packet*>* pCSendQ = &pSession->send_queue_;
		while (pCSendQ->Dequeue(&packet))
			Packet::Free(packet);

		ArrayStack<Packet*>* pCSendSaveStack = &pSession->_CSendSaveStack;
		while (pCSendSaveStack->pop(&packet))
			Packet::Free(packet);

		pSession->recv_queue_.ResetReadAndWritePos();
		_SessionIndexStack.push(wIndex);
	}
}

void LanServer::NetProcRecv(Session* pSession, const DWORD dwTransFerred)
{
	if (dwTransFerred)
	{
		StreamSQ* pCRecvQ = &pSession->recv_queue_;
		pCRecvQ->MoveWritePos(dwTransFerred);
		const int iHeaderLen = 2;
		int RecvUseSize = pCRecvQ->GetUseSize();

		while (1)
		{
			if (RecvUseSize < iHeaderLen)
				return;

			//...마샬링 과정
			char szPayLoadSize[2];
			pCRecvQ->Peek(szPayLoadSize, 2);
			const WORD wPayLoadSize = *(WORD*)&szPayLoadSize;

			if (RecvUseSize < iHeaderLen + wPayLoadSize)
				return;

			Packet* packet = Packet::Alloc();

			InterlockedIncrement(&_lMonitor_RecvPacketTPS);

			pCRecvQ->RemoveData(iHeaderLen);
			pCRecvQ->Dequeue(packet->GetPayloadBufferPtr(), wPayLoadSize);
			packet->MoveWritePos(wPayLoadSize);
			packet->MoveReadPos(5);

			OnRecv(pSession->session_id_, packet);

			RecvUseSize -= (iHeaderLen + wPayLoadSize);
			Packet::Free(packet);
		}
	}
}

void LanServer::NetProcSend(Session* pSession, const DWORD dwTransFerred)
{
	Packet* packet;
	ArrayStack<Packet*>* pCSendSaveStack = &pSession->_CSendSaveStack;

	while (pCSendSaveStack->pop(&packet))
	{
		InterlockedIncrement(&_lMonitor_SendPacketTPS);
		Packet::Free(packet);
	}

	OnSend(pSession->session_id_, dwTransFerred);
	InterlockedExchange(&pSession->_ulSendFlag, FALSE);
}

bool LanServer::FindSession(const UINT64 ui64SessionID, Session** pSession)
{
	const WORD wIndex = WORD(ui64SessionID);
	if (wIndex < _iMaxUser)
	{
		*pSession = &_SessionArray[wIndex];
		return true;
	}

	return false;
}

void LanServer::FindIP(const UINT64 ui64SessionID, WCHAR** pOutszIP)
{
	Session* pSession;
	if (FindSession(ui64SessionID, &pSession))
	{
		*pOutszIP = pSession->_szIP;
	}
}

void LanServer::Monitor()
{
	wprintf(L"========================================================");
	wprintf(L"ConnectSession : %lld \n", _ui64SessionCount); //세션 만들때
	wprintf(L"Accept TPS : %d \n", _lMonitor_AcceptTPS);
	wprintf(L"Accept Now : %d \n", _lMonitor_AcceptNow);
	wprintf(L"Accept Total : %d \n", _lMonitor_AcceptTotal);
	wprintf(L"SendPacket TPS : %d \n", _lMonitor_SendPacketTPS); //확인이 애매해서 보류해도 됨
	wprintf(L"RecvPacket TPS : %d \n", _lMonitor_RecvPacketTPS);
	wprintf(L"PacketPool Use : %d \n", Packet::GetUseCount());
	wprintf(L"PacketPool Alloc : %d \n", Packet::GetAllocCount());
	wprintf(L"========================================================");

	//출력 후 초기화
	_lMonitor_AcceptTPS = 0;
	_lMonitor_RecvPacketTPS = 0;
	_lMonitor_SendPacketTPS = 0;
}