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

	bool CreateThread(BaseIocpService* iocpServiceObject, uint32 stackSize, int priority);

private:
	std::unordered_map<uint32, ThreadRef>	_threads;
	uint32									_uniqueThreadId;
};