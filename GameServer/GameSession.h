#pragma once

#include "Network/Session.h"

class GameSession : public PacketSession
{
public:
	~GameSession()
	{
		PlayerRef p = _player.load();
		std::cout << "~GameSession" << std::endl;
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
