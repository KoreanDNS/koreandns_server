#include "stdafx.h"

#include <WS2tcpip.h>
#include <process.h>

#include "MMOServer.h"
#include "SystemLog.h"

#include <thread>
#include <time.h>

#pragma comment (lib, "ws2_32.lib")

MMOServer::MMOServer()
{
}

MMOServer::~MMOServer()
{
}

void MMOServer::Start(SOCKET listen_socket, int worker_thread_count, int max_user_count, int aceept_deqeue_count, int recv_complete_packet_queue_size, int auth_thread_sleep, int game_thread_sleep, int send_thread_sleep)
{
	Initialize(listen_socket, worker_thread_count, max_user_count, aceept_deqeue_count, recv_complete_packet_queue_size, auth_thread_sleep, game_thread_sleep, send_thread_sleep);
	InitializeThreadSetting();
}

void MMOServer::Stop()
{
}

void MMOServer::Initialize(SOCKET listen_socket, int worker_thread_count, int max_user_count, int aceept_deqeue_count, int recv_complete_packet_queue_size, int auth_thread_sleep, int game_thread_sleep, int send_thread_sleep)
{
	server_configuration_.Initialize(worker_thread_count, max_user_count, aceept_deqeue_count, recv_complete_packet_queue_size, auth_thread_sleep, game_thread_sleep, send_thread_sleep);

	listen_socket_ = listen_socket;
	white_ip_type_ = kFreeMode;

	in_addr addr;
	if (0 < ::inet_pton(AF_INET, "127.0.0.1", &addr))
		white_ip_.emplace(addr.s_addr, false);

	iocp_port_ = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
}

void MMOServer::InitializeThreadSetting()
{
	//초기 셋팅
	for (int i = 0; i < server_configuration_.GetMaxUserCount(); i++)
		session_indexs_.push(i);

	// IOCP 셋팅
	iocp_port_ = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);

	// 워커스레드 생성
	int i = 0;
	for (; i < server_configuration_.GetWorkerThreadCount(); i++)
		thread_handlers_[i] = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, WorkerThread, this, 0, nullptr));

	_beginthreadex_proc_type thread_functions[] = { GameThread, AuthThread, SendThread, AcceptThread };
	for (_beginthreadex_proc_type& thread_function : thread_functions)
		thread_handlers_[i++] = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, thread_function, this, 0, nullptr));
}

uint32_t WINAPI MMOServer::AcceptThread(PVOID param)
{
	static_cast<MMOServer*>(param)->OnAcceptThread();
	return 0;
}

void MMOServer::OnAcceptThread()
{
	while (true)
	{
		if (false == AcceptToQueueInsert())
			break;
	}
}

uint32_t WINAPI MMOServer::WorkerThread(PVOID param)
{
	static_cast<MMOServer*>(param)->OnWorkerThread();
	return 0;
}

void MMOServer::OnWorkerThread()
{
	// Logout Flag, Send Flag, I/O Count
	while (true)
	{
		DWORD trans_ferred				= 0;
		NetSession* completed_session	= nullptr;
		OVERLAPPED* overlapped			= nullptr;

		GetQueuedCompletionStatus(iocp_port_, &trans_ferred, reinterpret_cast<PULONG_PTR>(&completed_session), &overlapped, INFINITE);

		NetSession& session = *completed_session;

		if (0 == trans_ferred && nullptr == overlapped)
		{
			//IOCP 자체적으로 에러 스레드 종료시켜야 함
			SYSTEM_LOG(SystemLog::kLogLevelFatal, "NULL == dwTransFerred & OverLapped");
			break;
		}

		if (0 == trans_ferred)
		{
			if (overlapped == &session.send_overlapped_)
				NetProcSend(session, 0);

			session.logout_flag_ = true;
			shutdown(session.socket_, SD_BOTH);
		}
		else if (overlapped == &session.recv_overlapped_)
		{
			NetProcRecv(session, trans_ferred);
			RecvPost(session);
		}
		else if (overlapped == &session.send_overlapped_)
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

		if (0 == InterlockedDecrement(&session.io_count_))
			session.logout_flag_ = true;
	}
}

