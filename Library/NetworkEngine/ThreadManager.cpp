#include "pch.h"
#include "ThreadManager.h"
#include "Thread.h"

ThreadManager::ThreadManager()
{
	unique_thread_id_ = 0;
}

ThreadManager::~ThreadManager()
{
}

bool ThreadManager::CreateThread(BaseIocpService* iocp_service_object, uint32 stack_size, int priority)
{
	uint32 unique_thread_id = InterlockedIncrement(&unique_thread_id_);

	ThreadRef new_thread = std::make_shared<Thread>(unique_thread_id);
	new_thread->Create(iocp_service_object, stack_size, priority);
	threads_.emplace(unique_thread_id, new_thread);
	return true;
}