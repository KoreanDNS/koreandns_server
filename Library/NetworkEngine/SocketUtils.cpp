#include "pch.h"
#include "SocketUtils.h"

LPFN_CONNECTEX		SocketUtils::ConnectEx		= nullptr;
LPFN_DISCONNECTEX	SocketUtils::DisconnectEx	= nullptr;
LPFN_ACCEPTEX		SocketUtils::AcceptEx		= nullptr;

void SocketUtils::Initialize()
{
	WSADATA wsa_data;
	ASSERT_CRASH(0 == ::WSAStartup(MAKEWORD(2, 2), &wsa_data));

	/* 런타임에 주소 얻어오는 API */
	SOCKET dummy_socket = CreateSocket();
	ASSERT_CRASH(BindWindowsFunction(dummy_socket, WSAID_CONNECTEX,		reinterpret_cast<LPVOID*>(&ConnectEx)));
	ASSERT_CRASH(BindWindowsFunction(dummy_socket, WSAID_DISCONNECTEX,	reinterpret_cast<LPVOID*>(&DisconnectEx)));
	ASSERT_CRASH(BindWindowsFunction(dummy_socket, WSAID_ACCEPTEX,		reinterpret_cast<LPVOID*>(&AcceptEx)));
	Close(dummy_socket);
}

void SocketUtils::Clear()
{
	::WSACleanup();
}

bool SocketUtils::BindWindowsFunction(SOCKET socket, GUID guid, LPVOID* fn)
{
	DWORD bytes = 0;
	return SOCKET_ERROR != ::WSAIoctl(socket, SIO_GET_EXTENSION_FUNCTION_POINTER, &guid, sizeof(guid), fn, sizeof(*fn), OUT & bytes, NULL, NULL);
}

SOCKET SocketUtils::CreateSocket()
{
	return ::WSASocketW(AF_INET, SOCK_STREAM, IPPROTO_TCP, NULL, 0, WSA_FLAG_OVERLAPPED);
}

bool SocketUtils::SetLinger(SOCKET socket, uint16 on_off, uint16 linger)
{
	LINGER option;
	option.l_onoff	= on_off;
	option.l_linger	= linger;
	return SetSocketOption(socket, SOL_SOCKET, SO_LINGER, option);
}

bool SocketUtils::SetReuseAddress(SOCKET socket, bool flag)
{
	return SetSocketOption(socket, SOL_SOCKET, SO_REUSEADDR, flag);
}

bool SocketUtils::SetRecvBufferSize(SOCKET socket, int32 size)
{
	return SetSocketOption(socket, SOL_SOCKET, SO_RCVBUF, size);
}

bool SocketUtils::SetSendBufferSize(SOCKET socket, int32 size)
{
	return SetSocketOption(socket, SOL_SOCKET, SO_SNDBUF, size);
}

bool SocketUtils::SetTcpNoDelay(SOCKET socket, bool flag)
{
	return SetSocketOption(socket, SOL_SOCKET, TCP_NODELAY, flag);
}

bool SocketUtils::SetUpdateAcceptSocket(SOCKET socket, SOCKET listen_socket)
{
	// AcceptEx 함수가 완료되고 허용된 소켓에 SO_UPDATE_ACCEPT_CONTEXT 옵션이 설정되면 getsockname 함수를 사용하여 수락된 소켓과 연결된 로컬 주소를 검색할 수도 있습니다.
	// 마찬가지로 허용된 소켓과 연결된 원격 주소는 getpeername 함수를 사용하여 검색할 수 있습니다.
	return SetSocketOption(socket, SOL_SOCKET, SO_UPDATE_ACCEPT_CONTEXT, listen_socket);
}

bool SocketUtils::Bind(SOCKET socket, NetworkAddress network_address)
{
	return SOCKET_ERROR != ::bind(socket, reinterpret_cast<const SOCKADDR*>(&network_address.GetSocketAddress()), sizeof(SOCKADDR_IN));
}

bool SocketUtils::BindAnyAddress(SOCKET socket, uint16 port)
{
	SOCKADDR_IN my_address;
	my_address.sin_family		= AF_INET;
	my_address.sin_addr.s_addr	= ::htonl(INADDR_ANY);
	my_address.sin_port			= ::htons(port);

	return SOCKET_ERROR != ::bind(socket, reinterpret_cast<const SOCKADDR*>(&my_address), sizeof(my_address));
}

bool SocketUtils::Listen(SOCKET socket, int32 backlog)
{
	return SOCKET_ERROR != ::listen(socket, backlog);
}

void SocketUtils::Close(SOCKET& socket)
{
	if (socket != INVALID_SOCKET)
		::closesocket(socket);

	socket = INVALID_SOCKET;
}