uint32_t WINAPI MMOServer::SendThread(PVOID param)
{
	static_cast<MMOServer*>(param)->OnSendThread();
	return 0;
}

void MMOServer::OnSendThread()
{
	while (true)
	{
		for (int index = 0; index < server_configuration_.GetMaxUserCount(); index++)
			SendPost(net_sessions_[index]);

		performance_explorer_.IncrementCounterSendUpdate();
		std::this_thread::sleep_for(std::chrono::milliseconds(server_configuration_.GetSendThreadSleep()));
	}
}

uint32_t WINAPI MMOServer::AuthThread(PVOID param)
{
	static_cast<MMOServer*>(param)->OnAuthThread();
	return 0;
}

void MMOServer::OnAuthThread()
{
	srand(static_cast<uint32_t>(time(NULL)));

	while (true)
	{
		//신규 접속자 처리
		NewAcceptProcessing();

		//AUTH모드를 확인하여, 받은 패킷 처리
		CompleteRecvPacket_AuthProcessing();

		//AUTH모드의 업데이트 처리
		AuthMode_UpdateProcessing();

		//Auth모드의 로그아웃플래그 처리
		AuthMode_LogoutFlagProcessing();

		//로그아웃 인 인증모드 릴리즈 단계 돌입
		LogoutInAuthMode_ReleaseStageInrush();

		//인증모드에서 게임모드로 전환
		AuthToGame_ModeChange();

		performance_explorer_.IncrementCounterAuthUpdate();

		std::this_thread::sleep_for(std::chrono::milliseconds(server_configuration_.GetAuthThreadSleep())); //200프레임
	}
}

uint32_t WINAPI MMOServer::GameThread(PVOID param)
{
	static_cast<MMOServer*>(param)->OnGameThread();
	return 0;
}

void MMOServer::OnGameThread()
{
	srand(static_cast<uint32_t>(time(NULL)));

	DWORD kGameThreadSleep = server_configuration_.GetGameThreadSleep();
	while (true)
	{
		//인증모드에서 게임모드의 세션을 게임모드로 변경한다.
		AuthToGame_GameModeChange();

		//게임모드 세션들 패킷처리
		GameModeSession_PacketProcessing();

		//게임모드의 업데이트 처리
		GameMode_UpdateProcessing();

		//게임모드의 로그아웃플래그 처리
		GameMode_LogoutFlagProcessing();

		//게임모드 릴리즈 단계 돌입
		LogoutInGameMode_ReleaseStageInrush();

		//Wait_Logout 최종 릴리즈
		WaitLogout_FinalRelease();

		performance_explorer_.IncrementCounterGameUpdate();

		std::this_thread::sleep_for(std::chrono::milliseconds(kGameThreadSleep)); //200프레임
	}
}

bool MMOServer::OnConnectionRequest(DWORD access_ip)
{
	if (kAdminMode == white_ip_type_)
	{
		if (white_ip_.count(access_ip))
			return false;
	}

	return true;
}

bool MMOServer::AcceptToQueueInsert()
{
	SOCKADDR_IN sock_addr;
	int sock_addr_len = sizeof(sock_addr);
	SOCKET access_socket = accept(listen_socket_, reinterpret_cast<SOCKADDR*>(&sock_addr), &sock_addr_len);
	if (INVALID_SOCKET == access_socket)
		return false;

	DWORD ip = sock_addr.sin_addr.s_addr;
	if (OnConnectionRequest(ip))
	{
		performance_explorer_.IncrementAcceptTotal();

		SocketData* socket_info	= accept_pool_.Alloc();
		socket_info->socket		= access_socket;
		socket_info->ip			= ip;

		accept_socket_.Enqueue(reinterpret_cast<char*>(&socket_info), sizeof(char*));

		return true;
	}

	closesocket(access_socket);
	denial_ip_storage_.emplace(ip, 0);

	return true;
}

