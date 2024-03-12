#include "pch.h"
#include "ObjectUtils.h"
#include "GameContents/Object/Player.h"
#include "GameSession.h"

ObjectRef ObjectUtils::CreateObject()
{
#pragma TODO("지금은 플레이어를 강제로 만들고 있지만, 추후에는 DB에서 읽어온 정보를 바탕으로 오브젝트를 만들어야 함")
	Protocol::ObjectInfo objectInfo;
	objectInfo.set_object_id(static_cast<uint64>(TypeId(Protocol::OBJECT_TYPE_CREATURE, Protocol::CREATURE_TYPE_PLAYER, 0, 0)._typeId) << 32);
	ObjectRef object = OBJECT_FACTORY.Create(&objectInfo);
	return object;
}

#pragma TODO("이걸 일일이 함수로 만드는 게 맞는건가? object단에서 가상 함수를 제공하여 사용하는 게 바람직해 보이네.. 나중에 수정해보자.")
ObjectRef ObjectUtils::CreatePlayer(GameSessionRef session)
{
	PlayerRef player = std::static_pointer_cast<Player>(CreateObject());
	player->SetSession(session);
	session->SetPlayer(player);

	return player;
}