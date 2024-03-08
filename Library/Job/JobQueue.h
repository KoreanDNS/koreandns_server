#pragma once
#include "Job.h"
#include "../Utils/Concurrent/LockQueue.h"
#include "JobTimer.h"

/*--------------
	JobQueue
---------------*/

class JobQueue : public std::enable_shared_from_this<JobQueue>
{
public:
	void DoAsync(CallbackType&& callback)
	{
		Push(MakeSharedFromObjectPool<Job>(std::move(callback)));
	}

	template<typename T, typename Ret, typename... Args>
	void DoAsync(Ret(T::*memFunc)(Args...), Args... args)
	{
		std::shared_ptr<T> owner = static_pointer_cast<T>(shared_from_this());
		Push(MakeSharedFromObjectPool<Job>(owner, memFunc, std::forward<Args>(args)...));
	}

	void DoTimer(uint64 tickAfter, CallbackType&& callback)
	{
		JobRef job = MakeSharedFromObjectPool<Job>(std::move(callback));
		CORE_GLOBAL.GetJobTimer().Reserve(tickAfter, shared_from_this(), job);
	}

	template<typename T, typename Ret, typename... Args>
	void DoTimer(uint64 tickAfter, Ret(T::* memFunc)(Args...), Args... args)
	{
		std::shared_ptr<T> owner = static_pointer_cast<T>(shared_from_this());
		JobRef job = MakeSharedFromObjectPool<Job>(owner, memFunc, std::forward<Args>(args)...);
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

