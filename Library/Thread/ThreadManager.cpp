#include "pch.h"
#include "ThreadManager.h"
#include "..\Common\CoreTLS.h"
#include "../Common/CoreGlobal.h"
#include "../Job/GlobalQueue.h"

/*------------------
	ThreadManager
-------------------*/

ThreadManager::ThreadManager()
{
	// Main Thread
	InitializeTLS();
}

ThreadManager::~ThreadManager()
{
	Join();
}

#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
HANDLE ThreadManager::Launch(std::function<void(void)> callback)
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
void ThreadManager::Launch(std::function<void(void)> callback)
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
{
	std::lock_guard scoped(_lock);

	_threads.emplace_back(std::thread([callback]()->void
	{
		InitializeTLS();
		callback();
		DestroyTLS();
	}));

#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	return _threads.back().native_handle();
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
}

void ThreadManager::Join()
{
	for (std::thread& t : _threads)
	{
		if (t.joinable())
			t.join();
	}
	_threads.clear();
}

void ThreadManager::InitializeTLS()
{
	static std::atomic<uint32> SThreadId	= 1;
	LThreadId								= SThreadId.fetch_add(1);
}

void ThreadManager::DestroyTLS()
{

}

void ThreadManager::DoGlobalQueueWork()
{
	while (true)
	{
		uint64 now = ::GetTickCount64();
		if (LEndTickCount < now)
			break;

		JobQueueRef jobQueue = CORE_GLOBAL.GetGlobalQueue().Pop();
		if (nullptr == jobQueue)
			break;

		jobQueue->Execute();
	}
}

void ThreadManager::DistributeReservedJobs()
{
	uint64 now = ::GetTickCount64();
	CORE_GLOBAL.GetJobTimer().Distribute(now);
}
