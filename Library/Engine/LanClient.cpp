#include "LanClient.h"

#include <WS2tcpip.h>
#include <process.h>

#include "SystemLog.h"

#pragma comment (lib, "ws2_32.lib")
LanClient::LanClient()
{
}

LanClient::~LanClient()
{
}

void LanClient::Start(WCHAR* pConnectIP, int iConnectPort, int iWorkerThread, int iNagle, int iSendZeroBuf)
{
  Init(pConnectIP, iConnectPort, iWorkerThread, iNagle, iSendZeroBuf);
  InitThreadSetting();
}

void LanClient::Stop()
{
  int iCount = _iWorkerThread;
  int i;
  for (i = 0; i<iCount; i++)
    PostQueuedCompletionStatus(_hIOPort, 0, NULL, NULL);

  WaitForMultipleObjects(iCount, _hThread, TRUE, INFINITE);

  for (i = 0; i<iCount; i++)
    CloseHandle(_hThread[i]);
  CloseHandle(_hThread[i]);

  WSACleanup();
}

void LanClient::Disconnect()
{
  _Session._bCancelIoExFlag = true;
  shutdown(_Session._Socket, SD_BOTH);
  CancelIoEx((HANDLE)_Session._Socket, NULL);
}

void LanClient::SendPacket(Packet* pCPacket)
{
  if (_bConnectFlag)
  {
    stSESSION* pSession = &_Session;
    if (pSession->_bCancelIoExFlag)
      return;
    /******************************************************************************************************************************************************************
    // addRef가 Enqueue 기준으로 밑에 있냐 위에 있냐에 따라서 결과(버그)가 달라질 수 있다.
    // 1. addRef()가 Enqueue 위에 있으면 정상적으로 동작
    // 2. addRef()가 Enqueue 밑에 있으면 버그 발생
    // 버그 발생 이유 : (1)패킷이 Recv완료 통지가 발생하여 SendPaket에 도착하여 Enqueue에 넣었고 SendPost를 하였다.
    // 그리고 RecvPost를 하였고, Recv완료 통지랑 Send완료 통지가 올 것이고 Recv완료 통지에서 (2)패킷이 SendPaket에 도착하여 Enqueue에 내용을 넣었다.
    // 그리고 Ref를 하기전에 다른 스레드 Send 완료 통지에서 (1)패킷을 반납하고 SendPost를 해서 (2)패킷이 Enqueue에 넣은 내용을 보냈다.
    // 그리고 Send 완료 통지가 Ref를 1감소하고 반납을 하였다. 그 다음 아까전에~ 수행하였던 Recv완료 통지에서 (2)패킷이 Enqueue 다음에 Ref 1증가를 해서 다시 1이 되었다.
    // 그리고 마지막에 Ref를 차감하여 반납했지만 또 반납해서 똑같은 패킷이 2개가 되었다.
    // 똑같은 패킷이 다른 세션에서 2개 할당해서 2개가 동시에 Enqueue하거나 Dequeue하거나 하는 시점이 되거나..
    // 여러가지 문제로 인해서 크래쉬가 발생할 수도 있고, 다양한 버그가 나올 가능성이 충분히 존재한다.
    ********************************************************************************************************************************************************************/

    ListQueueLF<Packet*>* pSendQ = &pSession->_CSendQ;
    if (enSENDQ_FULL::FULL < pSendQ->GetUseSize() + 1)
    {
      SYSTEM_LOG(L"SendQ_FULL", SystemLog::LEVEL_ERROR, L"SendQ Size [%d]", pSendQ->GetUseSize());
      Disconnect();
      return;
    }

    pCPacket->SetHeader_CustomShort(pCPacket->GetPacketPayloadSize());
    pCPacket->addRef();
    //InterlockedIncrement(&pSession->_lIOCount);
    pSendQ->Enqueue(pCPacket);
    SendPost(pSession);
    //PostQueuedCompletionStatus(_hIOPort, 1, (ULONG_PTR)pSession, &pSession->_SendPostOverLapped);
  }
}

void LanClient::Init(WCHAR* pConnectIP, int iConnectPort, int iWorkerThread, int iNagle, int iSendZeroBuf)
{
  wmemcpy(_szConnectIP, pConnectIP, 16);
  _iConnectPort = iConnectPort;
  _iWorkerThread = iWorkerThread;
  _iNagle = iNagle;
  _iSendZeroBuf = iSendZeroBuf;

  _bConnectFlag = false;
  _hConnect = CreateEvent(NULL, TRUE, FALSE, NULL);
  SetEvent(_hConnect);

  _iSendZeroBuf = 0;
  _lMonitor_ConnectTPS = 0;
  _lMonitor_ConnectTotal = 0;
  _lMonitor_RecvPacketTPS = 0;
  _lMonitor_SendPacketTPS = 0;
  _lMonitor_ConnectNow = 0;
}

