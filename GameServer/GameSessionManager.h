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
#pragma TODO("vector로 변경하는 방법을 찾아보자.")
	std::unordered_set<GameSessionRef>	_sessions;
};

extern GameSessionManager GGameSessionManager;