#include "stdafx.h"
#include "TCPSocket.h"

#include <iostream>
#include <format>

#include "NetworkEngine.h"
#include "ProactorIOCP.h"
#include "../Common/System.h"
#include "TaskManager.h"
#include "SessionManager.h"
#include "Packet.h"
#include "Task.h"

LPFN_ACCEPTEX AccepterSocket::accept_ex_function_ = nullptr;

AccepterSocket::AccepterSocket()
{
	max_concurrent_accept_count_	= 10;
	concurrent_accept_count_		= 1;
}

AccepterSocket::~AccepterSocket()
{
	Close();
}

bool AccepterSocket::Initialize()
{
	WSADATA wsa_data;
	if (::WSAStartup(MAKEWORD(2, 2), &wsa_data))
		return false;

	HINSTANCE mswsock = LoadLibraryA("mswsock.dll");
	if (nullptr == mswsock)
		return false;

	SOCKET	dummy_socket	= socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
	DWORD	bytes_returned	= 0;
	DWORD	io_control_code	= SIO_GET_EXTENSION_FUNCTION_POINTER;
	GUID	guid_accept_ex	= WSAID_ACCEPTEX;

	if (::WSAIoctl(dummy_socket, io_control_code, &guid_accept_ex, sizeof(guid_accept_ex), &accept_ex_function_, sizeof(LPFN_ACCEPTEX), &bytes_returned, nullptr, nullptr))
	{
		accept_ex_function_ = reinterpret_cast<LPFN_ACCEPTEX>(::GetProcAddress(mswsock, "AcceptEx"));
		if (nullptr == accept_ex_function_)
		{
			::closesocket(dummy_socket);
			return false;
		}
	}

	if (mswsock)
		::FreeLibrary(mswsock);

	::closesocket(dummy_socket);

	return true;
}

bool AccepterSocket::Create()
{
	if (false == Initialize())
		return false;

	if (false == BaseSocket::Create())
		return false;

	bool enable = true;
	::setsockopt(socket_, SOL_SOCKET, SO_REUSEADDR, reinterpret_cast<char*>(&enable), sizeof(enable));
	::setsockopt(socket_, SOL_SOCKET, SO_KEEPALIVE, reinterpret_cast<char*>(&enable), sizeof(enable));
	::setsockopt(socket_, IPPROTO_TCP, TCP_NODELAY, reinterpret_cast<char*>(&enable), sizeof(enable));

	return true;
}

bool AccepterSocket::Bind(SOCKADDR_IN& listen_addr_info)
{
	if (::bind(socket_, reinterpret_cast<SOCKADDR*>(&listen_addr_info), sizeof(SOCKADDR)))
	{
		Close();
		return false;
	}

	return true;
}

bool AccepterSocket::Listen(ServiceObject* service_object)
{
	if (::listen(socket_, SOMAXCONN))
	{
		Close();
		return false;
	}

	if (false == RegisterHandle(reinterpret_cast<HANDLE>(GetSocket()), service_object))
		return false;

	RegisterMaxAccept();
	return true;
}

void AccepterSocket::RegisterMaxAccept()
{
	InterlockedDecrement(&concurrent_accept_count_);
	while (true)
	{
		if (max_concurrent_accept_count_ < InterlockedIncrement(&concurrent_accept_count_))
		{
			InterlockedDecrement(&concurrent_accept_count_);
			return;
		}

		StreamSocket* stream_socket = nullptr;
		while (false == RegisterAccept( stream_socket))
			NetworkEngine::GetNetworkEngine()->FreeStreamSocket(stream_socket);
	}
}

bool AccepterSocket::RegisterAccept(StreamSocket*& stream_socket)
{
	stream_socket = NetworkEngine::GetNetworkEngine()->AllocStreamSocket();
	if (false == stream_socket->Create(StreamSocket::kPassive))
		return false;

	DWORD recv_num_bytes = 0;
	if (FALSE == accept_ex_function_(socket_,
									stream_socket->GetSocket(),
									stream_socket->GetReadBuffer(),
									0,
									sizeof(SOCKADDR_IN) + 16,
									sizeof(SOCKADDR_IN) + 16,
									&recv_num_bytes,
									reinterpret_cast<OVERLAPPED*>(stream_socket->GetReadIOContext())))
	{
		int wsa_last_error = ::WSAGetLastError();
		if (wsa_last_error != ERROR_IO_PENDING)
			return false;
	}

	return true;
}

void AccepterSocket::Close()
{
	BaseSocket::Close();
	::WSACleanup();
}

