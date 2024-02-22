#pragma once

class Object : public std::enable_shared_from_this<Object>
{
public:
	Object();
	virtual ~Object();

	Protocol::ObjectInfo*	GetObjectInfo()						{ return _objectInfo; }
	Protocol::PosInfo*		GetPosInfo()						{ return _posInfo; }
	RoomRef					GetRoom()							{ return _room.load().lock(); }

	void					SetRoom(std::weak_ptr<Room> room)	{ _room.store(room); }

	bool					IsPlayer()							{ return _isPlayer; }

protected:
	Protocol::ObjectInfo*				_objectInfo;
	Protocol::PosInfo*					_posInfo;
	std::atomic<std::weak_ptr<Room>>	_room;
	bool								_isPlayer = false;
};