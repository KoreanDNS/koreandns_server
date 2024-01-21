#include "pch.h"
#include "GameSessionManager.h"
#include "GameSession.h"

GameSessionManager g_game_session_manager;

#pragma TODO("WRITE_LOCK을 없애고 tbb 비동기를 이용할 수 있는지 확인해보자.")
void GameSessionManager::Add(GameSessionRef session)
{
	std::lock_guard scoped(lock_);
	sessions_.insert(session);
}

void GameSessionManager::Remove(GameSessionRef session)
{
	std::lock_guard scoped(lock_);
	sessions_.erase(session);
}

void GameSessionManager::Broadcast(SendBufferRef send_buffer)
{
	std::lock_guard scoped(lock_);
	for (GameSessionRef session : sessions_)
	{
		session->Send(send_buffer);
	}
}