#include "pch.h"
#include "Player.h"

Player::Player(Protocol::ObjectInfo* objectInfo)
	: Creature(objectInfo)
{
}

Player::~Player()
{
	uint32 id = static_cast<uint32>(_objectInfo->object_id());
#ifdef ADD_LOGGING_SYSTEM_V1
	ReportLog::Register(ReportLogType::CONSOLE_INFO, "플레이어 소멸 {}", id);
#endif // ADD_LOGGING_SYSTEM_V1
}

REGISTER_IMPLEMENTATION(TypeId(Protocol::OBJECT_TYPE_CREATURE, Protocol::CREATURE_TYPE_PLAYER, 0, 0) , Player)