void MMOServer::NetProcRecv(NetSession& session, DWORD trans_ferred)
{
	StreamSQ& recv_queue = session.recv_queue_;
	recv_queue.MoveWritePos(trans_ferred);
	const int header_len = 5;
	int recv_use_size = recv_queue.GetUseSize();

	while (true)
	{
		if (recv_use_size < header_len)
			return;

		//...마샬링 과정
		//Code(1byte) - Len(2byte) - Rand XOR Code(1byte) - CheckSum(1byte)
		//하나의 패킷이 완성 되었는지 판단
		char payload[3];
		recv_queue.Peek(payload, 3);
		const WORD payload_size = *reinterpret_cast<WORD*>(&payload[1]);
		if (4096 <= payload_size)
		{
			shutdown(session.socket_, SD_BOTH);
			return;
		}

		if (recv_use_size < header_len + payload_size)
			return;

		performance_explorer_.IncrementCounterRecvPacket();

		Packet* packet = Packet::Alloc();

		recv_queue.Dequeue(packet->GetBufferPtr(), header_len + payload_size);
		packet->MoveWritePos(payload_size);
		if (false == packet->Decode())
		{
			shutdown(session.socket_, SD_BOTH);
			Packet::Free(packet);
			return;
		}

		session.CompleteRecvPacket(packet);
		recv_use_size -= (header_len + payload_size);
		Packet::Free(packet);
	}
}

void MMOServer::RecvPost(NetSession& session)
{
	if (session.cancel_Io_ex_flag_)
		return;

	WSABUF wsa_buf[2];
	int wsa_count = 1;

	StreamSQ* recv_queue = &session.recv_queue_;
	wsa_buf[0].buf = recv_queue->GetWriteBufferPtr();
	wsa_buf[0].len = recv_queue->GetNotBrokenPutSize();

	if (wsa_buf[0].len < static_cast<ULONG>(recv_queue->GetFreeSize()))
	{
		wsa_buf[1].buf = recv_queue->GetBufferPtr();
		wsa_buf[1].len = recv_queue->GetFreeSize() - wsa_buf[0].len;
		wsa_count = 2;
	}

	DWORD flags				= 0;
	OVERLAPPED* overlapped	= &session.recv_overlapped_;
	memset(overlapped, 0, sizeof(OVERLAPPED));

	InterlockedIncrement(&session.io_count_);
	if (::WSARecv(session.socket_, wsa_buf, wsa_count, nullptr, &flags, overlapped, nullptr))
	{
		int wsa_get_last_error = WSAGetLastError();
		if (wsa_get_last_error != WSA_IO_PENDING)
		{
			session.logout_flag_ = true;

			//에러..(소켓이 끊어졌을 수도 있고, 메모리 부족으로 일어날 수도 있다.)
			if (WSAENOBUFS == wsa_get_last_error)
				SYSTEM_LOG(SystemLog::kLogLevelFatal, "[WSANOBUFS] RecvPost");

			::shutdown(session.socket_, SD_BOTH);
			InterlockedDecrement(&session.io_count_);
		}
	}
	if (session.cancel_Io_ex_flag_)
		CancelIoEx(reinterpret_cast<HANDLE>(session.socket_), nullptr);
}

void MMOServer::NetProcSend(NetSession& session, DWORD trans_ferred)
{
	Packet* packet;
	ArrayStack<Packet*>& send_save_stack = session.send_save_stack_;

	send_save_stack.pop(&packet);
	bool disconnect_flag = packet->GetDisconnectFlag();

	performance_explorer_.IncrementCounterSendPacket();
	Packet::Free(packet);

	while (send_save_stack.pop(&packet))
	{
		performance_explorer_.IncrementCounterSendPacket();
		Packet::Free(packet);
	}

	if (disconnect_flag)
		shutdown(session.socket_, SD_BOTH);
	else
		session.send_flag_ = false;
}