void AccepterSocket::EventInvoke(void* overlapped, DWORD transferred)
{
	UNREFERENCED_PARAMETER(transferred);

	IOContext* io_context = reinterpret_cast<IOContext*>(overlapped);
	if (nullptr == io_context)
		return;

	StreamSocket* stream_socket = reinterpret_cast<StreamSocket*>(io_context->GetBaseSocket());
	if (nullptr == stream_socket)
		return;

	RegisterMaxAccept();

	if (false == SYSTEM.GetSessionManager()->CreateSession(TaskID::kDefaultTask, stream_socket))
		return;

	if (false == stream_socket->IsLiveSession())
		return;
}

bool AccepterSocket::RegisterHandle(HANDLE handle, ServiceObject* service_object)
{
	return service_object->RegisterHandle(handle, reinterpret_cast<ULONG_PTR>(this));
}

BaseSocket::BaseSocket()
{
	socket_ = INVALID_SOCKET;
}

bool BaseSocket::Create()
{
	Close();
	socket_ = ::WSASocketW(AF_INET, SOCK_STREAM, IPPROTO_TCP, nullptr, 0, WSA_FLAG_OVERLAPPED);
	if (socket_ == INVALID_SOCKET)
		return false;

	return true;
}

void BaseSocket::Close()
{
	if (INVALID_SOCKET != socket_)
		::closesocket(socket_);
}

bool BaseSocket::RegisterHandle(ServiceObject* service_object, ULONG_PTR completion_key)
{
	return service_object->RegisterHandle(reinterpret_cast<HANDLE>(socket_), completion_key);
}

SOCKET BaseSocket::GetSocket()
{
	return socket_;
}

StreamSocket::StreamSocket()
{
	release_info_.io_count		= 0;
	release_info_.release_flag	= FALSE;
}

StreamSocket::~StreamSocket()
{
}

bool StreamSocket::Create(SocketType socket_type)
{
	if (false == BaseSocket::Create())
		return false;

	socket_type_ = socket_type;

	Initialize();
	return true;
}

void StreamSocket::Initialize()
{
	recv_io_context_.SetBaseSocket(this);
	send_io_context_.SetBaseSocket(this);
	send_post_io_context_.SetBaseSocket(this);
	send_queue_.clear();

	session_					= nullptr;
	InterlockedIncrement(&release_info_.io_count);
	send_and_stop_flag_			= FALSE;
	send_flag_					= FALSE;
	release_info_.release_flag	= FALSE;
	cancel_Io_ex_flag_			= FALSE;
}

char* StreamSocket::GetReadBuffer()
{
	return recv_queue_.GetBufferPtr();
}

OVERLAPPED* StreamSocket::GetRecvOverlapped()
{
	return recv_io_context_.GetOverlapped();
}

void StreamSocket::EventInvoke(void* overlapped, DWORD transferred)
{
	IOContext* io_context = reinterpret_cast<IOContext*>(overlapped);
	if (io_context->GetOverlapped() == recv_io_context_.GetOverlapped())
	{
		NetProcRecv(transferred);
		RecvPost();
	}
	else
	{
		if (io_context->GetOverlapped() == send_io_context_.GetOverlapped())
			NetProcSend();

		SendPost();
	}

#ifdef TEST_PACKET_TEST
	if (0 == DecrementIOCount())
		session_->Release();
#endif // TEST_PACKET_TEST
}

bool StreamSocket::RegisterHandle(HANDLE handle, ServiceObject* service_object)
{
	if (false == service_object->RegisterHandle(handle, reinterpret_cast<ULONG_PTR>(this)))
		return false;

	RecvPost();
	return true;
}

void StreamSocket::SetSession(Session* session)
{
	session_ = session;
}

bool StreamSocket::Release()
{
	ReleaseInfo comperand_release{ 0, FALSE };
	ReleaseInfo exchange_release{ 0, TRUE };

	// session의 io_count와 release_flag를 확인하여 반납할 수 있는지 확인합니다.
	// io_count == 0, release_flag == FALSE이면 반납할 수 있는 상태입니다.
	// 반납할 수 있다면 최종적으로 release_flag를 TRUE로 변경합니다.
	if (*reinterpret_cast<LONG64*>(&comperand_release) != InterlockedCompareExchange64(reinterpret_cast<LONG64*>(&release_info_), *reinterpret_cast<LONG64*>(&exchange_release), *reinterpret_cast<LONG64*>(&comperand_release)))
		return false;

	::closesocket(socket_);
	socket_ = INVALID_SOCKET;

	Packet* packet = nullptr;
	concurrency::concurrent_queue <Packet*>& sendQ = send_queue_;
	while (sendQ.try_pop(packet))
		Packet::Free(packet);

	const std::vector<Packet*>& storage_of_sent_packets = storage_of_sent_packets_;
	for (Packet* current_packet : storage_of_sent_packets)
		Packet::Free(current_packet);

	storage_of_sent_packets_.clear();
	recv_queue_.ResetReadAndWritePos();

	return true;
}

