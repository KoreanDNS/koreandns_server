#include "pch.h"
#include "GameSession.h"
#include "GameSessionManager.h"

void GameSession::OnConnected()
{
	GGameSessionManager.Add(static_pointer_cast<GameSession>(shared_from_this()));
}

void GameSession::OnDisconnected()
{
	GGameSessionManager.Remove(static_pointer_cast<GameSession>(shared_from_this()));
}

int32 GameSession::OnRecvPacket(BYTE* buffer, int32 len)
{
	PacketHeader header = *((PacketHeader*)buffer);
	std::cout << "Packet ID : " << header.id << "Size : " << header.size << std::endl;

	return len;
}

void GameSession::OnSend(int32 len)
{
	std::cout << "OnSend Len = " << len << std::endl;
}
