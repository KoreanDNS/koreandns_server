#include "pch.h"
#include "GameSession.h"
#include "GameSessionManager.h"
#include "Protocol/ClientPacketHandler.h"

#ifdef ADD_EXECUTION_TIMER
ExecutionTimer GPacketExecutionTimer;
#endif // ADD_EXECUTION_TIMER

void GameSession::OnConnected()
{
	GGameSessionManager.Add(static_pointer_cast<GameSession>(shared_from_this()));

	if (95 <= MathUtils::GetRandom(0, 100))
		Disconnect(nullptr);

	static std::atomic<uint32> genId = 1;
	Protocol::C_Login loginPacket;
	loginPacket.set_uniqueid(std::format("abc{}", genId.fetch_add(1)));

	SendBufferRef sendBuffer = ClientPacketHandler::MakeSendBuffer(loginPacket);
	Send(sendBuffer);
}

void GameSession::OnDisconnected()
{
	GGameSessionManager.Remove(static_pointer_cast<GameSession>(shared_from_this()));
}

void GameSession::OnRecvPacket(BYTE* buffer, int32 len)
{
	if (95 <= MathUtils::GetRandom(0, 100))
		Disconnect(nullptr);

	PacketSessionRef session = GetPacketSessionRef();

#ifdef ADD_EXECUTION_TIMER
	GPacketExecutionTimer.Start();
#endif // ADD_EXECUTION_TIMER
	ClientPacketHandler::HandlePacket(session, buffer, len);
#ifdef ADD_EXECUTION_TIMER
	int64 durationMillisecond = GPacketExecutionTimer.Stop();
	if (10 < durationMillisecond)
	{
		PacketHeader* header = reinterpret_cast<PacketHeader*>(buffer);
#ifdef ADD_LOGGING_SYSTEM_V1
		ReportLog::Register(ReportLogType::CONSOLE_CRITICAL, "PacketId [{}], {}ms", header->id, durationMillisecond);
#endif // ADD_LOGGING_SYSTEM_V1
	}
#endif // ADD_EXECUTION_TIMER
}

void GameSession::OnSend(int32 len)
{
	if (95 <= MathUtils::GetRandom(0, 100))
		Disconnect(nullptr);
}
