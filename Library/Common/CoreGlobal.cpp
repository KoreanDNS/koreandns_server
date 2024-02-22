#include "pch.h"
#include "CoreGlobal.h"

#include "../Thread/ThreadManager.h"
#include "../Memory/SendBuffer.h"
#include "../Job/GlobalQueue.h"
#include "../Job/JobTimer.h"

CoreGlobal::CoreGlobal()
{
	_threadManager		= new ThreadManager();
	_sendBufferManager	= new SendBufferManager();
	_globalQueue		= new GlobalQueue();
	_jobTimer			= new JobTimer();
	SocketUtils::Initialize();
}

CoreGlobal::~CoreGlobal()
{
	delete _threadManager;
	delete _sendBufferManager;
	delete _globalQueue;
	delete _jobTimer;
	SocketUtils::Clear();
}