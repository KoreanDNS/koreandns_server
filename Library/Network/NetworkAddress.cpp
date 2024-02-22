#include "pch.h"
#include "NetworkAddress.h"

NetworkAddress::NetworkAddress()
{
	ZeroMemory(&_socketAddress, sizeof(SOCKADDR_IN));
}

NetworkAddress::NetworkAddress(SOCKADDR_IN socketAddress)
	: _socketAddress(socketAddress)
{
}

NetworkAddress::NetworkAddress(std::string ip, uint16 port)
{
	ZeroMemory(&_socketAddress, sizeof(SOCKADDR_IN));
	_socketAddress.sin_family	= AF_INET;
	_socketAddress.sin_addr		= IpToAddress(ip.c_str());
	_socketAddress.sin_port		= ::htons(port);
}

SOCKADDR_IN& NetworkAddress::GetSocketAddress()
{
	return _socketAddress;
}

std::string NetworkAddress::GetIpAddress()
{
	char buffer[100];
	::InetNtopA(AF_INET, &_socketAddress.sin_addr, buffer, sizeof(buffer));
	return std::string(buffer);
}

uint16 NetworkAddress::GetPort()
{
	return ::ntohs(_socketAddress.sin_port);
}

IN_ADDR NetworkAddress::IpToAddress(const char* ip)
{
	IN_ADDR address;
	::InetPtonA(AF_INET, ip, &address);
	return address;
}
