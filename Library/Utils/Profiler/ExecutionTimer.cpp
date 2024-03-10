#include "pch.h"
#ifdef ADD_EXECUTION_TIMER
#include "ExecutionTimer.h"

///////////////////////////////////////
// ExecutionTimer
void ExecutionTimer::Start()
{
	_start = std::chrono::high_resolution_clock::now();
}

int64 ExecutionTimer::Stop()
{
	duration executionTime = (std::chrono::high_resolution_clock::now() - _start);

	if (executionTime < _minDuration)
		_minDuration = executionTime;

	if (_maxDuration < executionTime)
		_maxDuration = executionTime;

	_accumulatedDuration += executionTime;
	++_accumulatedCount;

	return std::chrono::duration_cast<std::chrono::milliseconds>(executionTime).count();
}

void ExecutionTimer::Initialize()
{
	_accumulatedCount		= 0;
	_accumulatedDuration	= duration(0);
	_minDuration			= duration(0);
	_maxDuration			= duration(0);
}

ExecutionTimer GJobExecutionTimer;
#endif // ADD_EXECUTION_TIMER