#include "pch.h"
#include "Room.h"
#include "Player.h"
#include "GameSession.h"
#include "Protocol/Protocol.pb.h"
#include "Protocol/ServerPacketHandler.h"

RoomRef GRoom = std::make_shared<Room>();

Room::Room()
{
}

Room::~Room()
{
}

bool Room::HandleEnterPlayerLocked(PlayerRef player)
{
	std::lock_guard scoped(_lock);
	bool success = EnterPlayer(player);

	// 랜덤 위치
	player->_playerInfo->set_x(MathUtils::GetRandom(0.f, 500.f));
	player->_playerInfo->set_y(MathUtils::GetRandom(0.f, 500.f));
	player->_playerInfo->set_z(MathUtils::GetRandom(0.f, 500.f));
	player->_playerInfo->set_yaw(MathUtils::GetRandom(0.f, 100.f));

	// 입장 사실을 신입 플레이어에게 알린다.
	Protocol::S_ENTER_GAME enterGamePacket;
	enterGamePacket.set_success(success);

	Protocol::PlayerInfo* playerInfo = new Protocol::PlayerInfo;
	playerInfo->CopyFrom(*player->_playerInfo);
	enterGamePacket.set_allocated_player(playerInfo);

	SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(enterGamePacket);
	if (auto session = player->_session.lock())
		session->Send(sendBuffer);

	// 입장 사실을 다른 플레이어에게 알린다.
	{
		Protocol::S_SPAWN spawnPacket;

		Protocol::PlayerInfo* playerInfo = spawnPacket.add_players();
		playerInfo->CopyFrom(*player->_playerInfo);

		SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(spawnPacket);
		Broadcast(sendBuffer, player->_playerInfo->object_id());
	}

	// 기존 입장한 플레이어 목록을 신입 플레이어한테 전송해준다.
	{
		Protocol::S_SPAWN spawnPacket;

		for (auto& item : _players)
		{
			Protocol::PlayerInfo* playerInfo = spawnPacket.add_players();
			playerInfo->CopyFrom(*item.second->_playerInfo);

			SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(spawnPacket);
			if (auto session = player->_session.lock())
				session->Send(sendBuffer);
		}
	}

	return false;
}

bool Room::HandleLeavePlayerLocked(PlayerRef player)
{
	if (nullptr == player)
		return false;

	std::lock_guard scoped(_lock);

	uint64 objectId = player->_playerInfo->object_id();
	bool success = LeavePlayer(objectId);

	// 퇴장 사실을 퇴장하는 플레이어에게 알린다.
	{
		Protocol::S_LEAVE_GAME leaveGamePacket;

		SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(leaveGamePacket);
		if (auto session = player->_session.lock())
			session->Send(sendBuffer);
	}

	// 퇴장 사실을 알린다.
	{
		Protocol::S_DESPAWN despawnPacket;
		despawnPacket.add_object_ids(objectId);

		SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(despawnPacket);
		Broadcast(sendBuffer, objectId);

		if (auto session = player->_session.lock())
			session->Send(sendBuffer);
	}

	return success;
}

bool Room::EnterPlayer(PlayerRef player)
{
	if (_players.find(player->_playerInfo->object_id()) != _players.end())
		return false;

	_players.emplace(player->_playerInfo->object_id(), player);
	player->_room.store(shared_from_this());

	return true;
}

bool Room::LeavePlayer(uint64 objectId)
{
	// 없다면 문제가 있다.
	if (_players.find(objectId) == _players.end())
		return false;

	PlayerRef player = _players[objectId];
	player->_room.store(std::weak_ptr<Room>());
	_players.erase(objectId);

	return true;
}

void Room::Broadcast(SendBufferRef sendBuffer, uint64 exceptId)
{
	// TODO : 만약 순회 도중에 플레이어가 나간다면 문제가 생길 수 있다. 이런 경우 다른 곳에 복사하여 복사본을 돌리는 게 좋다.
	for (auto& item :  _players)
	{
		PlayerRef player = item.second;
		if (exceptId == player->_playerInfo->object_id())
			continue;

		if (GameSessionRef session = player->_session.lock())
			session->Send(sendBuffer);
	}
}
