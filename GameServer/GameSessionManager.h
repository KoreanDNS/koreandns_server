#pragma once

using GameSessionRef = std::shared_ptr<class GameSession>;

class GameSessionManager
{
public:
	void Add(GameSessionRef session);
	void Remove(GameSessionRef session);
	void Broadcast(SendBufferRef sendBuffer);

private:
	std::mutex							_lock;
	std::unordered_set<GameSessionRef>	_sessions;
};

extern GameSessionManager GGameSessionManager;