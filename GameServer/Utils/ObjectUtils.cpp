#include "pch.h"
#include "ObjectUtils.h"
#include "GameContents/Object/Player.h"
#include "GameSession.h"

ObjectRef ObjectUtils::CreateObject()
{
	//
	Protocol::ObjectInfo objectInfo;
	objectInfo.set_object_id(static_cast<uint64>(ObjectTypeId::GetSingleton().GetPlayerTypeId()) << 32);
	ObjectRef object = OBJECT_FACTORY.Create(&objectInfo);
	return object;
}

ObjectRef ObjectUtils::CreatePlayer(GameSessionRef session)
{
	PlayerRef player = std::static_pointer_cast<Player>(CreateObject());
	player->SetSession(session);
	session->SetPlayer(player);

	return player;
}