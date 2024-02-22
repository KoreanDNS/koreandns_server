#pragma once
#include "Singleton.h"

class CoreGlobal : public Singleton<CoreGlobal>
{
public:
	CoreGlobal();
	virtual ~CoreGlobal();

protected:
	class ThreadManager*		_threadManager		= nullptr;
	class SendBufferManager*	_sendBufferManager	= nullptr;
	class GlobalQueue*			_globalQueue		= nullptr;
	class JobTimer*				_jobTimer			= nullptr;

public:
	ThreadManager*		GetThreadManager()		const { return _threadManager; }
	SendBufferManager*	GetSendBufferManager()	const { return _sendBufferManager; }
	GlobalQueue*		GetGlobalQueue()		const { return _globalQueue; }
	JobTimer*			GetJobTimer()			const { return _jobTimer; }
};

#define CORE_GLOBAL CoreGlobal::GetSingleton()