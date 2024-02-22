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
bool Handle_C_Login(PacketSessionRef& session, Protocol::C_Login& packet);
bool Handle_C_CreatePlayer(PacketSessionRef& session, Protocol::C_CreatePlayer& packet);
bool Handle_C_EnterGame(PacketSessionRef& session, Protocol::C_EnterGame& packet);
bool Handle_C_LeaveGame(PacketSessionRef& session, Protocol::C_LeaveGame& packet);
bool Handle_C_Move(PacketSessionRef& session, Protocol::C_Move& packet);
bool Handle_C_Chat(PacketSessionRef& session, Protocol::C_Chat& packet);

class ServerPacketHandler
{
public:
	static void Initialize()
	{
		for (int32 i = 0; i < UINT16_MAX; i++)
			GPacketHandler[i] = Handle_INVALID;
		GPacketHandler[PACKET_C_Login] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::C_Login>(Handle_C_Login, session, buffer, len); };
		GPacketHandler[PACKET_C_CreatePlayer] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::C_CreatePlayer>(Handle_C_CreatePlayer, session, buffer, len); };
		GPacketHandler[PACKET_C_EnterGame] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::C_EnterGame>(Handle_C_EnterGame, session, buffer, len); };
		GPacketHandler[PACKET_C_LeaveGame] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::C_LeaveGame>(Handle_C_LeaveGame, session, buffer, len); };
		GPacketHandler[PACKET_C_Move] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::C_Move>(Handle_C_Move, session, buffer, len); };
		GPacketHandler[PACKET_C_Chat] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::C_Chat>(Handle_C_Chat, session, buffer, len); };
	}

	static bool HandlePacket(PacketSessionRef& session, BYTE* buffer, int32 len)
	{
		PacketHeader* header = reinterpret_cast<PacketHeader*>(buffer);
		return GPacketHandler[header->id](session, buffer, len);
	}
	static SendBufferRef MakeSendBuffer(Protocol::S_Login& packet) { return MakeSendBuffer(packet, PACKET_S_Login); }
	static SendBufferRef MakeSendBuffer(Protocol::S_CreatePlayer& packet) { return MakeSendBuffer(packet, PACKET_S_CreatePlayer); }
	static SendBufferRef MakeSendBuffer(Protocol::S_EnterGame& packet) { return MakeSendBuffer(packet, PACKET_S_EnterGame); }
	static SendBufferRef MakeSendBuffer(Protocol::S_LeaveGame& packet) { return MakeSendBuffer(packet, PACKET_S_LeaveGame); }
	static SendBufferRef MakeSendBuffer(Protocol::S_Spawn& packet) { return MakeSendBuffer(packet, PACKET_S_Spawn); }
	static SendBufferRef MakeSendBuffer(Protocol::S_Despawn& packet) { return MakeSendBuffer(packet, PACKET_S_Despawn); }
	static SendBufferRef MakeSendBuffer(Protocol::S_Move& packet) { return MakeSendBuffer(packet, PACKET_S_Move); }
	static SendBufferRef MakeSendBuffer(Protocol::S_Chat& packet) { return MakeSendBuffer(packet, PACKET_S_Chat); }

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