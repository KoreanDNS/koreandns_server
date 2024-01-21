#include "stdafx.h"

#include <WinSock2.h>
#include <WS2tcpip.h>
#include <process.h>
#include <ppl.h>
#include <concurrent_queue.h>
#include <vector>

#include "Packet.h"
#include "StreamSQ.h"
#include "Moniter.h"
#include "SystemLog.h"
#include "NetServer.h"

#pragma comment (lib, "ws2_32.lib")

#define CREATE_SESSION_ID(SESSION_ID, INDEX) (((SESSION_ID) << 16) | (INDEX))

HANDLE g_module_iocp = nullptr;

void NetServer::Disconnect(UINT64 session_id)
{
	Session* session = nullptr;
	if (FindSession(session_id, session))
	{
		// 여기서 io_count를 가장 먼저 증가 시킨후, 작업이 완료되면 차감시켜주는 이유는
		// 다른 쓰레드에서 세션을 반납하려고 Release 함수에 진입을 했는지 안 했는지 알 수가 없는 상황입니다.
		// 그래서, 안전하게 Disconnect & 세션 반납을 하기 위해서 작업이 들어가기 전 io_count를 올려주고 작업이 끝난 후 차감을 하는 방법을 선택하였습니다.

		if (1 == InterlockedIncrement(&session->io_count))
		{
			if (0 == InterlockedDecrement(&session->io_count))
				Release(session);

			return;
		}

		if (FALSE == session->release_flag)
		{
			if (session_id == session->session_id)
			{
				// CancelIoEx 함수를 사용하는 이유는
				// Client가 행이 걸려서 아무 응답이 없고
				// Server에서 주기적으로 Client로 패킷을 전달하게 된다면
				// TCP Buffer 공간, 송신 큐, 세션의 SendQ 공간이 가득차서 결국 접속을 끊어주도록 shutdown 함수를 호출하게 됩니다.
				// shutdown 함수 호출이 일어나면 결국 서버가 Client에 요청을 보내고 Client는 Server에게 응답을 전달해줘야 합니다.
				// 하지만, Client는 행이 걸려서 응답을 안 보내게 되고 결국 Client 연결을 끊어낼 수가 없습니다.
				// 그래서, CancelIoEx 함수를 이용하여 강제적으로 걸려있던 IO 작업을 모두 취소해서 세션 자원을 반납하게 했습니다.

				session->cancel_Io_ex_flag = true;
				::shutdown(session->socket, SD_BOTH);
				::CancelIoEx(reinterpret_cast<HANDLE>(session->socket), nullptr);
			}
		}

		if (0 == InterlockedDecrement(&session->io_count))
			Release(session);
	}
}

UINT64 NetServer::GetClientCount() const
{
	return m_session_count;
}

