#include "pch.h"
#include "Thread.h"
#include <process.h>

uint32 _stdcall DefaultThread(void* param)
{
	BaseIocpService* iocpServiceObject = reinterpret_cast<BaseIocpService*>(param);
	iocpServiceObject->DoWork();

	return 0;
}

Thread::Thread(uint32 threadId)
{
	_threadId		= threadId;
	_threadHandle	= nullptr;
}

Thread::~Thread()
{
}


bool Thread::Create(BaseIocpService* iocpServiceObject, uint32 stackSize, int priority)
{
	if (_threadHandle)
		return false;

	uint32 threadId = 0;
	_threadHandle = reinterpret_cast<HANDLE>(::_beginthreadex(nullptr, stackSize, &DefaultThread, iocpServiceObject, 0, &threadId));
	if (nullptr == _threadHandle)
		return false;

	SetThreadPriority(_threadHandle, priority);
	return true;
}