void StreamSocket::SendPacket(uint64_t session_verification_id, Packet* packet)
{
	if (1 == InterlockedIncrement(&release_info_.io_count))
	{
		if (0 == InterlockedDecrement(&release_info_.io_count))
			SYSTEM.GetSessionManager()->ClearSession(session_);

		return;
	}

	if (FALSE == release_info_.release_flag)
	{
#ifdef TEST_PACKET_TEST
		if (session_verification_id == session_->GetOwnerID())
		{
			packet->AddRef();
			send_queue_.push(packet);
			SendPost();
		}
#endif // TEST_PACKET_TEST
	}

	if (0 == InterlockedDecrement(&release_info_.io_count))
		SYSTEM.GetSessionManager()->ClearSession(session_);
}

void StreamSocket::RecvPost()
{
	if (cancel_Io_ex_flag_)
		return;

	WSABUF wsa_buf[2];
	int wsa_count = 1;

	wsa_buf[0].buf = recv_queue_.GetWriteBufferPtr();
	wsa_buf[0].len = recv_queue_.GetNotBrokenPutSize();

	if (wsa_buf[0].len < static_cast<ULONG>(recv_queue_.GetFreeSize()))
	{
		wsa_buf[1].buf = recv_queue_.GetBufferPtr();
		wsa_buf[1].len = recv_queue_.GetFreeSize() - wsa_buf[0].len;
		wsa_count = 2;
	}

	DWORD		flag = 0;
	OVERLAPPED*	recv_overlapped = recv_io_context_.GetOverlapped();
	memset(recv_overlapped, 0, sizeof(OVERLAPPED));

	InterlockedIncrement(&release_info_.io_count);
	if (::WSARecv(socket_, wsa_buf, wsa_count, nullptr, &flag, recv_overlapped, nullptr))
	{
		int error_code = WSAGetLastError();
		if (error_code != WSA_IO_PENDING)
		{
			if (WSAENOBUFS == error_code || WSA_NOT_ENOUGH_MEMORY == error_code)
			{
				//SYSTEM_LOG(SystemLog::kLogLevelFatal, "SendPost");
			}

#ifdef TEST_PACKET_TEST
			::shutdown(socket_, SD_BOTH);
			if (0 == DecrementIOCount())
				session_->Release();
#endif // TEST_PACKET_TEST
		}
	}

	if (cancel_Io_ex_flag_)
	{
	//	Disconnect(session_id);
	}
}

