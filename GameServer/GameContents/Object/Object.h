#pragma once

///////////////////////////////////////////
// ObjectTypeId
class ObjectTypeId
{
	MAKE_SINGLETON(ObjectTypeId)

public:
	uint32 GetTypeId(uint8 typeId1, uint8 typeId2, uint8 typeId3, uint8 typeId4);
	uint32 GetPlayerTypeId()		{ return GetTypeId(Protocol::ObjectType::OBJECT_TYPE_CREATURE, Protocol::CreatureType::CREATURE_TYPE_PLAYER, 0, 0); }
	uint32 IsPlayerType(uint32 id)	{ return id == GetPlayerTypeId(); }
	uint32 GetMonsterTypeId()		{ return GetTypeId(Protocol::ObjectType::OBJECT_TYPE_CREATURE, Protocol::CreatureType::CREATURE_TYPE_MONSTER, 0, 0); }
	uint32 IsMonsterType(uint32 id)	{ return id == GetPlayerTypeId(); }

private:
	void Constructor()	{}
	void Destructor()	{}

private:
	union
	{
		uint32 typeId;
		struct
		{
			uint32 _typeId1 : 8;
			uint32 _typeId2 : 8;
			uint32 _typeId3 : 8;
			uint32 _typeId4 : 8;
		};
	};
};

///////////////////////////////////////////
// Object
class Object : public std::enable_shared_from_this<Object>
{
public:
	Object(Protocol::ObjectInfo* objectInfo);
	virtual ~Object();

	Protocol::ObjectInfo*	GetObjectInfo()						{ return _objectInfo; }
	Protocol::PosInfo*		GetPosInfo()						{ return _posInfo; }
	RoomRef					GetRoom()							{ return _room.load().lock(); }

	void					SetRoom(std::weak_ptr<Room> room)	{ _room.store(room); }

	bool					IsPlayer()							{ return ObjectTypeId::GetSingleton().IsPlayerType(_objectInfo->object_id() >> 32); }

protected:
	static std::atomic<int64>			_s_idGenerator;

	Protocol::ObjectInfo*				_objectInfo;
	Protocol::PosInfo*					_posInfo;
	std::atomic<std::weak_ptr<Room>>	_room;
};