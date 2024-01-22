#include "pch.h"

#include "GameSession.h"

#include "GameSessionManager.h"
#include "Memory/SendBuffer.h"
#include "Protocol/Protocol.pb.h"

int main(void)
{
	ServerServiceRef service = std::make_shared<ServerService>(
		NetworkAddress("127.0.0.1", 7777),
		MakeSharedFromObjectPool<GameSession>,
		1000);

	ASSERT_CRASH(service->Start());

	return 0;
}