void LanClient::InitThreadSetting()
{
  //초기 셋팅
  _Session._lIOCount = 0;

  // IOCP 셋팅
  _hIOPort = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);

  int iWorkerThread = _iWorkerThread;
  // 워커스레드 생성
  int i;
  for (i = 0; i<iWorkerThread; i++)
    _hThread[i] = (HANDLE)_beginthreadex(NULL, 0, WorkerThread, this, 0, NULL);
  _hThread[i] = (HANDLE)_beginthreadex(NULL, 0, ConnectThread, this, 0, NULL);
}

void LanClient::SendPost(stSESSION* pSession)
{
  //보낼 수 있는 상황이라면..
SENDPOST_INIT:
  if (TRUE == InterlockedCompareExchange(&pSession->_ulSendFlag, TRUE, FALSE))
    return;

  if (pSession->_bCancelIoExFlag)
    return;

  /************************************************************************************************************************************************
  // 보낼 데이터가 없었는데 있는 경우
  // 보낼 수 있는 상황인데 사이즈가 0인지 체크를 해서 보낼 수 없다면 안 보내야 한다.
  // 하지만 다시 사이즈를 한번 더 체크를 하는 이유는 멀티 태스킹 환경에서 다른 스레드가 즉 -> Recv완료 통지쪽에서 SendQ에 Enqueue를 하는 시점이면
  // 그 시점에 보낼 수 있는 상황이 되기 때문에 다시 보내는 역할을 해야 한다.
  // goto문 의도는 보내는 중 Flag를 다시 true로 변경하기 위해서 그리고 다른 스레드와 다시 누가 먼저 쓸지 경쟁을 해야 하므로..
  /************************************************************************************************************************************************/
  ListQueueLF<Packet*>* pCSendQ = &pSession->_CSendQ;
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
  Packet* pCPacket[100];
  for (int i = 0; i<constiUseSize; i++)
  {
    pCSendQ->Dequeue(&pCPacket[i]);
    pSession->_CSendSaveStack.push(pCPacket[i]);
  }

  WSABUF wsaBuf[100];
  int iwsaIndex;
  for (iwsaIndex = 0; iwsaIndex<constiUseSize; iwsaIndex++)
  {
    wsaBuf[iwsaIndex].buf = pCPacket[iwsaIndex]->GetFrontBufferPtr();
    wsaBuf[iwsaIndex].len = pCPacket[iwsaIndex]->GetPacketSize();
  }

  DWORD dwNumberOfByteSend;
  OVERLAPPED* pSendOverLapped = &pSession->_SendOverLapped;
  memset(pSendOverLapped, 0, sizeof(OVERLAPPED));

  InterlockedIncrement(&pSession->_lIOCount);
  if (WSASend(pSession->_Socket, wsaBuf, iwsaIndex, &dwNumberOfByteSend, 0, pSendOverLapped, NULL))
  {
    const int iWSAGetLastError = WSAGetLastError();
    if (iWSAGetLastError != WSA_IO_PENDING)
    {
      if (WSAENOBUFS == iWSAGetLastError)
        SYSTEM_LOG(L"WSANOBUFS", SystemLog::LEVEL_ERROR, L"SendPost");

      //메모리 부족으로 생기는 에러가 있다고 했다 그것도 나중에 처리 필수..
      shutdown(pSession->_Socket, SD_BOTH);
      if (0 == InterlockedDecrement(&pSession->_lIOCount))
        Release(pSession);
    }
  }
  if (pSession->_bCancelIoExFlag)
    Disconnect();
}

