#pragma once

#include <thread>
#include <functional>
#include <mutex>

/*------------------
	ThreadManager
-------------------*/

class ThreadManager
{
public:
	ThreadManager();
	~ThreadManager();

	void	Launch(class Service* service, std::function<void(void)> callback);
	HANDLE	Launch(std::function<void(void)> callback);
	void	Join();

	static void InitializeTLS();
	static void DestroyTLS();

	static void DoGlobalQueueWork();
	static void DistributeReservedJobs();

private:
	std::mutex					_lock;
	std::vector<std::thread>	_threads;
};

