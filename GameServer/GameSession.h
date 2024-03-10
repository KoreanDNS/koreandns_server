#pragma once

#include "GameContents/Room.h"
#include "Network/Session.h"
#include "GameContents/Object/Player.h"

class GameSession : public PacketSession
{
public:
	~GameSession()
	{
		ObjectRef ref = _player.load();
#ifdef ADD_EXECUTION_TIMER
		GRoom->DOASYNC(Room::HandleLeaveObject, ref);
#else // ADD_EXECUTION_TIMER
		GRoom->DoAsync(&Room::HandleLeaveObject, ref);
#endif // ADD_EXECUTION_TIMER
	}

	virtual void	OnConnected()							override;
	virtual void	OnDisconnected()						override;
	virtual void	OnRecvPacket(BYTE* buffer, int32 len)	override;
	virtual void	OnSend(int32 len)						override;

	void			SetPlayer(PlayerRef player)	{ _player.store(player); }
	PlayerRef		GetPlayer()					{ return _player.load(); }

private:
	std::atomic<PlayerRef> _player;
};
