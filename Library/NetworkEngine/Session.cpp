#include "pch.h"
#include "Session.h"
#include "SocketUtils.h"
#include "../Memory/SendBuffer.h"

/*--------------
	Session
---------------*/
Session::Session()
{
	socket_ = SocketUtils::CreateSocket();
}

Session::~Session()
{
	SocketUtils::Close(socket_);
}

void Session::Send(SendBufferRef send_buffer)
{
	send_queue_.push(send_buffer);
	RegisterSend();
}

void Session::Disconnect(const char* cause)
{
	if (false == connected_.exchange(false))
		return;

	std::cout << "Disconnect : " << cause << std::endl;

#pragma TODO("여기 있으면 버그를 유발하는데 왜 그런지 확인을 해보자.")
	//OnDisconnected();
	//GetService()->ReleaseSession(GetSessionRef());

	RegisterDisconnect();
}

void Session::Dispatch(IocpEvent* iocp_event, int32 num_of_bytes)
{
	switch (iocp_event->event_type_)
	{
	case EventType::kConnect: // ServiceType::Client만 사용됨
		ProcessConnect();
		break;
	case EventType::kDisconnect:
		ProcessDisconnect();
		break;
	case EventType::kRecv:
		ProcessRecv(num_of_bytes);
		break;
	case EventType::kSend:
		ProcessSend(num_of_bytes);
		break;
	default:
		break;
	}
}

bool Session::RegisterConnect()
{
	// Client에서만 사용

	if (IsConnected())
		return false;

	if (ServiceType::Client != GetService()->GetServiceType())
		return false;

	if (false == SocketUtils::SetReuseAddress(socket_, true))
		return false;

	if (false == SocketUtils::BindAnyAddress(socket_, 0/*남는거*/))
		return false;

	connect_event_.Initialize();
	connect_event_.owner_ = shared_from_this(); // ADD_REF

	DWORD num_of_bytes = 0;
	SOCKADDR_IN sock_addr = GetService()->GetNetworkAddress().GetSocketAddress();
	if (false == SocketUtils::ConnectEx(socket_, reinterpret_cast<SOCKADDR*>(&sock_addr), sizeof(sock_addr), nullptr, 0, &num_of_bytes, &connect_event_))
	{
		int32 errorCode = ::WSAGetLastError();
		if (errorCode != WSA_IO_PENDING)
		{
			connect_event_.owner_ = nullptr; // RELEASE_REF
			return false;
		}
	}

	return true;
}

bool Session::RegisterDisconnect()
{
	disconnect_event_.Initialize();
	disconnect_event_.owner_ = shared_from_this(); // ADD_REF

	if (false == SocketUtils::DisconnectEx(socket_, &disconnect_event_, TF_REUSE_SOCKET, 0))
	{
		int32 error_code = ::WSAGetLastError();
		if (error_code != WSA_IO_PENDING)
		{
			disconnect_event_.owner_ = nullptr; // RELEASE_REF
			return false;
		}
	}

	return true;
}

void Session::RegisterRecv()
{
	if (false == IsConnected())
		return;

	recv_event_.Initialize();
	recv_event_.owner_ = shared_from_this(); // ADD_REF

	WSABUF wsa_buf[2];
	int32 wsa_count = 1;

	wsa_buf[0].buf = recv_buffer_.GetWriteBufferPtr();
	wsa_buf[0].len = recv_buffer_.GetNotBrokenPutSize();

	// 링버퍼이기 때문에, 끊어지면 앞쪽부터 다시 받아주기 위한 계산
	if (wsa_buf[0].len < static_cast<ULONG>(recv_buffer_.GetRemainBytesToWrite()))
	{
		wsa_buf[1].buf = recv_buffer_.GetBufferPtr();
		wsa_buf[1].len = recv_buffer_.GetRemainBytesToWrite() - wsa_buf[0].len;
		wsa_count = 2;
	}

	DWORD num_of_bytes = 0;
	DWORD flags = 0;
	if (SOCKET_ERROR == ::WSARecv(socket_, wsa_buf, wsa_count, OUT &num_of_bytes, OUT &flags, &recv_event_, nullptr))
	{
		int32 error_code = ::WSAGetLastError();
		if (error_code != WSA_IO_PENDING)
		{
			HandleError(error_code);
			recv_event_.owner_ = nullptr; // RELEASE_REF
		}
	}
}

