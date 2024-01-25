#include "pch.h"
#include "ThreadManager.h"
#include "Thread.h"

ThreadManager::ThreadManager()
{
	_uniqueThreadId = 0;
}

ThreadManager::~ThreadManager()
{
}

bool ThreadManager::CreateThread(BaseIocpService* iocpServiceObject, uint32 stackSize, int priority)
{
	uint32 uniqueThreadId = InterlockedIncrement(&_uniqueThreadId);

	ThreadRef newThread = std::make_shared<Thread>(uniqueThreadId);
	newThread->Create(iocpServiceObject, stackSize, priority);
	_threads.emplace(uniqueThreadId, newThread);
	return true;
}