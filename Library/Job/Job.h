#pragma once
#include <functional>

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
	Job(std::shared_ptr<T>& owner, Ret(T::* memFunc)(Args...), Args&&... args)
#else // REFACTORING_JOB_V1
	Job(std::shared_ptr<T> owner, Ret(T::* memFunc)(Args...), Args&&... args)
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
		_callback();
	}

private:
	CallbackType _callback;
};

