#include "pch.h"
#include "Player.h"

Player::Player(Protocol::ObjectInfo* objectInfo)
	: Creature(objectInfo)
{
}

Player::~Player()
{
}

REGISTER_IMPLEMENTATION(TypeId(Protocol::OBJECT_TYPE_CREATURE, Protocol::CREATURE_TYPE_PLAYER, 0, 0) , Player)