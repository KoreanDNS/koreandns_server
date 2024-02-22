#include "pch.h"
#include "JobQueue.h"
#include "GlobalQueue.h"

/*--------------
	JobQueue
---------------*/

void JobQueue::Push(JobRef job)
{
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
			CORE_GLOBAL.GetGlobalQueue()->Push(shared_from_this());
	}
}

// 1) 일감이 너~무 몰리면?
void JobQueue::Execute()
{
	LCurrentJobQueue = this;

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
			LCurrentJobQueue = nullptr;
			return;
		}

		uint64 now = ::GetTickCount64();
		if (LEndTickCount <= now)
		{
			LCurrentJobQueue = nullptr;
			// 여유 있는 다른 쓰레드가 실행하도록 GlobalQueue에 넘긴다
			CORE_GLOBAL.GetGlobalQueue()->Push(shared_from_this());
			break;
		}
	}
}