void MMOServer::SendPost(NetSession& session)
{
	if (session.cancel_Io_ex_flag_)
		return;

	//보낼 수 있는 상황이라면..
	if (session.send_flag_)
		return;

	session.send_flag_ = true;

	if (NetSession::kModeAuth != session.mode_ && NetSession::kModeGame != session.mode_)
	{
		session.send_flag_ = false;
		return;
	}

	ListQueueLF<Packet*>& send_queue = session.send_queue_;
	int use_size = send_queue.GetUseSize();
	if (use_size <= 0)
	{
		session.send_flag_ = false;
		return;
	}

	if (100 < use_size)
		use_size = 100;

	//보낼 데이터가 존재한다면
	Packet* packets[100];
	for (int i = 0; i < use_size; i++)
	{
		send_queue.Dequeue(&packets[i]);
		session.send_save_stack_.push(packets[i]);
	}

	WSABUF wsa_buf[100];
	int wsa_index;
	for (wsa_index = 0; wsa_index < use_size; wsa_index++)
	{
		wsa_buf[wsa_index].buf = packets[wsa_index]->GetBufferPtr();
		wsa_buf[wsa_index].len = packets[wsa_index]->GetPacketSize();
	}

	DWORD number_of_byte_send;
	OVERLAPPED* send_overlapped = &session.send_overlapped_;
	memset(send_overlapped, 0, sizeof(OVERLAPPED));

	InterlockedIncrement(&session.io_count_);
	if (WSASend(session.socket_, wsa_buf, wsa_index, &number_of_byte_send, 0, send_overlapped, nullptr))
	{
		int wsa_get_last_error = WSAGetLastError();
		if (wsa_get_last_error != WSA_IO_PENDING)
		{
			session.logout_flag_ = true;

			//메모리 부족으로 생기는 에러가 있다고 했다 그것도 나중에 처리 필수..
			if (WSAENOBUFS == wsa_get_last_error)
				SYSTEM_LOG(SystemLog::kLogLevelFatal, "[WSANOBUFS] SendPost");

			shutdown(session.socket_, SD_BOTH);
			//if (0 == InterlockedDecrement(&pSession->_ulIOCount))
			  //pSession->logout_flag_ = true;

#pragma TODO("io_count가 0인데 다른 조치를 안해도 되는건가? 뭐지?")
			InterlockedDecrement(&session.io_count_);
			NetProcSend(session, 0);
		}
	}
	if (session.cancel_Io_ex_flag_)
		session.Disconnect();
}

void MMOServer::NewAcceptProcessing()
{
	int accept_dequeue_count	= server_configuration_.GetAcceptDequeueCount();
	SocketData* socket_data		= nullptr;
	while (accept_dequeue_count-- && accept_socket_.Dequeue(reinterpret_cast<char*>(&socket_data), sizeof(char*)))
	{
		WORD index = 0;
		if (session_indexs_.pop(&index))
		{
			NetSession& session = net_sessions_[index];
			session.OnAuth_ClientJoin();
			NewAcceptProcessing_Init(session, socket_data);

			CreateIoCompletionPort(reinterpret_cast<HANDLE>(session.socket_), iocp_port_, reinterpret_cast<ULONG_PTR>(&session), 0);

			RecvPost(session);

			if (0 == InterlockedDecrement(&session.io_count_))
				session.logout_flag_ = true;
		}
		else
		{
			closesocket(socket_data->socket);
		}
		accept_pool_.Free(socket_data);
	}
}

void MMOServer::NewAcceptProcessing_Init(NetSession& session, SocketData* accept)
{
	session.connect_ip_ = accept->ip;

	if (session.io_count_ || session.send_queue_.GetUseSize() || session.recv_complete_packet_queue_.GetUseSize())
	{
		int* p = NULL;
		*p = 0;
	}

	session.socket_	= accept->socket;
	session.mode_	= NetSession::kModeAuth;
	InterlockedIncrement(&session.io_count_);
	session.cancel_Io_ex_flag_ = false;
	auth_thread_net_session_.emplace(&session);
}

void MMOServer::CompleteRecvPacket_AuthProcessing()
{
	for (NetSession* session : auth_thread_net_session_)
	{
		if (NetSession::kModeAuth == session->mode_)
		{
			Packet* packet = nullptr;
			int i = server_configuration_.GetRecvCompletePacketQueueSize();
			while (i-- && session->recv_complete_packet_queue_.Dequeue(reinterpret_cast<char*>(&packet), sizeof(char*)))
				session->OnAuth_Packet(packet);
		}
	}
}

