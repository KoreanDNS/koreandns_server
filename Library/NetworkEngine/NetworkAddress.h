#pragma once

class NetworkAddress
{
public:
	NetworkAddress();
	NetworkAddress(SOCKADDR_IN socket_address);
	NetworkAddress(std::string ip, uint16 port);

	~NetworkAddress() = default;

	SOCKADDR_IN&	GetSocketAddress();
	std::string		GetIpAddress();
	uint16			GetPort();

	static IN_ADDR	IpToAddress(const char* ip);

private:
	SOCKADDR_IN	socket_address_;
};