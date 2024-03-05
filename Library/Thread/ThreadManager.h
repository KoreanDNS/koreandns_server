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

#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	void	Launch(class Service* service, std::function<void(void)> callback);
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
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