void Session::RegisterSend()
{
	// 보낼 수 없는 상황이라면 바로 종료해버리자.
	if (false == IsConnected())
		return;

	if (false == send_queue_.empty())
		return;

	// 이미 작업 중이면, 다음 번에 보내도록 합니다.
	if (TRUE == InterlockedCompareExchange(&send_registered_, TRUE, FALSE))
		return;

	send_event_.Initialize();
	send_event_.owner_ = shared_from_this(); // ADD_REF

	// 보낼 데이터를 send_event에 등록
	while (false == send_queue_.empty())
	{
		SendBufferRef send_buffer;
		send_queue_.try_pop(send_buffer);

		// 보낼 데이터를 sendEvent에 등록하는 이유는, 패킷을 보낸 후 제거하기 위해서 보관을 해둔다.
		send_event_.send_buffers_.emplace_back(send_buffer);
	}

	// Scatter-Gather (흩어져 있는 데이터들을 모아서 한 방에 보낸다)
	std::vector<WSABUF> wsa_bufs;
	wsa_bufs.reserve(send_event_.send_buffers_.size());
	for (SendBufferRef send_buffer : send_event_.send_buffers_)
	{
		WSABUF wsa_buf;
		wsa_buf.buf = reinterpret_cast<char*>(send_buffer->Buffer());
		wsa_buf.len = static_cast<LONG>(send_buffer->WriteSize());
		wsa_bufs.emplace_back(wsa_buf);
	}

	DWORD num_of_bytes = 0;
	if (SOCKET_ERROR == ::WSASend(socket_, wsa_bufs.data(), static_cast<DWORD>(wsa_bufs.size()), OUT &num_of_bytes, 0, &send_event_, nullptr))
	{
		int32 error_code = ::WSAGetLastError();
		if (error_code != WSA_IO_PENDING)
		{
			HandleError(error_code);
			send_event_.owner_	= nullptr;		// RELEASE_REF
			send_event_.send_buffers_.clear();	// RELEASE_REF
			InterlockedExchange(&send_registered_, FALSE);
		}
	}
}

void Session::ProcessConnect()
{
	connect_event_.owner_ = nullptr; // RELEASE_REF

	connected_.store(true);

	// 세션 등록
	GetService()->AddSession(GetSessionRef());

	// 컨텐츠 코드에서 재정의
	OnConnected();

	// 수신 등록
	RegisterRecv();
}

void Session::ProcessDisconnect()
{
	disconnect_event_.owner_ = nullptr; // RELEASE_REF

	OnDisconnected();
	GetService()->ReleaseSession(GetSessionRef());
}

void Session::ProcessRecv(int32 num_of_bytes)
{
	recv_event_.owner_ = nullptr; // RELEASE_REF

	if (0 == num_of_bytes)
	{
		Disconnect("Recv 0");
		return;
	}

	if (recv_buffer_.MoveWritePos(num_of_bytes))
	{
		Disconnect("Write Overflow");
		return;
	}

#pragma TODO("여기는 아직 작업 안함... 추후 수정 필요")

	// 수신 등록
	RegisterRecv();
}

void Session::ProcessSend(int32 num_of_bytes)
{
	send_event_.owner_ = nullptr; // RELEASE_REF
	send_event_.send_buffers_.clear(); // RELEASE_REF
	InterlockedExchange(&send_registered_, FALSE);

	if (0 == num_of_bytes)
	{
		Disconnect("Send 0");
		return;
	}

	// 컨텐츠 코드에서 재정의
	OnSend(num_of_bytes);

	RegisterSend();
}

void Session::HandleError(int32 error_code)
{
	switch (error_code)
	{
	case WSAECONNRESET:
	case WSAECONNABORTED:
		Disconnect("HandleError");
		break;
	default:
		std::cout << "Handle Error : " << error_code << std::endl;
		break;
	}
}

/*-----------------
	PacketSession
------------------*/

PacketSession::PacketSession()
{
}

PacketSession::~PacketSession()
{
}

// [size(2)][id(2)][data....][size(2)][id(2)][data....]
int32 PacketSession::OnRecv(BYTE* buffer, int32 len)
{
	int32 process_len = 0;

	while (true)
	{
		int32 data_size = len - process_len;
		// 최소한 헤더는 파싱할 수 있어야 한다
		if (data_size < sizeof(PacketHeader))
			break;

		PacketHeader header = *(reinterpret_cast<PacketHeader*>(&buffer[process_len]));
		// 헤더에 기록된 패킷 크기를 파싱할 수 있어야 한다
		if (data_size < header.size)
			break;

		// 패킷 조립 성공
		OnRecvPacket(&buffer[process_len], header.size);

		process_len += header.size;
	}

	return process_len;
}