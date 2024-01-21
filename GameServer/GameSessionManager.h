#pragma once

using GameSessionRef = std::shared_ptr<class GameSession>;

class GameSessionManager
{
public:
	void Add(GameSessionRef session);
	void Remove(GameSessionRef session);
	void Broadcast(SendBufferRef send_buffer);

private:
	std::mutex					lock_;
	std::set<GameSessionRef>	sessions_;
};

extern GameSessionManager g_game_session_manager;