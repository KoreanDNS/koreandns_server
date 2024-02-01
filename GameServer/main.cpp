#include "pch.h"

#include "GameSession.h"

#include "GameSessionManager.h"
#include "GameContents/Room.h"
#include "Memory/SendBuffer.h"
#include "Protocol/Protocol.pb.h"
#include "Protocol/ServerPacketHandler.h"

int main(void)
{
	//g_hModuleIOHandle = CreateIoCompletionPort( INVALID_HANDLE_VALUE, NULL, 0, 0);

	ServerPacketHandler::Initialize();

	ServerServiceRef service = std::make_shared<ServerService>(
		NetworkAddress("127.0.0.1", 7777),
		MakeSharedFromObjectPool<GameSession>,
		1000);

	ASSERT_CRASH(service->Start());

	Protocol::S_LOGIN pkt;
	auto x = pkt.players();

	auto sendBuffer = ServerPacketHandler::MakeSendBuffer(pkt);

	while (true)
	{

	}

	//char sendData[1000] = "Hello World";

	//while (true)
	//{
	//	SendBufferRef sendBuffer		= GSendBufferManager->Open();

	//	Protocol::S_TEST packet;
	//	packet.set_attack(2);
	//	packet.set_hp(3);
	//	packet.set_id(3);
	//	auto buff = packet.add_buffs();

	//	PacketHeader* packet_header = reinterpret_cast<PacketHeader*>(sendBuffer->Buffer());

	//	BYTE* buffer					= sendBuffer->Buffer();
	//	((PacketHeader*)buffer)->size	= (sizeof(sendData) + sizeof(PacketHeader));
	//	((PacketHeader*)buffer)->id	= 1; // 1 : Hello Msg
	//	::memcpy(&buffer[4], sendData, sizeof(sendData));
	//	sendBuffer->Close((sizeof(sendData) + sizeof(PacketHeader)));

	//	GGameSessionManager.Broadcast(sendBuffer);

	//	std::this_thread::sleep_for(std::chrono::milliseconds(250));
	//}

	return 0;
}