void StreamSocket::SendPost()
{
	//보낼 수 있는 상황이라면..
SENDPOST_INIT:
	if (cancel_Io_ex_flag_)
		return;

	if (TRUE == InterlockedCompareExchange(&send_flag_, TRUE, FALSE))
		return;

	/************************************************************************************************************************************************
	// 보낼 데이터가 없었는데 있는 경우
	// 보낼 수 있는 상황인데 사이즈가 0인지 체크를 해서 보낼 수 없다면 안 보내야 한다.
	// 하지만 다시 사이즈를 한번 더 체크를 하는 이유는 멀티 태스킹 환경에서 다른 스레드가 즉 -> Recv완료 통지쪽에서 SendQ에 Enqueue를 하는 시점이면
	// 그 시점에 보낼 수 있는 상황이 되기 때문에 다시 보내는 역할을 해야 한다.
	// goto문 의도는 보내는 중 Flag를 다시 true로 변경하기 위해서 그리고 다른 스레드와 다시 누가 먼저 쓸지 경쟁을 해야 하므로..
	/************************************************************************************************************************************************/

	concurrency::concurrent_queue <Packet*>& send_queue = send_queue_;
	DWORD send_queue_use_size = static_cast<DWORD>(send_queue.unsafe_size());
	if (0 == send_queue_use_size)
	{
		InterlockedExchange(&send_flag_, FALSE);
		if (0 == send_queue.unsafe_size())
			return;

		goto SENDPOST_INIT;
	}

#pragma TODO("100개 환경 설정에서 가져와서 셋팅하거나 그렇게 변경해야 될거로 보인다. 추후 수정하자")
	if (100 < send_queue_use_size)
		send_queue_use_size = 100;

	//보낼 데이터가 존재한다면
	Packet* packet[100];
	std::vector<Packet*>& storage_of_sent_packets = storage_of_sent_packets_;
	storage_of_sent_packets.reserve(send_queue_use_size);

	for (DWORD index = 0; index < send_queue_use_size; ++index)
	{
		if (send_queue.try_pop(packet[index]))
			storage_of_sent_packets.emplace_back(packet[index]);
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
	OVERLAPPED* send_overlapped	= send_io_context_.GetOverlapped();
	::memset(send_overlapped, 0, sizeof(OVERLAPPED));

	InterlockedIncrement(&release_info_.io_count);
	if (::WSASend(socket_, wsa_buf, wsa_Index, &number_of_byte_send, 0, send_overlapped, NULL))
	{
		int error_code = WSAGetLastError();
		if (error_code != WSA_IO_PENDING)
		{
			if (WSAENOBUFS == error_code || WSA_NOT_ENOUGH_MEMORY == error_code)
			{
				//SYSTEM_LOG(SystemLog::kLogLevelFatal, "SendPost");
			}

#ifdef TEST_PACKET_TEST
			::shutdown(socket_, SD_BOTH);
			if (0 == DecrementIOCount())
				session_->Release();
#endif // TEST_PACKET_TEST
		}
	}

	if (cancel_Io_ex_flag_)
	{
		//Disconnect(session->session_id);
	}
}

void StreamSocket::NetProcRecv(DWORD transferred)
{
	enum Limit			{ kSendQueueLimit = 3000, kPayloadSizeLimit = 400000 };

	StreamSQ& recv_queue = recv_queue_;
	recv_queue.MoveWritePos(transferred);
	UINT header_len		= Packet::GetHeaderLen(); // 2;
	UINT recv_use_size	= recv_queue.GetUseSize();

	while (true)
	{
		if (recv_use_size < header_len)
			return;

#pragma TODO("현재는 패킷 암호화 방식을 XOR 이용하지만, 추후 blowfish 암호화 변경을 고려해보자.")
		//...마샬링 과정
		//Code(1byte) - Len(2byte) - Rand XOR Code(1byte) - CheckSum(1byte)
		//하나의 패킷이 완성 되었는지 판단
#ifdef TEST_PACKET
		WORD payload_size = 0;
		recv_queue.Peek((char*)&payload_size, 2);
		payload_size = 5;
#else // TEST_PACKET
		char header_info[3];
		recv_queue.Peek(header_info, 3);
		WORD payload_size = *reinterpret_cast<WORD*>(&header_info[1]);
#endif // TEST_PACKET
		if (kPayloadSizeLimit <= payload_size)
		{
			::shutdown(socket_, SD_BOTH);
			return;
		}

		if (recv_use_size < header_len + payload_size)
			return;

		//m_monitor.IncrementRecvPacketTPS();
		Packet* packet = Packet::Alloc();

		recv_queue.Dequeue(packet->GetBufferPtr(), header_len + payload_size);
		packet->MoveWritePos(header_len + payload_size); // packet->MoveWritePos(payload_size);
#ifdef TEST_PACKET
#else // TEST_PACKET
		if (!packet->Decode())
		{
			::shutdown(socket_, SD_BOTH);
			Packet::Free(packet);
			return;
		}
#endif // TEST_PACKET

#ifdef TEST_PACKET_TEST
		packet->SetSessionID(session_->GetOwnerID());
		session_->GetTask()->EnqueuePacket(packet);
#endif // TEST_PACKET_TEST

		recv_use_size -= (header_len + payload_size);
		//Packet::Free(packet);
	}
}

void StreamSocket::NetProcSend()
{
	std::vector<Packet*>& storage_of_sent_packets	= storage_of_sent_packets_;
	bool disconnecting_flag							= storage_of_sent_packets.back()->GetDisconnectFlag(); // 마지막 패킷 정보에 접속을 끊을 지 여부를 저장하고 있습니다.

	for (Packet* current_packet : storage_of_sent_packets)
	{
		//m_monitor.IncrementSendPacketTPS();
		Packet::Free(current_packet);
	}
	storage_of_sent_packets.clear();

	if (disconnecting_flag)
		::shutdown(socket_, SD_BOTH);
	else
		InterlockedExchange(&send_flag_, FALSE);
}

IOContext* StreamSocket::GetReadIOContext()
{
	return &recv_io_context_;
}

LONG StreamSocket::DecrementIOCount()
{
	return InterlockedDecrement(&release_info_.io_count);
}

bool StreamSocket::IsLiveSession()
{
	int seconds	= 0;
	int bytes	= 4;
	int error_code = ::getsockopt(socket_, SOL_SOCKET, SO_CONNECT_TIME, reinterpret_cast<char*>(&seconds), &bytes);

	if (NO_ERROR != error_code)
	{
		//printf("%d\n", WSAGetLastError());
		//exit(0);
		return false;
	}

	if (60 < seconds)
	{
		//exit(0);
		return false;
	}

	return true;
}

IOContext::IOContext()
{
	::memset(&overlapped_, 0, sizeof(OVERLAPPED));
	owner_ = nullptr;
}

IOContext::~IOContext()
{

}

void IOContext::SetBaseSocket(BaseSocket* socket)
{
	owner_ = socket;
	::memset(&overlapped_, 0, sizeof(OVERLAPPED));
}

BaseSocket* IOContext::GetBaseSocket() const
{
	return owner_;
}

OVERLAPPED*	IOContext::GetOverlapped()
{
	return &overlapped_;
}