void NetServer::SendPacket(UINT64 session_id, Packet* packet)
{
	Session* session = nullptr;
	if (FindSession(session_id, session))
	{
		if (session->cancel_Io_ex_flag)
			return;

		// 여기서 io_count를 가장 먼저 증가 시킨후, 작업이 완료되면 차감시켜주는 이유는
		// 다른 쓰레드에서 세션을 반납하려고 Release 함수에 진입을 했는지 안 했는지 알 수가 없는 상황입니다.
		// 그래서, 안전하게 전송 및 세션 반납을 하기 위해서 작업이 들어가기 전 io_count를 올려주고 작업이 끝난 후 차감을 하는 방법을 선택하였습니다.

		if (1 == InterlockedIncrement(&session->io_count))
		{
			if (0 == InterlockedDecrement(&session->io_count))
				Release(session);

			return;
		}

		concurrency::concurrent_queue <Packet*>& send_queue = session->send_queue;
		if (kSendQueueLimit < send_queue.unsafe_size() + 1)
		{
			SYSTEM_LOG(SystemLog::kLogLevelFatal, "session_id [%I64d] Send_Queue Size [%d]", session_id, send_queue.unsafe_size());
			Disconnect(session_id);
			return;
		}

		if (FALSE == session->release_flag)
		{
			if (session_id == session->session_id)
			{
				/******************************************************************************************************************************************************************
				// AddRef가 Enqueue(push) 기준으로 밑에 있냐 위에 있냐에 따라서 결과(버그)가 달라질 수 있다.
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
				packet->Encode();
				packet->AddRef();
				//InterlockedIncrement(&pSession->_lIOCount);
				send_queue.push(packet);
				SendPost(session);
				//PostQueuedCompletionStatus(_hIOPort, 1, (ULONG_PTR)pSession, &pSession->_SendPostOverLapped);
			}
		}

		if (0 == InterlockedDecrement(&session->io_count))
			Release(session);
	}
}

void NetServer::SendAndStopPacket(UINT64 session_id, Packet* packet)
{
	Session* session = nullptr;
	if (FindSession(session_id, session))
	{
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
		if (1 == InterlockedIncrement(&session->io_count))
		{
			if (0 == InterlockedDecrement(&session->io_count))
				Release(session);

			return;
		}

		concurrency::concurrent_queue <Packet*>& send_queue = session->send_queue;
		if (kSendQueueLimit < send_queue.unsafe_size() + 1)
		{
			SYSTEM_LOG(SystemLog::kLogLevelFatal, "session_id [%I64d] SendQ Size [%d]", session_id, send_queue.unsafe_size());
			Disconnect(session_id);
			return;
		}

		if (FALSE == session->release_flag)
		{
			if (session_id == session->session_id)
			{
				if (FALSE == session->send_and_stop_flag)
				{
					packet->Encode();
					packet->AddRef();
					InterlockedIncrement(&session->io_count);
					session->send_and_stop_flag = TRUE;
					packet->SetDisconnectFlag(true);
					send_queue.push(packet);
					PostQueuedCompletionStatus(m_net_server_iocp, 1, reinterpret_cast<ULONG_PTR>(session), &session->send_post_overlapped);
				}
			}
		}

		if (0 == InterlockedDecrement(&session->io_count))
			Release(session);
	}
}

void NetServer::FindIP(UINT64 session_id, char*& ip_address) const
{
	Session* session = nullptr;
	if (FindSession(session_id, session))
		InetNtopA(AF_INET, &session->connection_address, ip_address, 16);
}

void NetServer::Initialize(SOCKET listen_socket, WORD worker_thread_count, WORD max_user_count)
{
	m_listen_socket			= listen_socket;
	m_worker_Thread_Count	= worker_thread_count;
	m_max_User				= max_user_count;
	m_session_count			= 0;
	m_multiple_thread_handles.resize(worker_thread_count);

	Packet::ObjectPool();
}

void NetServer::InitializeThreadSetting()
{
	//초기 셋팅
	m_array_session = new Session[m_max_User];

	for (int index = 0; index < m_max_User; ++index)
		m_array_session[index].io_count = 0;

	for (WORD index = 0; index < m_max_User; ++index)
		m_session_index.push(index);

	// IOCP 셋팅
	m_net_server_iocp = ::CreateIoCompletionPort(INVALID_HANDLE_VALUE, 0, 0, 0);

	// 워커스레드 생성
	int index = 0;
	for (; index < m_worker_Thread_Count; ++index)
		m_multiple_thread_handles[index] = reinterpret_cast<HANDLE>(::_beginthreadex(NULL, 0, WorkerThread, this, 0, NULL));

	m_multiple_thread_handles[index] = reinterpret_cast<HANDLE>(::_beginthreadex(NULL, 0, AcceptThread, this, 0, NULL));
}

void NetServer::SendPost(Session* session)
{
	//보낼 수 있는 상황이라면..
SENDPOST_INIT:
	if (session->cancel_Io_ex_flag)
		return;

	if (TRUE == InterlockedCompareExchange(&session->send_flag, TRUE, FALSE))
		return;

	/************************************************************************************************************************************************
	// 보낼 데이터가 없었는데 있는 경우
	// 보낼 수 있는 상황인데 사이즈가 0인지 체크를 해서 보낼 수 없다면 안 보내야 한다.
	// 하지만 다시 사이즈를 한번 더 체크를 하는 이유는 멀티 태스킹 환경에서 다른 스레드가 즉 -> Recv완료 통지쪽에서 SendQ에 Enqueue를 하는 시점이면
	// 그 시점에 보낼 수 있는 상황이 되기 때문에 다시 보내는 역할을 해야 한다.
	// goto문 의도는 보내는 중 Flag를 다시 true로 변경하기 위해서 그리고 다른 스레드와 다시 누가 먼저 쓸지 경쟁을 해야 하므로..
	/************************************************************************************************************************************************/

	concurrency::concurrent_queue <Packet*>& send_queue = session->send_queue;
	DWORD send_queue_use_size = static_cast<DWORD>(send_queue.unsafe_size());
	if (0 == send_queue_use_size)
	{
		InterlockedExchange(&session->send_flag, FALSE);
		if (0 == send_queue.unsafe_size())
			return;

		goto SENDPOST_INIT;
	}

#pragma TODO("100개 환경 설정에서 가져와서 셋팅하거나 그렇게 변경해야 될거로 보인다. 추후 수정하자")
	if (100 < send_queue_use_size)
		send_queue_use_size = 100;

	//보낼 데이터가 존재한다면
	Packet* packet[100];
	std::vector<Packet*>& temporary_storage_of_sent_packets = session->temporary_storage_of_sent_packets;
	temporary_storage_of_sent_packets.reserve(send_queue_use_size);

	for (DWORD index = 0; index < send_queue_use_size; ++index)
	{
		if (send_queue.try_pop(packet[index]))
			temporary_storage_of_sent_packets.emplace_back(packet[index]);
	}

	WSABUF wsa_buf[100];
	DWORD wsa_Index = 0;
	while (wsa_Index < send_queue_use_size)
	{
		wsa_buf[wsa_Index].buf = packet[wsa_Index]->GetBufferPtr();
		wsa_buf[wsa_Index].len = packet[wsa_Index]->GetPacketSize();

		++wsa_Index;
	}

	DWORD number_of_byte_send	= 0;
	OVERLAPPED* send_overlapped	= &session->send_overlapped;
	::memset(send_overlapped, 0, sizeof(OVERLAPPED));

	InterlockedIncrement(&session->io_count);
	if (::WSASend(session->socket, wsa_buf, wsa_Index, &number_of_byte_send, 0, send_overlapped, NULL))
	{
		int error_code = WSAGetLastError();
		if (error_code != WSA_IO_PENDING)
		{
			if (WSAENOBUFS == error_code || WSA_NOT_ENOUGH_MEMORY == error_code)
				SYSTEM_LOG(SystemLog::kLogLevelFatal, "SendPost");

			::shutdown(session->socket, SD_BOTH);
			if (0 == InterlockedDecrement(&session->io_count))
				Release(session);
		}
	}

	if (session->cancel_Io_ex_flag)
		Disconnect(session->session_id);
}

void NetServer::RecvPost(Session* session)
{
	if (session->cancel_Io_ex_flag)
		return;

	WSABUF wsa_buf[2];
	int wsa_count = 1;

	StreamSQ* recv_queue = &session->recv_queue;
	wsa_buf[0].buf = recv_queue->GetWriteBufferPtr();
	wsa_buf[0].len = recv_queue->GetNotBrokenPutSize();

	if (wsa_buf[0].len < static_cast<ULONG>(recv_queue->GetFreeSize()))
	{
		wsa_buf[1].buf = recv_queue->GetBufferPtr();
		wsa_buf[1].len = recv_queue->GetFreeSize() - wsa_buf[0].len;
		wsa_count = 2;
	}

	DWORD flag = 0;
	OVERLAPPED* overLapped = &session->recv_overlapped;
	memset(overLapped, 0, sizeof(OVERLAPPED));

	InterlockedIncrement(&session->io_count);
	if (::WSARecv(session->socket, wsa_buf, wsa_count, NULL, &flag, overLapped, NULL))
	{
		int error_code = WSAGetLastError();
		if (error_code != WSA_IO_PENDING)
		{
			if (WSAENOBUFS == error_code || WSA_NOT_ENOUGH_MEMORY == error_code)
				SYSTEM_LOG(SystemLog::kLogLevelFatal, "SendPost");

			// shutdown 함수 -> 세션 자원 반납할 때 closesocket 함수 호출 순으로 사용하는 이유는
			// shutdown 함수 호출을 하지 않고, closesocket을 바로 사용한다면 서버에 TimeWait이 남게 되어서 포트 부족 현상을 겪게 되는 것을 방지하기 위해서 사용했습니다.
			::shutdown(session->socket, SD_BOTH);
			InterlockedDecrement(&session->io_count);
		}
	}

	if (session->cancel_Io_ex_flag)
		Disconnect(session->session_id);
}

uint32_t WINAPI NetServer::AcceptThread(PVOID param)
{
	static_cast<NetServer*>(param)->OnAcceptThread();
	return 0;
}

void NetServer::OnAcceptThread()
{
	while (1)
	{
		Session*	session	= nullptr;
		LONG		result	= CreateSession(session);
		if (kResultInvalidSocket == result)
			break;

		if (kResultSuccess == result)
		{
			::CreateIoCompletionPort(reinterpret_cast<HANDLE>(session->socket), m_net_server_iocp, reinterpret_cast<ULONG_PTR>(session), 0);

			OnClientJoin(session->session_id, m_monitor.GetAcceptNow());
			RecvPost(session);

			// OnClientJoin 함수에서 패킷을 보낼 수도 있고, 안 보낼 수도 있지만
			// 만약 보낸다면? OnWorkThread에서 Send 통지가 먼저 도착하고 io_count 차감 결과 카운트가 0이 되어서 반납을 하게 됩니다.
			// 그래서, CreateSession 함수에서 io_count를 먼저 1증가 시켜두고, 작업을 다 끝냈다면 차감을 해주는 방법으로 앞의 문제점을 해결해 주었습니다.
			if (0 == InterlockedDecrement(&session->io_count))
				Release(session);
		}
	}
}

uint32_t WINAPI NetServer::WorkerThread(PVOID param)
{
	static_cast<NetServer*>(param)->OnWorkerThread();
	return 0;
}

void NetServer::OnWorkerThread()
{
	while (true)
	{
		DWORD		trans_ferred	= 0;
		Session*	session			= nullptr;
		OVERLAPPED*	overLapped		= nullptr;

		::GetQueuedCompletionStatus(m_net_server_iocp, &trans_ferred, reinterpret_cast<PULONG_PTR>(&session), &overLapped, INFINITE);

		if (0 == trans_ferred && nullptr == overLapped)
		{
			SYSTEM_LOG(SystemLog::kLogLevelFatal, "WorkerThread Error");
			break;
		}

		if (0 == trans_ferred)
		{
			::shutdown(session->socket, SD_BOTH);
		}
		else if (overLapped == &session->recv_overlapped)
		{
			NetProcRecv(session, trans_ferred);
			RecvPost(session);
		}
		else if (overLapped == &session->send_overlapped)
		{
			NetProcSend(session, trans_ferred);
			/************************************************************************************************************************************************/
			// Send완료 통지쪽에 SendPost 있는 이유는 Recv완료통지쪽에서 보낼 데이터를 보내고 다시 Recv완료 통지가 오기를 기다리는데,
			// 그 시점에 Send완료 통지쪽에서 다시 보낼 수 있도록 플래그를 변경하기도 전에, Recv완료 통지가 먼저 다시 도착을 하여 보낼 데이터를 보내려고
			// 시도하지만 플래그가 보낼 수 없으므로 그 시점에 보낼 수가 없게 된다. 그러면 Send완료 통지쪽에 SendPost 호출 코드가 없으면 한텀 쉬는꼴이 되어 버린다.
			// 그래서 Send완료통지쪽에 SendPost를 넣었다.
			/************************************************************************************************************************************************/
			SendPost(session);
		}
		else if (overLapped == &session->send_post_overlapped)
		{
			SendPost(session);
		}

		if (0 == InterlockedDecrement(&session->io_count))
			Release(session);
	}
}

LONG NetServer::CreateSession(Session*& session)
{
	SOCKADDR_IN sock_addr;
	int sock_addr_len = sizeof(sock_addr);
	SOCKET client_socket = ::accept(m_listen_socket, reinterpret_cast<SOCKADDR*>(&sock_addr), &sock_addr_len);

	if (INVALID_SOCKET == client_socket)
	{
		SYSTEM_LOG(SystemLog::kLogLevelFatal, "INVALID_SOCKET : %d", WSAGetLastError());
		return kResultInvalidSocket;
	}

	char ip_address[16];
	InetNtopA(AF_INET, &sock_addr.sin_addr, ip_address, 16);
	if (OnConnectionRequest(ip_address))
	{
		WORD session_index = 0;
		if (m_session_index.try_pop(session_index))
		{
			m_monitor.IncrementAccept();

			Session* temp_session	= &m_array_session[session_index];
			temp_session->socket	= client_socket;

			// 문제 1
			// io_count를 0에서 1로 증가시키는 이유로 유저 접속을 받았다면
			// Client에게 접속이 되었다고 패킷을 전달할 수 있습니다.
			// 패킷이 전달된 후 IOCP send 완료통지가 도착해서 작업이 다 끝난 후 io_count를 차감 결과 0이 된다면 세션을 반납하게 됩니다.
			// 그래서, 이러한 문제를 방지하기 위하여 가장 먼저 io_count를 증가 시킨 후 작업이 다 끝났다면 마지막에 차감시켜주도록 했습니다.

			// 문제 2
			// io_count를 release_flag 아래로 내려버린다면 세션 반납이 2번 일어나서 미정의 동작이 일어납니다.
			// 유저가 나가버린다면 A 쓰레드에서 io_count가 0이 되어서 Release 함수를 호출이 일어나고
			// 이 순간, 다른 유저가 나가버린 유저에게 패킷을 전달합니다.
			// 그리고 나가버린 유저의 IOCP 통지를 받게 되어서 B 쓰레드에서 Release 함수를 호출을 합니다.
			// A 쓰레드에서 세션을 반납합니다.
			// A 쓰레드의 CreateSession 함수에서 반납한 세션 인덱스를 가져와서 Session을 초기화를 합니다.
			// 이때, release_flag를 io_count보다 먼저 초기화를 해버린다면
			// B 쓰레드에서 반납을 할 수 있는 상태가 되어 버립니다.
			// 이런 일이 안 일어나도록 io_count를 먼저 1 증가 해주고, release_flag를 초기화 해줘야 합니다.
#pragma TODO("구조체를 클래스로 변경하고 멤버 변수를 내재화하는 게 깔끔해 보이지 않을까?")
			UINT64 session_id					= ++m_session_count;
			temp_session->session_id			= CREATE_SESSION_ID(session_id, session_index); //왼쪽 6바이트 세션 아이디, 오른쪽 2바이트 배열 인덱스
			InterlockedIncrement(&temp_session->io_count);
			temp_session->send_and_stop_flag	= FALSE;
			temp_session->send_flag				= FALSE;
			temp_session->release_flag			= FALSE;
			temp_session->cancel_Io_ex_flag		= FALSE;
			temp_session->connection_address	= sock_addr.sin_addr;

			session = temp_session;
			return kResultSuccess;
		}

		SYSTEM_LOG(SystemLog::kLogLevelFatal, "Session is Empty");
		closesocket(client_socket);
		return kResultFailed;
	}

	SYSTEM_LOG(SystemLog::kLogLevelFatal, "Deny Access.");
	closesocket(client_socket);
	return kResultFailed;
}

void NetServer::Release(Session* session)
{
	ReleaseInfo comperand_release{0, FALSE};
	ReleaseInfo exchange_release{0, TRUE};

	// session의 io_count와 release_flag를 확인하여 반납할 수 있는지 확인합니다.
	// io_count == 0, release_flag == FALSE이면 반납할 수 있는 상태입니다.
	// 반납할 수 있다면 최종적으로 release_flag를 TRUE로 변경합니다.
	if (*reinterpret_cast<LONG64*>(&comperand_release) != InterlockedCompareExchange64(reinterpret_cast<LONG64*>(session), *reinterpret_cast<LONG64*>(&exchange_release), *reinterpret_cast<LONG64*>(&comperand_release)))
		return;

	UINT64	session_id		= session->session_id;
	WORD	session_index	= static_cast<WORD>(session_id);
	if (session_index < m_max_User)
	{
		OnClientLeave(session_id, m_monitor.DecrementAcceptNow());
		::closesocket(session->socket);

		Packet* packet = nullptr;
		concurrency::concurrent_queue <Packet*>& sendQ = session->send_queue;
		while (sendQ.try_pop(packet))
			Packet::Free(packet);

		std::vector<Packet*>& temporary_storage_of_sent_packets = session->temporary_storage_of_sent_packets;
		for (Packet* current_packet : temporary_storage_of_sent_packets)
			Packet::Free(current_packet);

		temporary_storage_of_sent_packets.clear();

		session->recv_queue.ResetReadAndWritePos();
		m_session_index.push(session_index);
	}
}

void NetServer::NetProcRecv(Session* session, DWORD trans_ferred)
{
	StreamSQ& recv_queue = session->recv_queue;
	recv_queue.MoveWritePos(trans_ferred);
	UINT header_len		= Packet::GetHeaderLen();
	UINT recv_use_size	= recv_queue.GetUseSize();

	while (1)
	{
		if (recv_use_size < header_len)
			return;

#pragma TODO("현재는 패킷 암호화 방식을 XOR 이용하지만, 추후 blowfish 암호화 변경을 고려해보자.")
		//...마샬링 과정
		//Code(1byte) - Len(2byte) - Rand XOR Code(1byte) - CheckSum(1byte)
		//하나의 패킷이 완성 되었는지 판단
		char header_info[3];
		recv_queue.Peek(header_info, 3);
		WORD payload_size = *reinterpret_cast<WORD*>(&header_info[1]);
		if (kPayloadSizeLimit <= payload_size)
		{
			::shutdown(session->socket, SD_BOTH);
			return;
		}

		if (recv_use_size < header_len + payload_size)
			return;

		m_monitor.IncrementRecvPacketTPS();
		Packet* packet = Packet::Alloc();

		recv_queue.Dequeue(packet->GetBufferPtr(), header_len + payload_size);
		packet->MoveWritePos(payload_size);
		if (!packet->Decode())
		{
			::shutdown(session->socket, SD_BOTH);
			Packet::Free(packet);
			return;
		}

		OnRecv(session->session_id, packet);
		recv_use_size -= (header_len + payload_size);
		Packet::Free(packet);
	}
}

void NetServer::NetProcSend(Session* session, DWORD trans_ferred)
{
	UNREFERENCED_PARAMETER(trans_ferred);

	std::vector<Packet*>& temporary_storage_of_sent_packets	= session->temporary_storage_of_sent_packets;
	bool disconnecting_flag									= temporary_storage_of_sent_packets.back()->GetDisconnectFlag(); // 마지막 패킷 정보에 접속을 끊을 지 여부를 저장하고 있습니다.
	
	for (Packet* current_packet : temporary_storage_of_sent_packets)
	{
		m_monitor.IncrementSendPacketTPS();
		Packet::Free(current_packet);
	}
	temporary_storage_of_sent_packets.clear();

	if (disconnecting_flag)
		::shutdown(session->socket, SD_BOTH);
	else
		InterlockedExchange(&session->send_flag, FALSE);
}

bool NetServer::FindSession(UINT64 session_id, Session*& session) const
{
	WORD sessionIndex = static_cast<WORD>(session_id);
	if (sessionIndex < m_max_User)
	{
		session = &m_array_session[sessionIndex];
		return true;
	}

	return false;
}

void NetServer::Start(SOCKET listen_socket, WORD worker_thread_count, WORD max_user_count)
{
	Initialize(listen_socket, worker_thread_count, max_user_count);
	InitializeThreadSetting();
}

void NetServer::Stop() const
{
	if (m_listen_socket)
		::closesocket(m_listen_socket);

	int index = 0;
	for (; index < m_worker_Thread_Count; index++)
		::PostQueuedCompletionStatus(m_net_server_iocp, 0, NULL, nullptr);

	::WaitForMultipleObjects(m_worker_Thread_Count, &m_multiple_thread_handles[0], TRUE, INFINITE);

	for (HANDLE handle : m_multiple_thread_handles)
		::CloseHandle(handle);

	::WSACleanup();
}