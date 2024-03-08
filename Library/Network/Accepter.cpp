#include "pch.h"
#include "Accepter.h"
#include "SocketUtils.h"
#include "IocpEvent.h"
#include "Session.h"
#include "Service.h"

/*--------------
	Accepter
---------------*/

#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
Accepter::Accepter(ServerServiceRef& service)
	: _socket(INVALID_SOCKET)
	, _service(service)
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
Accepter::Accepter()
	: _socket(INVALID_SOCKET)
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
{
}

Accepter::~Accepter()
{
	SocketUtils::Close(_socket);
	for (AcceptEvent* acceptEvent : _acceptEvents)
		ObjectPool<AcceptEvent>::Free(acceptEvent);
}

#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
bool Accepter::StartAccept()
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
bool Accepter::StartAccept(ServerServiceRef service)
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
{
#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	ServerServiceRef service = _service.lock();
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
	_service = service;
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING;
	if (nullptr == service)
		return false;

	_socket = SocketUtils::CreateSocket();
	if (INVALID_SOCKET == _socket)
		return false;

	if (false == service->GetIocpCore()->Register(shared_from_this()))
		return false;

	if (false == SocketUtils::SetReuseAddress(_socket, true))
		return false;

	if (false == SocketUtils::SetLinger(_socket, 0, 0))
		return false;

	if (false == SocketUtils::Bind(_socket, service->GetNetworkAddress()))
		return false;

	if (false == SocketUtils::Listen(_socket))
		return false;

	int32 acceptCount = service->GetMaxSessionCount();
	for (int32 i = 0; i < acceptCount; i++)
	{
		AcceptEvent* acceptEvent	= ObjectPool<AcceptEvent>::Allocate();
		acceptEvent->_owner			= shared_from_this();
		_acceptEvents.emplace_back(acceptEvent);
		RegisterAccept(acceptEvent);
	}

	return true;
}

void Accepter::Dispatch(IocpEvent* iocpEvent, int32 numOfBytes)
{
	UNREFERENCED_PARAMETER(numOfBytes);

	ASSERT_CRASH(EventType::ACCEPT == iocpEvent->_eventType);
	AcceptEvent* acceptEvent = static_cast<AcceptEvent*>(iocpEvent);
	ProcessAccept(acceptEvent);
}

void Accepter::RegisterAccept(AcceptEvent* acceptEvent)
{
#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	ServerServiceRef service = _service.lock();
	if (nullptr == service)
		return;

	SessionRef session = service->CreateSession(); // Register IOCP
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
	SessionRef session = _service->CreateSession(); // Register IOCP
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING

	acceptEvent->Initialize();
	acceptEvent->_session = session;

	DWORD bytesReceived = 0;
	if (false == SocketUtils::AcceptEx(
		_socket,
		session->GetSocket(),
		session->_recvBuffer.WritePos(),
		0,
		sizeof(SOCKADDR_IN) + 16,
		sizeof(SOCKADDR_IN) + 16,
		OUT & bytesReceived,
		static_cast<LPOVERLAPPED>(acceptEvent)))
	{
		int32 errorCode = ::WSAGetLastError();
		if (errorCode != WSA_IO_PENDING)
		{
			// 일단 다시 Accept 걸어준다
			RegisterAccept(acceptEvent);
		}
	}
}

void Accepter::ProcessAccept(AcceptEvent* acceptEvent)
{
	SessionRef& session = acceptEvent->_session;

	if (false == SocketUtils::SetUpdateAcceptSocket(session->GetSocket(), _socket))
	{
		RegisterAccept(acceptEvent);
		return;
	}

	SOCKADDR_IN socketAddress;
	int32 sizeOfSocketAddress = sizeof(socketAddress);
	if (SOCKET_ERROR == ::getpeername(session->GetSocket(), OUT reinterpret_cast<SOCKADDR*>(&socketAddress), &sizeOfSocketAddress))
	{
		RegisterAccept(acceptEvent);
		return;
	}

	session->SetNetworkAddress(NetworkAddress(socketAddress));
	session->ProcessConnect();
	RegisterAccept(acceptEvent);
}