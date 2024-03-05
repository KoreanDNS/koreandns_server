#include "pch.h"
#include "GlobalQueue.h"

/*----------------
	GlobalQueue
-----------------*/
#ifdef REFACTORING_GLOBAL_QUEUE_PUSH_FUNCTION
void GlobalQueue::Push(JobQueueRef&& jobQueue)
#else // REFACTORING_GLOBAL_QUEUE_PUSH_FUNCTION
void GlobalQueue::Push(JobQueueRef jobQueue)
#endif // REFACTORING_GLOBAL_QUEUE_PUSH_FUNCTION
{
	_jobQueues.Push(jobQueue);
}

JobQueueRef GlobalQueue::Pop()
{
	return _jobQueues.Pop();
}
