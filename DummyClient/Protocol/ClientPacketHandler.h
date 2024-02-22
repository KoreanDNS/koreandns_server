#pragma once
#include "Protocol.pb.h"

#if UE_BUILD_DEBUG + UE_BUILD_DEVELOPMENT + UE_BUILD_TEST + UE_BUILD_SHIPPING >= 1
#include "S1.h"
#endif

using PacketHandlerFunc = std::function<bool(PacketSessionRef&, BYTE*, int32)>;
extern PacketHandlerFunc GPacketHandler[UINT16_MAX];

enum : uint16
{
	PACKET_C_Login = 1000,
	PACKET_S_Login = 1001,
	PACKET_C_CreatePlayer = 1002,
	PACKET_S_CreatePlayer = 1003,
	PACKET_C_EnterGame = 1004,
	PACKET_S_EnterGame = 1005,
	PACKET_C_LeaveGame = 1006,
	PACKET_S_LeaveGame = 1007,
	PACKET_S_Spawn = 1008,
	PACKET_S_Despawn = 1009,
	PACKET_C_Move = 1010,
	PACKET_S_Move = 1011,
	PACKET_C_Chat = 1012,
	PACKET_S_Chat = 1013,
};

// Custom Handlers
bool Handle_INVALID(PacketSessionRef& session, BYTE* buffer, int32 len);
bool Handle_S_Login(PacketSessionRef& session, Protocol::S_Login& packet);
bool Handle_S_CreatePlayer(PacketSessionRef& session, Protocol::S_CreatePlayer& packet);
bool Handle_S_EnterGame(PacketSessionRef& session, Protocol::S_EnterGame& packet);
bool Handle_S_LeaveGame(PacketSessionRef& session, Protocol::S_LeaveGame& packet);
bool Handle_S_Spawn(PacketSessionRef& session, Protocol::S_Spawn& packet);
bool Handle_S_Despawn(PacketSessionRef& session, Protocol::S_Despawn& packet);
bool Handle_S_Move(PacketSessionRef& session, Protocol::S_Move& packet);
bool Handle_S_Chat(PacketSessionRef& session, Protocol::S_Chat& packet);

class ClientPacketHandler
{
public:
	static void Initialize()
	{
		for (int32 i = 0; i < UINT16_MAX; i++)
			GPacketHandler[i] = Handle_INVALID;
		GPacketHandler[PACKET_S_Login] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::S_Login>(Handle_S_Login, session, buffer, len); };
		GPacketHandler[PACKET_S_CreatePlayer] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::S_CreatePlayer>(Handle_S_CreatePlayer, session, buffer, len); };
		GPacketHandler[PACKET_S_EnterGame] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::S_EnterGame>(Handle_S_EnterGame, session, buffer, len); };
		GPacketHandler[PACKET_S_LeaveGame] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::S_LeaveGame>(Handle_S_LeaveGame, session, buffer, len); };
		GPacketHandler[PACKET_S_Spawn] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::S_Spawn>(Handle_S_Spawn, session, buffer, len); };
		GPacketHandler[PACKET_S_Despawn] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::S_Despawn>(Handle_S_Despawn, session, buffer, len); };
		GPacketHandler[PACKET_S_Move] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::S_Move>(Handle_S_Move, session, buffer, len); };
		GPacketHandler[PACKET_S_Chat] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::S_Chat>(Handle_S_Chat, session, buffer, len); };
	}

	static bool HandlePacket(PacketSessionRef& session, BYTE* buffer, int32 len)
	{
		PacketHeader* header = reinterpret_cast<PacketHeader*>(buffer);
		return GPacketHandler[header->id](session, buffer, len);
	}
	static SendBufferRef MakeSendBuffer(Protocol::C_Login& packet) { return MakeSendBuffer(packet, PACKET_C_Login); }
	static SendBufferRef MakeSendBuffer(Protocol::C_CreatePlayer& packet) { return MakeSendBuffer(packet, PACKET_C_CreatePlayer); }
	static SendBufferRef MakeSendBuffer(Protocol::C_EnterGame& packet) { return MakeSendBuffer(packet, PACKET_C_EnterGame); }
	static SendBufferRef MakeSendBuffer(Protocol::C_LeaveGame& packet) { return MakeSendBuffer(packet, PACKET_C_LeaveGame); }
	static SendBufferRef MakeSendBuffer(Protocol::C_Move& packet) { return MakeSendBuffer(packet, PACKET_C_Move); }
	static SendBufferRef MakeSendBuffer(Protocol::C_Chat& packet) { return MakeSendBuffer(packet, PACKET_C_Chat); }

private:
	template<typename PacketType, typename ProcessFunc>
	static bool HandlePacket(ProcessFunc func, PacketSessionRef& session, BYTE* buffer, int32 len)
	{
		PacketType packet;
		if (packet.ParseFromArray(buffer + sizeof(PacketHeader), len - sizeof(PacketHeader)) == false)
			return false;

		return func(session, packet);
	}

	template<typename T>
	static SendBufferRef MakeSendBuffer(T& packet, uint16 packet_id)
	{
		const uint16 dataSize = static_cast<uint16>(packet.ByteSizeLong());
		const uint16 packetSize = dataSize + sizeof(PacketHeader);

#if UE_BUILD_DEBUG + UE_BUILD_DEVELOPMENT + UE_BUILD_TEST + UE_BUILD_SHIPPING >= 1
		SendBufferRef sendBuffer = MakeShared<SendBuffer>(packetSize);
#else
		SendBufferRef sendBuffer = CORE_GLOBAL.GetSendBufferManager()->Open(packetSize);
#endif

		PacketHeader* header		= reinterpret_cast<PacketHeader*>(sendBuffer->Buffer());
		header->size				= packetSize;
		header->id					= packet_id;
		packet.SerializeToArray(&header[1], dataSize);
		sendBuffer->Close(packetSize);

		return sendBuffer;
	}
};