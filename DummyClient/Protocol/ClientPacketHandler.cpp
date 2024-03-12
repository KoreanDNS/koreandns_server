#include "pch.h"
#include "ClientPacketHandler.h"

#include "../../GameServer/Utils/ObjectUtils.h"
#include "GameContents/Room.h"
#include "GameSession.h"

PacketHandlerFunc GPacketHandler[UINT16_MAX];

bool Handle_INVALID(PacketSessionRef& session, BYTE* buffer, int32 len)
{
	UNREFERENCED_PARAMETER(buffer);
	UNREFERENCED_PARAMETER(len);

	session->Disconnect("Handle_INVALID");

	return false;
}

bool Handle_S_Login(PacketSessionRef& session, Protocol::S_Login& packet)
{
	// 캐릭터 선택창 정보들이 넘어온다.
	if (90 <= MathUtils::GetRandom(0, 100))
	{
		// 10% 확률로 캐릭터 만들기
		Protocol::C_CreatePlayer packet;
		packet.set_name("test");

		SendBufferRef sendBuffer = ClientPacketHandler::MakeSendBuffer(packet);
		session->Send(sendBuffer);
	}
	else
	{
		// 90% 확률로 선택한 캐릭터로 게임 접속하기
		Protocol::C_EnterGame packet;
		packet.set_player_slot_index(1);

		SendBufferRef sendBuffer = ClientPacketHandler::MakeSendBuffer(packet);
		session->Send(sendBuffer);
	}

	return true;
}

bool Handle_S_CreatePlayer(PacketSessionRef& session, Protocol::S_CreatePlayer& packet)
{
	Protocol::C_EnterGame enterGame;
	enterGame.set_player_slot_index(1);

	SendBufferRef sendBuffer = ClientPacketHandler::MakeSendBuffer(enterGame);
	session->Send(sendBuffer);
	return true;
}

bool Handle_S_EnterGame(PacketSessionRef& session, Protocol::S_EnterGame& packet)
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

bool Handle_S_LeaveGame(PacketSessionRef& session, Protocol::S_LeaveGame& packet)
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

bool Handle_S_Spawn(PacketSessionRef& session, Protocol::S_Spawn& packet)
{
	return true;
}

bool Handle_S_Despawn(PacketSessionRef& session, Protocol::S_Despawn& packet)
{
	return true;
}

bool Handle_S_Move(PacketSessionRef& session, Protocol::S_Move& packet)
{
	return true;
}

bool Handle_S_Chat(PacketSessionRef& session, Protocol::S_Chat& packet)
{
	return true;
}
