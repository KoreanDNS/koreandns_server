#include "pch.h"
#include "ServerPacketHandler.h"
#include "Protocol.pb.h"
#include "GameSession.h"
#include "GameContents/Player.h"
#include "GameContents/Room.h"
#include "Utils/ObjectUtils.h"

PacketHandlerFunc GPacketHandler[UINT16_MAX];

bool Handle_INVALID(PacketSessionRef& session, BYTE* buffer, int32 len)
{
	PacketHeader* header = reinterpret_cast<PacketHeader*>(buffer);
	// TODO : Log
	return false;
}

bool Handle_C_LOGIN(PacketSessionRef& session, Protocol::C_LOGIN& packet)
{
	// TODO : DB에서 Account 정보 긁어온다
	// TODO : DB에서 유저 정보 긁어온다
	Protocol::S_LOGIN loginPacket;

	for (int32 i = 0; i < 3; ++i)
	{
		Protocol::PlayerInfo* player = loginPacket.add_players();
		player->set_x(MathUtils::GetRandom(0.f, 100.f));
		player->set_y(MathUtils::GetRandom(0.f, 100.f));
		player->set_z(MathUtils::GetRandom(0.f, 100.f));
		player->set_yaw(MathUtils::GetRandom(0.f, 45.f));
	}

	loginPacket.set_success(true);
	SEND_PACKET(loginPacket);

	return true;
}

bool Handle_C_ENTER_GAME(PacketSessionRef& session, Protocol::C_ENTER_GAME& packet)
{
	// 플레이어 생성
	PlayerRef player = ObjectUtils::CreatePlayer(std::static_pointer_cast<GameSession>(session));

	// 방에 입장
	GRoom->HandleEnterPlayerLocked(player);

	return true;
}

bool Handle_C_LEAVE_GAME(PacketSessionRef& session, Protocol::C_LEAVE_GAME& packet)
{
	auto gameSession = std::static_pointer_cast<GameSession>(session);
	PlayerRef player = gameSession->_player.load();
	if (nullptr == player)
		return false;

	RoomRef room = player->_room.load().lock();
	if (nullptr == room)
		return false;

	room->HandleLeavePlayerLocked(player);

	return true;
}

bool Handle_C_CHAT(PacketSessionRef& session, Protocol::C_CHAT& packet)
{
	return true;
}
