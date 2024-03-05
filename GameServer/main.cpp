#include "pch.h"

#include "GameSession.h"

#include "GameSessionManager.h"
#include "GameContents/Room.h"
#include "Memory/SendBuffer.h"
#include "Protocol/Protocol.pb.h"
#include "Protocol/ServerPacketHandler.h"
#include "../Library/Thread/ThreadManager.h"
#include "GameContents/Object/Player.h"
#include "Utils/ObjectUtils.h"

enum
{
	WORKER_TICK = 64
};

void DoWorkerJob(ServerServiceRef& service)
{
#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	while (false == service->IsExitRequestedThread())
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
	while (true)
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
	{
		LEndTickCount = ::GetTickCount64() + WORKER_TICK;

		// 네트워크 입출력 처리 -> 인게임 로직까지 (패킷 핸들러에 의해)
		service->GetIocpCore()->Dispatch(10);

		// 예약된 일감 처리
		ThreadManager::DistributeReservedJobs();

		// 글로벌 큐
		ThreadManager::DoGlobalQueueWork();
	}
}

int main(void)
{
	//g_hModuleIOHandle = CreateIoCompletionPort( INVALID_HANDLE_VALUE, NULL, 0, 0);
	ServerPacketHandler::Initialize();

	ServerServiceRef service = std::make_shared<ServerService>(
		NetworkAddress("127.0.0.1", 7777),
		std::make_shared<IocpCore>(),
		MakeSharedFromObjectPool<GameSession>,
		1000);

	ASSERT_CRASH(service->Start());

	for (int32 i = 0; i < 5; i++)
	{
#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
		HANDLE handle = CORE_GLOBAL.GetThreadManager().Launch([&service]()->void
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
		CORE_GLOBAL.GetThreadManager().Launch([&service]()->void
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
		{
			DoWorkerJob(service);
		});

#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
		service->SetThreadHandle(handle);
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
	}

	while (true)
	{
		DoWorkerJob(service);
	}

	//Protocol::S_Login pkt;
	//auto x = pkt.players();

	//auto sendBuffer = ServerPacketHandler::MakeSendBuffer(pkt);

	////while (true)
	////{
	////	//GGameSessionManager.Broadcast()
	////}

	//char sendData[1000] = "Hello World";

	//while (true)
	//{
	//	//SendBufferRef sendBuffer		= CORE_GLOBAL.GetSendBufferManager()->Open();

	//	//BYTE* buffer					= sendBuffer->Buffer();
	//	//((PacketHeader*)buffer)->size	= (sizeof(sendData) + sizeof(PacketHeader));
	//	//((PacketHeader*)buffer)->id	= 1; // 1 : Hello Msg
	//	//::memcpy(&buffer[4], sendData, sizeof(sendData));
	//	//sendBuffer->Close((sizeof(sendData) + sizeof(PacketHeader)));

	//	//GGameSessionManager.Broadcast(sendBuffer);

	//	//std::this_thread::sleep_for(std::chrono::milliseconds(250));
	//}

	return 0;
}
