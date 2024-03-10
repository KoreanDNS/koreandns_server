#pragma once

#ifdef ADD_EXECUTION_TIMER
///////////////////////////////////////
// ExecutionTimer
class ExecutionTimer
{
	using time_point	= std::chrono::time_point<std::chrono::steady_clock>;
	using duration		= std::chrono::duration<double>;

public:
	ExecutionTimer() { Initialize(); }

	void	Start();
	int64	Stop();
	void	Initialize();

	double	GetMinDuration() { return _minDuration.count(); }
	double	GetMaxDuration() { return _maxDuration.count(); }
	double	GetAvgDuration() { return _accumulatedDuration.count() / _accumulatedCount; }

private:
	time_point	_start;
	uint64		_accumulatedCount;
	duration	_accumulatedDuration;

	duration	_minDuration;
	duration	_maxDuration;
};

extern ExecutionTimer GJobExecutionTimer;
#endif // ADD_EXECUTION_TIMER