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
	InitTLS();
}

ThreadManager::~ThreadManager()
{
	Join();
}

void ThreadManager::Launch(std::function<void(void)> callback)
{
	std::lock_guard scoped(_lock);

	_threads.push_back(std::thread([callback]()->void
	{
		InitTLS();
		callback();
		DestroyTLS();
	}));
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

void ThreadManager::InitTLS()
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

		JobQueueRef jobQueue = CORE_GLOBAL.GetGlobalQueue()->Pop();
		if (nullptr == jobQueue)
			break;

		jobQueue->Execute();
	}
}

void ThreadManager::DistributeReservedJobs()
{
	uint64 now = ::GetTickCount64();
	CORE_GLOBAL.GetJobTimer()->Distribute(now);
}
