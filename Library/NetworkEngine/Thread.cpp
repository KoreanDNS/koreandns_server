#include "pch.h"
#include "Thread.h"
#include <process.h>

uint32 _stdcall DefaultThread(void* param)
{
	BaseIocpService* iocp_service_object = reinterpret_cast<BaseIocpService*>(param);
	iocp_service_object->DoWork();

	return 0;
}

Thread::Thread(uint32 thread_id)
{
	thread_id_		= thread_id;
	thread_handle_	= nullptr;
}

Thread::~Thread()
{
}


bool Thread::Create(BaseIocpService* iocp_service_object, uint32 stack_size, int priority)
{
	if (thread_handle_)
		return false;

	uint32 thread_id = 0;
	thread_handle_ = reinterpret_cast<HANDLE>(::_beginthreadex(nullptr, stack_size, &DefaultThread, iocp_service_object, 0, &thread_id));
	if (nullptr == thread_handle_)
		return false;

	SetThreadPriority(thread_handle_, priority);
	return true;
}