#pragma once
#include "../Utils/Concurrent/LockQueue.h"

/*----------------
	GlobalQueue
-----------------*/
class GlobalQueue
{
public:
	GlobalQueue()	= default;
	~GlobalQueue()	= default;

#ifdef REFACTORING_GLOBAL_QUEUE_PUSH_FUNCTION
	void		Push(JobQueueRef&& jobQueue);
#else // REFACTORING_GLOBAL_QUEUE_PUSH_FUNCTION
	void		Push(JobQueueRef jobQueue);
#endif // REFACTORING_GLOBAL_QUEUE_PUSH_FUNCTION
	JobQueueRef	Pop();

private:
	LockQueue<JobQueueRef> _jobQueues;
};