#pragma once

///////////////////////////////////////////
// TypeId
class TypeId
{
public:
	TypeId()																																			{}
	TypeId(uint32 typeId) : _typeId(typeId)																												{}
	TypeId(uint8 typeId1, uint8 typeId2, uint8 typeId3, uint8 typeId4) : _typeId1(typeId1), _typeId2(typeId2),  _typeId3(typeId3), _typeId4(typeId4)	{}

	bool IsEnv()						{ return _typeId1 == Protocol::ObjectType::OBJECT_TYPE_ENV; }
	bool IsCreature()					{ return _typeId1 == Protocol::ObjectType::OBJECT_TYPE_CREATURE; }
	bool IsItem()						{ return _typeId1 == Protocol::ObjectType::OBJECT_TYPE_ITEM; }
	bool IsSkill()						{ return _typeId1 == Protocol::ObjectType::OBJECT_TYPE_SKILL; }
	bool IsProjectile()					{ return _typeId1 == Protocol::ObjectType::OBJECT_TYPE_PROJECTILE; }

	bool IsPlayer()						{ return IsCreature() && _typeId2 == Protocol::CreatureType::CREATURE_TYPE_PLAYER; }
	bool IsMonster()					{ return IsCreature() && _typeId2 == Protocol::CreatureType::CREATURE_TYPE_MONSTER; }
	bool IsNPC()						{ return IsCreature() && _typeId2 == Protocol::CreatureType::CREATURE_TYPE_NPC; }

	void	SetTypeId(uint64 objectId)	{ _typeId = static_cast<uint32>(objectId >> 32); }
	TypeId	GetTypeId()					{ return *this; }

	//uint32 GetTypeId(uint8 typeId1, uint8 typeId2, uint8 typeId3, uint8 typeId4);
	//uint32 GetTypeId(uint64 objectId)	{ return static_cast<uint32>(objectId >> 32); }
	//uint32 GetPlayerTypeId()			{ return }
	//uint32 GetMonsterTypeId()			{ return GetTypeId(Protocol::ObjectType::OBJECT_TYPE_CREATURE, Protocol::CreatureType::CREATURE_TYPE_MONSTER, 0, 0); }

public:
	union
	{
		uint32 _typeId;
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

	bool					IsPlayer()							{ return _typeId.IsPlayer(); }

protected:
	static std::atomic<int64>			_s_idGenerator;
	TypeId								_typeId;
	Protocol::ObjectInfo*				_objectInfo;
	Protocol::PosInfo*					_posInfo;
	std::atomic<std::weak_ptr<Room>>	_room;
};