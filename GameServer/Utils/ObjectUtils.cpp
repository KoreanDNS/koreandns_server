#include "pch.h"
#include "ObjectUtils.h"
#include "GameContents/Object/Player.h"
#include "GameSession.h"

std::atomic<int64> ObjectUtils::_s_idGenerator = 1;

ObjectRef ObjectUtils::CreateObject()
{
	// ID »ý¼º±â
	int64 newId = _s_idGenerator.fetch_add(1);

	//
	PlayerRef player = MakeSharedFromObjectPool<Player>();
	player->GetObjectInfo()->set_object_id(newId);

	//player->SetSession(session);
	//session->SetPlayer(player);

	return player;
}

