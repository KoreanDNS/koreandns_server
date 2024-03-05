#pragma once
#include "Singleton.h"
#include "../Thread/ThreadManager.h"
#include "../Memory/SendBuffer.h"
#include "../Job/GlobalQueue.h"
#include "../Job/JobTimer.h"
#include "../Network/SocketUtils.h"

class CoreGlobal
{
	MAKE_SINGLETON(CoreGlobal)

public:
	ThreadManager&		GetThreadManager()		{ return _threadManager; }
	SendBufferManager&	GetSendBufferManager()	{ return _sendBufferManager; }
	GlobalQueue&		GetGlobalQueue()		{ return _globalQueue; }
	JobTimer&			GetJobTimer()			{ return _jobTimer; }

private:
	void				Constructor()			{ SocketUtils::Initialize(); }
	void				Destructor()			{ SocketUtils::Clear();	}

private:
	ThreadManager		_threadManager;
	SendBufferManager	_sendBufferManager;
	GlobalQueue			_globalQueue;
	JobTimer			_jobTimer;
};

#define CORE_GLOBAL CoreGlobal::GetSingleton()