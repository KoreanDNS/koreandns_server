#include "pch.h"
#include "Player.h"

Player::Player()
{
	_playerInfo = new Protocol::PlayerInfo();
}

Player::~Player()
{
	delete _playerInfo;
}