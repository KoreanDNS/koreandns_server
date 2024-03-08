#pragma once
#include "Common/Factory.h"
#include "GameContents/Room.h"
#include "GameContents/Object/Creature.h"

class Player : public Creature
{
public:
	REGISTER(Player)

	Player(Protocol::ObjectInfo* objectInfo);
	virtual ~Player();

	GameSessionRef			GetSession()						{ return _session.lock(); }
	void					SetSession(GameSessionRef session)	{ _session = session; }

private:
	std::weak_ptr<GameSession> _session;
};