void MMOServer::AuthMode_UpdateProcessing()
{
	OnAuth_Update(&auth_thread_net_session_);
}

void MMOServer::AuthMode_LogoutFlagProcessing()
{
	for (NetSession* session : auth_thread_net_session_)
	{
		if (session)
		{
			if (session->logout_flag_ && NetSession::kModeAuth == session->mode_ && 0 == session->io_count_)
				session->mode_ = NetSession::kModeLogoutInAuth;
		}
	}
}

void MMOServer::LogoutInAuthMode_ReleaseStageInrush()
{
	for (auto iter = auth_thread_net_session_.begin(); iter != auth_thread_net_session_.end();)
	{
		NetSession* session = *iter;
		if (session)
		{
			if (NetSession::kModeLogoutInAuth == session->mode_ && false == session->send_flag_)
			{
				session->OnAuth_ClientLeave();
				session->mode_ = NetSession::kModeWaitLogout;
				iter = auth_thread_net_session_.erase(iter);
				continue;
			}
		}

		++iter;
	}
}

void MMOServer::AuthToGame_ModeChange()
{
	for (auto iter = auth_thread_net_session_.begin(); iter != auth_thread_net_session_.end(); )
	{
		NetSession* session = *iter;
		if (session)
		{
			if (NetSession::kModeAuth == session->mode_ && session->auth_to_game_flag_)
			{
				session->OnAuth_ClientLeave();
				session->mode_ = NetSession::kModeAuthToGame;

				game_mode_user_queue_.Enqueue(reinterpret_cast<char*>(&session), sizeof(char*));

				iter = auth_thread_net_session_.erase(iter);
				continue;
			}
		}

		++iter;
	}
}

void MMOServer::AuthToGame_GameModeChange()
{
	NetSession* session;
	while (game_mode_user_queue_.Dequeue(reinterpret_cast<char*>(&session), sizeof(char*)))
	{
		if (NetSession::kModeAuthToGame == session->mode_)
		{
			session->OnGame_ClientJoin();
			session->mode_ = NetSession::kModeGame;

			game_thread_net_session_.insert(session);
		}
	}
}

void MMOServer::GameModeSession_PacketProcessing()
{
	for (NetSession* session : game_thread_net_session_)
	{
		if (NetSession::kModeGame == session->mode_)
		{
			Packet* packet;
			int i = server_configuration_.GetRecvCompletePacketQueueSize();
			while (i-- && session->recv_complete_packet_queue_.Dequeue(reinterpret_cast<char*>(&packet), sizeof(char*)))
				session->OnGame_Packet(packet);
		}
	}
}

void MMOServer::GameMode_UpdateProcessing()
{
	OnGame_Update(&game_thread_net_session_);
}

void MMOServer::GameMode_LogoutFlagProcessing()
{
	for (NetSession* session : game_thread_net_session_)
	{
		if (0 == session->io_count_ && session->logout_flag_ && NetSession::kModeGame == session->mode_)
			session->mode_ = NetSession::kModeLogoutInGame;
	}
}

void MMOServer::LogoutInGameMode_ReleaseStageInrush()
{
	for (int index = 0; index < server_configuration_.GetMaxUserCount(); index++)
	{
		NetSession& session = net_sessions_[index];
		if (NetSession::kModeLogoutInGame == session.mode_)
		{
			if (false == session.send_flag_)
			{
				session.OnGame_ClientLeave();
				session.mode_ = NetSession::kModeWaitLogout;
			}
		}
	}
}

void MMOServer::WaitLogout_FinalRelease()
{
	for (int index = 0; index < server_configuration_.GetMaxUserCount(); index++)
	{
		NetSession& session = net_sessions_[index];
		if (NetSession::kModeWaitLogout == session.mode_)
		{
			game_thread_net_session_.erase(&session);

			session.OnGame_ClientRelease();
			session_indexs_.push(index);
		}
	}
}