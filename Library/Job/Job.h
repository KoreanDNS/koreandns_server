#pragma once
#include <functional>
#include "Utils/Output/ReportLog.h"

/*---------
	Job
----------*/

using CallbackType = std::function<void()>;

class Job
{
#ifdef REFACTORING_JOB_V1
	friend ObjectPool<Job>; // 메모리풀을 통해서만 Job을 사용
#endif // REFACTORING_JOB_V1

#ifdef REFACTORING_JOB_V1
private:
#else // REFACTORING_JOB_V1
public:
#endif // REFACTORING_JOB_V1
	Job(CallbackType&& callback)
		: _callback(std::move(callback))
	{
	}

	template<typename T, typename Ret, typename... Args>
#ifdef REFACTORING_JOB_V1
#ifdef ADD_EXECUTION_TIMER
	Job(const char* callbackFunctionName, std::shared_ptr<T>& owner, Ret(T::* memFunc)(Args...), Args&&... args)
		: _callbackFunctionName(callbackFunctionName)
#else // ADD_EXECUTION_TIMER
	Job(std::shared_ptr<T>& owner, Ret(T::* memFunc)(Args...), Args&&... args)
#endif // ADD_EXECUTION_TIMER
#else // REFACTORING_JOB_V1
#ifdef ADD_EXECUTION_TIMER
	Job(const char* callbackFunctionName, std::shared_ptr<T> owner, Ret(T::* memFunc)(Args...), Args&&... args)
		: _callbackFunctionName(callbackFunctionName)
#else // ADD_EXECUTION_TIMER
	Job(std::shared_ptr<T> owner, Ret(T::* memFunc)(Args...), Args&&... args)
#endif // ADD_EXECUTION_TIMER
#endif // REFACTORING_JOB_V1
	{
		_callback = [owner, memFunc, args...]()
		{
			std::invoke(memFunc, owner, args...);
		};
	}

public:
	void Execute()
	{
#ifdef ADD_EXECUTION_TIMER
		GJobExecutionTimer.Start();
#endif // ADD_EXECUTION_TIMER
		_callback();
#ifdef ADD_EXECUTION_TIMER
		int64 durationMillisecond = GJobExecutionTimer.Stop();
		if (100 < durationMillisecond)
#ifdef ADD_LOGGING_SYSTEM_V1
			ReportLog::Register(ReportLogType::CONSOLE_CRITICAL, "Job [{}], {}ms", _callbackFunctionName, durationMillisecond);
#endif // ADD_LOGGING_SYSTEM_V1
#endif // ADD_EXECUTION_TIMER
	}

private:
	CallbackType	_callback;
#ifdef ADD_EXECUTION_TIMER
	const char*		_callbackFunctionName;
#endif // ADD_EXECUTION_TIMER
};

