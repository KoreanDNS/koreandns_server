#include "pch.h"
#include "Player.h"

Player::Player(Protocol::ObjectInfo* objectInfo)
	: Creature(objectInfo)
{
}

Player::~Player()
{
	uint32 id = static_cast<uint32>(_objectInfo->object_id());
	ReportLog::Register(ReportLogType::CONSOLE_INFO, "플레이어 소멸 {}", id);
}

REGISTER_IMPLEMENTATION(ObjectTypeId::GetSingleton().GetPlayerTypeId() , Player)
