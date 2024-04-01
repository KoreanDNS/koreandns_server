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
	ThreadManager()		{ InitializeTLS(); }
	~ThreadManager()	{ Join(); }

#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	HANDLE	Launch(std::function<void(void)> callback);
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
	void	Launch(std::function<void(void)> callback);
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
	void	Join();

	static void InitializeTLS();
	static void DestroyTLS();

	static void DoGlobalQueueWork();
	static void DistributeReservedJobs();

private:
	std::mutex					_lock;
	std::vector<std::thread>	_threads;
};

