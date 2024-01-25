#include "pch.h"
#include "GameSessionManager.h"
#include "GameSession.h"

GameSessionManager GGameSessionManager;

#pragma TODO("WRITE_LOCK을 없애고 tbb 비동기를 이용할 수 있는지 확인해보자.")
void GameSessionManager::Add(GameSessionRef session)
{
	std::lock_guard scoped(_lock);
	_sessions.insert(session);
}

void GameSessionManager::Remove(GameSessionRef session)
{
	std::lock_guard scoped(_lock);
	_sessions.erase(session);
}

void GameSessionManager::Broadcast(SendBufferRef sendBuffer)
{
	std::lock_guard scoped(_lock);
	for (GameSessionRef session : _sessions)
	{
		session->Send(sendBuffer);
	}
}