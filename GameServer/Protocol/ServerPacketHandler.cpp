#include "pch.h"
#include "ServerPacketHandler.h"
#include "Protocol.pb.h"
#include "GameSession.h"
#include "GameContents/Object/Player.h"
#include "GameContents/Room.h"
#include "Utils/ObjectUtils.h"

PacketHandlerFunc GPacketHandler[UINT16_MAX];

bool Handle_INVALID(PacketSessionRef& session, BYTE* buffer, int32 len)
{
	UNREFERENCED_PARAMETER(session);

	PacketHeader* header = reinterpret_cast<PacketHeader*>(buffer);
	// TODO : Log
	return false;
}

bool Handle_C_Login(PacketSessionRef& session, Protocol::C_Login& packet)
{
	// TODO : DB에서 Account 정보 긁어온다
	// TODO : DB에서 유저 정보 긁어온다
	Protocol::S_Login loginPacket;

	for (int32 i = 0; i < 3; ++i)
	{
		Protocol::LobbyPlayerInfo*	player	= loginPacket.add_players();
		Protocol::StatInfo*			posInfo	= player->mutable_stat_info();
		/*posInfo->set_x(MathUtils::GetRandom(0.f, 100.f));
		posInfo->set_y(MathUtils::GetRandom(0.f, 100.f));
		posInfo->set_z(MathUtils::GetRandom(0.f, 100.f));
		posInfo->set_yaw(MathUtils::GetRandom(0.f, 45.f));*/
	}

	loginPacket.set_success(true);
	SEND_PACKET(loginPacket);

	return true;
}

bool Handle_C_CreatePlayer(PacketSessionRef& session, Protocol::C_CreatePlayer& packet)
{
	return true;
}

bool Handle_C_EnterGame(PacketSessionRef& session, Protocol::C_EnterGame& packet)
{
	GameSessionRef gameSession = std::static_pointer_cast<GameSession>(session);
	//gameSession->GetPlayer()->IsPlayer()

	// 오브젝트 생성
#pragma TODO("나중에~ DB에서 얻어온 정보를 바탕으로 오브젝트를 생성해야함..")
	ObjectRef object = ObjectUtils::CreatePlayer(static_pointer_cast<GameSession>(session));

	// 방에 입장
#ifdef ADD_EXECUTION_TIMER
	GRoom->DOASYNC(Room::HandleEnterObject, object);
#else // ADD_EXECUTION_TIMER
	GRoom->DoAsync(&Room::HandleEnterObject, object);
#endif // ADD_EXECUTION_TIMER

	return true;
}

bool Handle_C_LeaveGame(PacketSessionRef& session, Protocol::C_LeaveGame& packet)
{
	UNREFERENCED_PARAMETER(packet);

	GameSessionRef gameSession = std::static_pointer_cast<GameSession>(session);
	ObjectRef player = gameSession->GetPlayer();
	if (nullptr == player)
		return false;

	RoomRef room = player->GetRoom();
	if (nullptr == room)
		return false;

#ifdef ADD_EXECUTION_TIMER
	GRoom->DOASYNC(Room::HandleLeaveObject, player);
#else // ADD_EXECUTION_TIMER
	GRoom->DoAsync(&Room::HandleLeaveObject, player);
#endif // ADD_EXECUTION_TIMER

	return true;
}

bool Handle_C_Move(PacketSessionRef& session, Protocol::C_Move& packet)
{
	GameSessionRef gameSession = std::static_pointer_cast<GameSession>(session);
	PlayerRef player = gameSession->GetPlayer();
	if (nullptr == player)
		return false;

	RoomRef room = player->GetRoom();
	if (nullptr == room)
		return false;

#ifdef ADD_EXECUTION_TIMER
	GRoom->DOASYNC(Room::HandleMove, packet);
#else // ADD_EXECUTION_TIMER
	GRoom->DoAsync(&Room::HandleMove, packet);
#endif // ADD_EXECUTION_TIMER

	return true;
}

bool Handle_C_Chat(PacketSessionRef& session, Protocol::C_Chat& packet)
{
	return true;
}
