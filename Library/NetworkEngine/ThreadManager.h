#pragma once

#include <atomic>
#include <unordered_map>
#include "../Common/Types.h"

class Thread;
class ServiceObject;

class ThreadManager
{
public:
	ThreadManager();
	~ThreadManager();

	bool CreateThread(BaseIocpService* iocp_service_object, uint32 stack_size, int priority);

private:
	std::unordered_map<uint32, ThreadRef>	threads_;
	uint32									unique_thread_id_;
};