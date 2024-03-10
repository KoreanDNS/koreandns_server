#include "pch.h"
#include "Room.h"
#include "GameSession.h"
#include "Object/Object.h"
#include "Object/Player.h"
#include "Protocol/Protocol.pb.h"
#include "Protocol/ServerPacketHandler.h"

RoomRef GRoom = std::make_shared<Room>();

Room::Room()
{
}

Room::~Room()
{
}

bool Room::HandleEnterObject(ObjectRef object)
{
	bool success = AddObject(object);

	// 랜덤 위치
	object->GetPosInfo()->set_x(MathUtils::GetRandom(0.f, 500.f));
	object->GetPosInfo()->set_y(MathUtils::GetRandom(0.f, 500.f));
	object->GetPosInfo()->set_z(100.f);
	object->GetPosInfo()->set_yaw(MathUtils::GetRandom(0.f, 100.f));

	// 입장 사실을 신입 플레이어에게 알린다
	if (object->IsPlayer())
	{
		PlayerRef player = std::static_pointer_cast<Player>(object);
		Protocol::S_EnterGame enterGamePacket;
		enterGamePacket.set_success(success);

		Protocol::ObjectInfo* playerInfo = new Protocol::ObjectInfo;
		playerInfo->CopyFrom(*object->GetObjectInfo());
		enterGamePacket.set_allocated_player(playerInfo);

		SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(enterGamePacket);
		if (GameSessionRef session = player->GetSession())
			session->Send(sendBuffer);
	}

	// 입장 사실을 다른 플레이어에게 알린다.
	{
		Protocol::S_Spawn spawnPacket;

		Protocol::ObjectInfo* objectInfo = spawnPacket.add_objects ();
		objectInfo->CopyFrom(*object->GetObjectInfo());

		SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(spawnPacket);
		Broadcast(sendBuffer, object->GetObjectInfo()->object_id());
	}

	// 기존 입장한 플레이어 목록을 신입 플레이어한테 전송해준다.
	//if (object->IsPlayer())
	//{
	//	PlayerRef player = std::static_pointer_cast<Player>(object);
	//	Protocol::S_Spawn spawnPacket;

	//	for (auto& item : _objects)
	//	{
	//		Protocol::ObjectInfo* objectInfo = spawnPacket.add_objects();
	//		objectInfo->CopyFrom(*item.second->GetObjectInfo());

	//		SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(spawnPacket);
	//		if (GameSessionRef session = player->GetSession())
	//			session->Send(sendBuffer);
	//	}
	//}

	return false;
}

bool Room::HandleLeaveObject(ObjectRef object)
{
	if (nullptr == object)
		return false;

	uint64 objectId = object->GetObjectInfo()->object_id();
	bool success = RemoveObject(objectId);

	// 퇴장 사실을 퇴장하는 플레이어에게 알린다.
	if (object->IsPlayer())
	{
		PlayerRef player = static_pointer_cast<Player>(object);
		Protocol::S_LeaveGame leaveGamePacket;

		SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(leaveGamePacket);
		if (GameSessionRef session = player->GetSession())
			session->Send(sendBuffer);
	}

	// 퇴장 사실을 알린다.
	{
		Protocol::S_Despawn despawnPacket;
		despawnPacket.add_object_ids(objectId);

		SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(despawnPacket);
		Broadcast(sendBuffer, objectId);

		if (object->IsPlayer())
		{
			PlayerRef player = static_pointer_cast<Player>(object);
			if (GameSessionRef session = player->GetSession())
				session->Send(sendBuffer);
		}
	}

	return success;
}

void Room::HandleMove(Protocol::C_Move packet)
{
#pragma TODO("이동 처리를 무조건 수용하면 안 되고, 이동 가능한지 먼저 확인 후 적용해야 한다.[클라 공격]")
#pragma TODO("검사를 좀 더 적극적으로 해야함.. 플레이어가 object_id로 찾기 때문에 확실히 내 정보가 맞는지도 필요")

	uint64 objectId = packet.info().object_id();
	if (_objects.find(objectId) == _objects.end())
		return;

	if (false == _objects[objectId]->IsPlayer())
		return;

	PlayerRef player = static_pointer_cast<Player>(_objects[objectId]);
	player->GetPosInfo()->CopyFrom(packet.info());

	// 이동 사실을 알린다 (본인 포함? 빼고?)
	Protocol::S_Move movePacket;
	Protocol::PosInfo* info = movePacket.mutable_info();
	info->CopyFrom(packet.info());

	SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(movePacket);
	Broadcast(sendBuffer);
}

void Room::UpdateTick()
{
#ifdef ADD_EXECUTION_TIMER
	DOTIMER(100, Room::UpdateTick);
#else // ADD_EXECUTION_TIMER
	DoTimer(100, &Room::UpdateTick);
#endif // ADD_EXECUTION_TIMER
}

bool Room::AddObject(ObjectRef object)
{
	if (_objects.find(object->GetObjectInfo()->object_id()) != _objects.end())
		return false;

	_objects.emplace(object->GetObjectInfo()->object_id(), object);
	object->SetRoom(GetRoomRef());

	return true;
}

bool Room::RemoveObject(uint64 objectId)
{
	// 없다면 문제가 있다.
	if (_objects.find(objectId) == _objects.end())
		return false;

	if (false == _objects[objectId]->IsPlayer())
		return false;

	PlayerRef player = static_pointer_cast<Player>(_objects[objectId]);

	std::atomic<std::weak_ptr<Room>> room;
	room.store(std::weak_ptr<Room>());

	if (player)
		player->SetRoom(std::weak_ptr<Room>());

	_objects.erase(objectId);

	return true;
}

void Room::Broadcast(SendBufferRef sendBuffer, uint64 exceptId)
{
	// TODO : 만약 순회 도중에 플레이어가 나간다면 문제가 생길 수 있다. 이런 경우 다른 곳에 복사하여 복사본을 돌리는 게 좋다.
	for (auto& item : _objects)
	{
		if (false == item.second->IsPlayer())
			continue;

		PlayerRef player = static_pointer_cast<Player>(item.second);
		if (exceptId == player->GetObjectInfo()->object_id())
			continue;

		if (GameSessionRef session = player->GetSession())
			session->Send(sendBuffer);
	}
}