void LanClient::RecvPost(stSESSION* pSession)
{
  if (pSession->_bCancelIoExFlag)
    return;

  WSABUF wsaBuf[2];
  int iwsaCount = 1;

  if (pSession->_bRecvZeroByte)
  {
    pSession->_bRecvZeroByte = false;

    CStreamSQ* pCRecvQ = &pSession->_CRecvQ;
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
  if (WSARecv(pSession->_Socket, wsaBuf, iwsaCount, NULL, &dwFlag, pOverLapped, NULL))
  {
    const int iWSAGetLastError = WSAGetLastError();
    if (iWSAGetLastError != WSA_IO_PENDING)
    {
      if (WSAENOBUFS == iWSAGetLastError)
        SYSTEM_LOG(L"WSANOBUFS", SystemLog::LEVEL_ERROR, L"RecvPost");

      //에러..(소켓이 끊어졌을 수도 있고, 메모리 부족으로 일어날 수도 있다.)
      shutdown(pSession->_Socket, SD_BOTH);
      if (0 == InterlockedDecrement(&pSession->_lIOCount))
        Release(pSession);
    }
  }
  if (pSession->_bCancelIoExFlag)
    Disconnect();
}

unsigned int WINAPI LanClient::ConnectThread(PVOID param)
{
  ((LanClient*)param)->OnConnectThread();
  return 0;
}

void LanClient::OnConnectThread()
{
  while (1)
  {
    stSESSION* pSession = CreateSession();
    if (!pSession)
      continue;

    CreateIoCompletionPort((HANDLE)pSession->_Socket, _hIOPort, (ULONG_PTR)pSession, 0);

    OnEnterJoinServer();

    RecvPost(pSession);
    if (0 == InterlockedDecrement(&pSession->_lIOCount))
      Release(pSession);
  }
}

unsigned int WINAPI LanClient::WorkerThread(PVOID param)
{
  ((LanClient*)param)->OnWorkerThread();
  return 0;
}

void LanClient::OnWorkerThread()
{
  while (1)
  {
    DWORD dwTransFerred = 0;
    stSESSION* pSession = NULL;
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
        shutdown(pSession->_Socket, SD_BOTH);
      }
      else
      {
        netProc_Recv(pSession, dwTransFerred);
        RecvPost(pSession);
      }
    }
    else if (OverLapped == &pSession->_SendOverLapped)
    {
      if (0 == dwTransFerred)
      {
        shutdown(pSession->_Socket, SD_BOTH);
      }
      else
      {
        netProc_Send(pSession, dwTransFerred);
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

LanClient::stSESSION* LanClient::CreateSession()
{
  WaitForSingleObject(_hConnect, INFINITE);

  SOCKET ClientSocket;
  if (!_bConnectFlag)
  {
    ////소켓 생성
    ClientSocket = socket(AF_INET, SOCK_STREAM, 0);
    if (INVALID_SOCKET == ClientSocket)
    {
      //에러코드 정의..
      printf("socket invalid \n");
      goto CONNECT_ERROR;
    }
    
    //소켓 옵션 셋팅
    const int iZeroBuf = 0;
    setsockopt(ClientSocket, SOL_SOCKET, SO_RCVBUF, (char*)&iZeroBuf, sizeof(iZeroBuf));
    setsockopt(ClientSocket, IPPROTO_TCP, TCP_NODELAY, (char*)&_iNagle, sizeof(_iNagle));
    
    //소켓을 논블럭 소켓으로 변경
    u_long on = 1;
    if (SOCKET_ERROR == ioctlsocket(ClientSocket, FIONBIO, &on))
    {
      //에러코드 정의..
      printf("socket nonblock change error \n");
      goto CONNECT_ERROR;
    }
    
    //주소 구조체에 정보 기입
    SOCKADDR_IN SockAddr;
    SockAddr.sin_family = AF_INET;
    InetPton(AF_INET, _szConnectIP, &SockAddr.sin_addr);
    SockAddr.sin_port = htons(_iConnectPort);
    
    if (SOCKET_ERROR == connect(ClientSocket, (SOCKADDR*)&SockAddr, sizeof(SockAddr)))
    {
      if (WSAEWOULDBLOCK != WSAGetLastError())
      {
        printf("Connect Error \n");
        goto CONNECT_ERROR;
      }
    }
    
    //select 모델로 connect시 0.5초 ~ 1초사이에 반응이 있는지 확인한다.
    FD_SET WriteSet;
    timeval TimeVal;
    TimeVal.tv_sec = 1;
    TimeVal.tv_usec = 500000; //마이크로 세컨드 (백만이 1초) 0.5초
    
    FD_ZERO(&WriteSet);
    FD_SET(ClientSocket, &WriteSet);
    
    int iRetval = select(0, NULL, &WriteSet, NULL, &TimeVal); //0.5초 사이에 반응이 있었는지 확인한다.
    if (0 == iRetval || SOCKET_ERROR == iRetval)
    {
      //연결 실패
      printf("Connect Erorr \n");
      goto CONNECT_ERROR;
    }
    
    if (!FD_ISSET(ClientSocket, &WriteSet))
    {
      //연결 실패
      printf("Connect Erorr \n");
      goto CONNECT_ERROR;
    }
    
    // 연결 성공되었으면 이제 데이터를 보낼 수 있게 되었다.
    // 소켓을 다시 블럭 소켓으로 변경(작업을 편하게 하기 위해서...)
    on = 0;
    if (SOCKET_ERROR == ioctlsocket(ClientSocket, FIONBIO, &on))
    {
      printf("socket nonblock change error \n");
      goto CONNECT_ERROR;
    }
    
    ////////////////////////////////////////////////////////////////////////////////////////////////////
    _lMonitor_ConnectTPS++;
    _lMonitor_ConnectTotal++;
    InterlockedIncrement(&_lMonitor_ConnectNow);
    
    stSESSION* pSession = &_Session;
    pSession->_Socket = ClientSocket;
    
    InterlockedIncrement(&pSession->_lIOCount);
    pSession->_ulSendFlag = FALSE;
    pSession->_bCancelIoExFlag = FALSE;
    pSession->_bRecvZeroByte = FALSE;
    _bConnectFlag = true;
    
    ResetEvent(_hConnect);
    return pSession;
  }

CONNECT_ERROR:
  closesocket(ClientSocket);
  return NULL;
}

void LanClient::Release(stSESSION* pSession)
{
  OnLeaveServer();
  closesocket(pSession->_Socket);
  InterlockedDecrement(&_lMonitor_ConnectNow);

  Packet* pCPacket;
  ListQueueLF<Packet*>* pCSendQ = &pSession->_CSendQ;
  while (pCSendQ->Dequeue(&pCPacket))
    Packet::Free(pCPacket);

  ArrayStack<Packet*>* pCSendSaveStack = &pSession->_CSendSaveStack;
  while (pCSendSaveStack->pop(&pCPacket))
    Packet::Free(pCPacket);

  pSession->_CRecvQ.ClearBuffer();
  _bConnectFlag = false;
  SetEvent(_hConnect);
}

void LanClient::netProc_Recv(stSESSION* pSession, const DWORD dwTransFerred)
{
  if (dwTransFerred)
  {
    CStreamSQ* pCRecvQ = &pSession->_CRecvQ;
    pCRecvQ->MoveWritePos(dwTransFerred);
    const int iHeaderLen = 2;
    int RecvUseSize = pCRecvQ->GetUseSize();

    while (1)
    {
      if (RecvUseSize < iHeaderLen)
        return;

      char szPayLoadSize[2];
      pCRecvQ->Peek(szPayLoadSize, 2);
      const WORD wPayLoadSize = *(WORD*)&szPayLoadSize;
      //...마샬링 과정
      if (RecvUseSize < iHeaderLen + wPayLoadSize)
        return;

      Packet* pPacket = Packet::Alloc();

      InterlockedIncrement(&_lMonitor_RecvPacketTPS);

      pCRecvQ->RemoveData(iHeaderLen);
      pCRecvQ->Dequeue(pPacket->GetPayloadBufferPtr(), wPayLoadSize);
      pPacket->MoveWritePos(wPayLoadSize);
      pPacket->MoveReadPos(5);

      OnRecv(pPacket);

      RecvUseSize -= (iHeaderLen + wPayLoadSize);
      Packet::Free(pPacket);
    }
  }
}

void LanClient::netProc_Send(stSESSION* pSession, const DWORD dwTransFerred)
{
  Packet* pCPacket;
  ArrayStack<Packet*>* pCSendSaveStack = &pSession->_CSendSaveStack;

  while (pCSendSaveStack->pop(&pCPacket))
  {
    InterlockedIncrement(&_lMonitor_SendPacketTPS);
    Packet::Free(pCPacket);
  }

  OnSend(dwTransFerred);
  InterlockedExchange(&pSession->_ulSendFlag, FALSE);
}

void LanClient::Monitor()
{
  wprintf(L"========================================================");
  wprintf(L"Accept TPS : %d \n", _lMonitor_ConnectTPS);
  wprintf(L"Accept Now : %d \n", _lMonitor_ConnectNow);
  wprintf(L"Accept Total : %d \n", _lMonitor_ConnectTotal);
  wprintf(L"SendPacket TPS : %d \n", _lMonitor_SendPacketTPS); //확인이 애매해서 보류해도 됨
  wprintf(L"RecvPacket TPS : %d \n", _lMonitor_RecvPacketTPS);
  wprintf(L"PacketPool Use : %d \n", Packet::GetUseCount());
  wprintf(L"PacketPool Alloc : %d \n", Packet::GetAllocCount());
  wprintf(L"========================================================");

  //출력 후 초기화
  _lMonitor_ConnectTPS = 0;
  _lMonitor_RecvPacketTPS = 0;
  _lMonitor_SendPacketTPS = 0;
}