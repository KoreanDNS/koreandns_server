#include "pch.h"
#include "Accepter.h"
#include "SocketUtils.h"
#include "IocpEvent.h"
#include "Session.h"
#include "Service.h"

/*--------------
	Accepter
---------------*/

Accepter::Accepter()
	: socket_(INVALID_SOCKET)
{
}

Accepter::~Accepter()
{
	SocketUtils::Close(socket_);
	for (AcceptEvent* accept_event : accept_events_)
		ObjectPool<AcceptEvent>::Free(accept_event);
}

bool Accepter::StartAccept(ServerServiceRef service)
{
	service_ = service;
	if (nullptr == service_)
		return false;

	socket_ = SocketUtils::CreateSocket();
	if (INVALID_SOCKET == socket_)
		return false;

	if (false == service_->AddIocpObjectToTask(shared_from_this()))
		return false;

	if (false == SocketUtils::SetReuseAddress(socket_, true))
		return false;

	if (false == SocketUtils::SetLinger(socket_, 0, 0))
		return false;

	if (false == SocketUtils::Bind(socket_, service_->GetNetworkAddress()))
		return false;

	if (false == SocketUtils::Listen(socket_))
		return false;

	int32 accept_count = service_->GetMaxSessionCount();
	for (int32 i = 0; i < accept_count; i++)
	{
		AcceptEvent* accept_event	= ObjectPool<AcceptEvent>::Allocate();
		accept_event->owner_		= shared_from_this();
		accept_events_.emplace_back(accept_event);
		RegisterAccept(accept_event);
	}

	return true;
}

void Accepter::Dispatch(IocpEvent* iocp_event, int32 num_of_bytes)
{
	UNREFERENCED_PARAMETER(num_of_bytes);

	ASSERT_CRASH(iocp_event->event_type_ == EventType::kAccept);
	AcceptEvent* accept_event = static_cast<AcceptEvent*>(iocp_event);
	ProcessAccept(accept_event);
}

void Accepter::RegisterAccept(AcceptEvent* accept_event)
{
	SessionRef session = service_->CreateSession(); // Register IOCP

	accept_event->Initialize();
	accept_event->session_ = session;

	DWORD bytes_received = 0;
	if (false == SocketUtils::AcceptEx(
		socket_,
		session->GetSocket(),
		session->recv_buffer_.GetWriteBufferPtr(),
		0,
		sizeof(SOCKADDR_IN) + 16,
		sizeof(SOCKADDR_IN) + 16,
		OUT & bytes_received,
		static_cast<LPOVERLAPPED>(accept_event)))
	{
		int32 error_code = ::WSAGetLastError();
		if (error_code != WSA_IO_PENDING)
		{
			// 일단 다시 Accept 걸어준다
			RegisterAccept(accept_event);
		}
	}
}

void Accepter::ProcessAccept(AcceptEvent* accept_event)
{
	SessionRef session = accept_event->session_;

	if (false == SocketUtils::SetUpdateAcceptSocket(session->GetSocket(), socket_))
	{
		RegisterAccept(accept_event);
		return;
	}

	SOCKADDR_IN socket_address;
	int32 size_of_socket_address = sizeof(socket_address);
	if (SOCKET_ERROR == ::getpeername(session->GetSocket(), OUT reinterpret_cast<SOCKADDR*>(&socket_address), &size_of_socket_address))
	{
		RegisterAccept(accept_event);
		return;
	}

	session->SetNetworkAddress(NetworkAddress(socket_address));
	session->ProcessConnect();
	RegisterAccept(accept_event);
}