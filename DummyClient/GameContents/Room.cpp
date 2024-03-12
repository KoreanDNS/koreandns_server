#include "pch.h"
#include "Room.h"
#include "GameSession.h"
#include "Object/Object.h"
#include "Object/Player.h"
#include "Protocol/ClientPacketHandler.h"
#include "Protocol/Protocol.pb.h"

RoomRef GRoom = std::make_shared<Room>();

Room::Room()
{
}

Room::~Room()
{
}

bool Room::HandleEnterObject(ObjectRef object)
{
	AddObject(object);
	if (object->IsPlayer())
	{
		PlayerRef player = std::static_pointer_cast<Player>(object);
		SessionRef session = player->GetSession();
		if (nullptr == session)
			return true;

		Protocol::C_Move packet;
		SendBufferRef sendBuffer = ClientPacketHandler::MakeSendBuffer(packet);
		session->Send(sendBuffer);
	}

	return true;
}

bool Room::HandleLeaveObject(ObjectRef object)
{
	if (nullptr == object)
		return false;

	uint64 objectId = object->GetObjectInfo()->object_id();
	bool success = RemoveObject(objectId);

	return success;
}

void Room::HandleMove(Protocol::S_Move packet)
{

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
