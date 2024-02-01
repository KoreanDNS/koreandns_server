#include "pch.h"
#include "ObjectUtils.h"
#include "GameContents/Player.h"
#include "GameSession.h"

std::atomic<int64> ObjectUtils::_s_idGenerator = 1;

PlayerRef ObjectUtils::CreatePlayer(GameSessionRef session)
{
	// ID »ý¼º±â
	const int64 newID = _s_idGenerator.fetch_add(1);

	PlayerRef player = MakeSharedFromObjectPool<Player>();
	player->_playerInfo->set_object_id(newID);

	player->_session = session;
	session->_player.store(player);

	return player;
}

