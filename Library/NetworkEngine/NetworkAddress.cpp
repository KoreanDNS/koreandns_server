#include "pch.h"
#include "NetworkAddress.h"

NetworkAddress::NetworkAddress()
{
	ZeroMemory(&socket_address_, sizeof(SOCKADDR_IN));
}

NetworkAddress::NetworkAddress(SOCKADDR_IN socket_address)
	: socket_address_(socket_address)
{
}

NetworkAddress::NetworkAddress(std::string ip, uint16 port)
{
	ZeroMemory(&socket_address_, sizeof(SOCKADDR_IN));
	socket_address_.sin_family	= AF_INET;
	socket_address_.sin_addr	= IpToAddress(ip.c_str());
	socket_address_.sin_port	= ::htons(port);
}

SOCKADDR_IN& NetworkAddress::GetSocketAddress()
{
	return socket_address_;
}

std::string NetworkAddress::GetIpAddress()
{
	char buffer[100];
	::InetNtopA(AF_INET, &socket_address_.sin_addr, buffer, sizeof(buffer));
	return std::string(buffer);
}

uint16 NetworkAddress::GetPort()
{
	return ::ntohs(socket_address_.sin_port);
}

IN_ADDR NetworkAddress::IpToAddress(const char* ip)
{
	IN_ADDR address;
	::InetPtonA(AF_INET, ip, &address);
	return address;
}
