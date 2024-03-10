#include "pch.h"
#include "JobQueue.h"
#include "GlobalQueue.h"
/*--------------
	JobQueue
---------------*/

void JobQueue::Push(JobRef job)
{
#ifdef ADD_LOGGING_SYSTEM_V1
	// PacketHandler에 의해서 Execute 함수까지 호출이 되어버린다면
	// 시간 측정이 애매해져서 첫번째 Job을 넣은 쓰레드가 실행까지 담당을 하지 않기로 하였음.

	_jobCount.fetch_add(1);
	_jobs.Push(job); // WRITE_LOCK

	// 여유 있는 다른 쓰레드가 실행하도록 GlobalQueue에 넘긴다
	CORE_GLOBAL.GetGlobalQueue().Push(shared_from_this());
#else // ADD_LOGGING_SYSTEM_V1
	int32 prevCount = _jobCount.fetch_add(1);
	_jobs.Push(job); // WRITE_LOCK

	// 첫번째 Job을 넣은 쓰레드가 실행까지 담당
	if (prevCount == 0)
	{
		// 이미 실행중인 JobQueue가 없으면 실행
		if (nullptr == LCurrentJobQueue)
			Execute();
		else
			// 여유 있는 다른 쓰레드가 실행하도록 GlobalQueue에 넘긴다
			CORE_GLOBAL.GetGlobalQueue().Push(shared_from_this());
	}
#endif // ADD_LOGGING_SYSTEM_V1
}

// 1) 일감이 너~무 몰리면?
void JobQueue::Execute()
{
#ifdef ADD_LOGGING_SYSTEM_V1
#else // ADD_LOGGING_SYSTEM_V1
	LCurrentJobQueue = this;
#endif // ADD_LOGGING_SYSTEM_V1

	while (true)
	{
		std::vector<JobRef> jobs;
		_jobs.PopAll(OUT jobs);

		int32 jobCount = static_cast<int32>(jobs.size());
		for (int32 i = 0; i < jobCount; i++)
			jobs[i]->Execute();

		// 남은 일감이 0개라면 종료
		if (jobCount == _jobCount.fetch_sub(jobCount))
		{
#ifdef ADD_LOGGING_SYSTEM_V1
#else // ADD_LOGGING_SYSTEM_V1
			LCurrentJobQueue = nullptr;
#endif // ADD_LOGGING_SYSTEM_V1
			return;
		}

		uint64 now = ::GetTickCount64();
		if (LEndTickCount < now)
		{
#ifdef ADD_LOGGING_SYSTEM_V1
#else // ADD_LOGGING_SYSTEM_V1
			LCurrentJobQueue = nullptr;
#endif // ADD_LOGGING_SYSTEM_V1
			// 여유 있는 다른 쓰레드가 실행하도록 GlobalQueue에 넘긴다
			CORE_GLOBAL.GetGlobalQueue().Push(shared_from_this());
			break;
		}
	}
}
