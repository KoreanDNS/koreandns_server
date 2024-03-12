#include "pch.h"

#include <thread>
#include "Protocol/ClientPacketHandler.h"
#include "GameSession.h"

#ifdef ADD_EXECUTION_TIMER
ExecutionTimer GExecutionTimer;
#endif // ADD_EXECUTION_TIMER

enum
{
	WORKER_TICK = 64
};

void DoWorkerJob(ClientServiceRef& service)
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

///////////////////////////////////////////////////////////////////////////////////////////////
// 더미 테스트 용도이지만, 현재는 작업을 아직 하지 않아서 간단한 접속 테스트만 할 수 있는정도..
int main(void)
{
	ClientPacketHandler::Initialize();

	ClientServiceRef service = std::make_shared<ClientService>(
		NetworkAddress("127.0.0.1", 7777),
		std::make_shared<IocpCore>(),
		MakeSharedFromObjectPool<GameSession>, // TODO : SessionManager 등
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
#ifdef ADD_EXECUTION_TIMER
		GExecutionTimer.Start();
#endif // ADD_EXECUTION_TIMER
#ifdef ADD_LOGGING_SYSTEM_V1
		if (false == MainThreadLoopIocpCore::GetSingleton().Dispatch(10))
			break;
#endif // ADD_LOGGING_SYSTEM_V1
#ifdef ADD_EXECUTION_TIMER
		GExecutionTimer.Stop();
#endif // ADD_EXECUTION_TIMER
	}

	return 0;
}