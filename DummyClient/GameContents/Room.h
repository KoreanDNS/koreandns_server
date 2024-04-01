#pragma once

class Room : public JobQueue
{
public:
	Room()			= default;
	virtual ~Room()	= default;

	bool HandleEnterObject(ObjectRef object);
	bool HandleLeaveObject(ObjectRef object);
	void HandleMove(Protocol::S_Move packet);

	void UpdateTick();

	RoomRef GetRoomRef() { return static_pointer_cast<Room>(shared_from_this()); }

private:
	bool AddObject(ObjectRef object);
	bool RemoveObject(uint64 objectId);

	void Broadcast(SendBufferRef sendBuffer, uint64 exceptId = 0);

private:
	std::unordered_map<uint64/*objectId*/, ObjectRef>	_objects;
};

extern RoomRef GRoom;