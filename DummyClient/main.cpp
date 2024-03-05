#include "pch.h"

#include <thread>

char send_data[] = "Hello World";

class ServerSession : public PacketSession
{
public:
	ServerSession() = default;
	~ServerSession()
	{
		std::cout << "~ServerSession" << std::endl;
	}

	virtual void OnConnected() override
	{
		std::cout << "Connected To Server" << std::endl;
	}

	virtual void OnRecvPacket(BYTE* buffer, int32 len) override
	{
		PacketHeader header = *((PacketHeader*)buffer);
		//cout << "Packet ID : " << header.id << "Size : " << header.size << endl;

		char recv_buffer[4096];
		::memcpy(recv_buffer, &buffer[4], header.size - sizeof(PacketHeader));
		std::cout << recv_buffer << std::endl;
	}

	virtual void OnSend(int32 len) override
	{
		//cout << "OnSend Len = " << len << endl;
	}

	virtual void OnDisconnected() override
	{
		//cout << "Disconnected" << endl;
	}
};

int main(void)
{
	ClientServiceRef service = std::make_shared<ClientService>(
		NetworkAddress("127.0.0.1", 7777),
		std::make_shared<IocpCore>(),
		MakeSharedFromObjectPool<ServerSession>, // TODO : SessionManager 등
		1000);

	ASSERT_CRASH(service->Start());

	std::this_thread::sleep_for(std::chrono::milliseconds(INFINITE));

	return 0;
}