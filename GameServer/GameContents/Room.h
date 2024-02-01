#pragma once

class Room : public std::enable_shared_from_this<Room>
{
public:
	Room();
	virtual ~Room();

	bool HandleEnterPlayerLocked(PlayerRef player);
	bool HandleLeavePlayerLocked(PlayerRef player);

private:
	bool EnterPlayer(PlayerRef player);
	bool LeavePlayer(uint64 objectId);

	void Broadcast(SendBufferRef sendBuffer, uint64 exceptId = 0);

private:
	std::mutex								_lock;
	std::unordered_map<uint64, PlayerRef>	_players;
};

extern RoomRef GRoom;