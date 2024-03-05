#include "pch.h"
#include "Player.h"

Player::Player()
{
}

Player::~Player()
{
	std::cout << "플레이어 소멸" << std::endl;
}

REGISTER_IMPLEMENTATION(ObjectTypeId::GetSingleton().GetPlayerTypeId() , Player)
