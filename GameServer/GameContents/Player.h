#pragma once
#include "Room.h"
#include "Protocol/Struct.pb.h"

class Player
{
public:
	Player();
	virtual ~Player();

public:
	Protocol::PlayerInfo*				_playerInfo;
	std::weak_ptr<GameSession>			_session;
	std::atomic<std::weak_ptr<Room>>	_room;
};

