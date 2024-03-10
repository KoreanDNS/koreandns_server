#pragma once
#include "Job.h"
#include "../Utils/Concurrent/LockQueue.h"
#include "JobTimer.h"

/*--------------
	JobQueue
---------------*/
#ifdef ADD_EXECUTION_TIMER
#define DOASYNC(function, ...)				DoAsync(#function, &function, __VA_ARGS__)
#define DOTIMER(tickAfter, function, ...)	DoTimer(tickAfter, #function, &function, __VA_ARGS__)
#endif // ADD_EXECUTION_TIMER

class JobQueue : public std::enable_shared_from_this<JobQueue>
{
public:
	void DoAsync(CallbackType&& callback)
	{
		Push(MakeSharedFromObjectPool<Job>(std::move(callback)));
	}

	template<typename T, typename Ret, typename... Args>
#ifdef ADD_EXECUTION_TIMER
	void DoAsync(const char* callbackFunctionName, Ret(T::*memFunc)(Args...), Args... args)
#else // ADD_EXECUTION_TIMER
	void DoAsync(Ret(T::*memFunc)(Args...), Args... args)
#endif // ADD_EXECUTION_TIMER
	{
		std::shared_ptr<T> owner = static_pointer_cast<T>(shared_from_this());
#ifdef ADD_EXECUTION_TIMER
		Push(MakeSharedFromObjectPool<Job>(callbackFunctionName, owner, memFunc, std::forward<Args>(args)...));
#else // ADD_EXECUTION_TIMER
		Push(MakeSharedFromObjectPool<Job>(owner, memFunc, std::forward<Args>(args)...));
#endif // ADD_EXECUTION_TIMER
	}

	void DoTimer(uint64 tickAfter, CallbackType&& callback)
	{
		JobRef job = MakeSharedFromObjectPool<Job>(std::move(callback));
		CORE_GLOBAL.GetJobTimer().Reserve(tickAfter, shared_from_this(), job);
	}

	template<typename T, typename Ret, typename... Args>
#ifdef ADD_EXECUTION_TIMER
	void DoTimer(uint64 tickAfter, const char* callbackFunctionName, Ret(T::* memFunc)(Args...), Args... args)
#else // ADD_EXECUTION_TIMER
	void DoTimer(uint64 tickAfter, Ret(T::* memFunc)(Args...), Args... args)
#endif // ADD_EXECUTION_TIMER
	{
		std::shared_ptr<T> owner = static_pointer_cast<T>(shared_from_this());
#ifdef ADD_EXECUTION_TIMER
		JobRef job = MakeSharedFromObjectPool<Job>(callbackFunctionName, owner, memFunc, std::forward<Args>(args)...);
#else // ADD_EXECUTION_TIMER
		JobRef job = MakeSharedFromObjectPool<Job>(owner, memFunc, std::forward<Args>(args)...);
#endif // ADD_EXECUTION_TIMER
		CORE_GLOBAL.GetJobTimer().Reserve(tickAfter, shared_from_this(), job);
	}

	void					ClearJobs() { _jobs.Clear(); }

public:
	void					Push(JobRef job);
	void					Execute();

protected:
	LockQueue<JobRef>		_jobs;
	std::atomic<int32>		_jobCount = 0;
};

