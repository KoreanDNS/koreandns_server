#pragma once

class ServiceObject;

class Thread
{
public:
	Thread(uint32 thread_id);
	~Thread();

	bool	Create(BaseIocpService* iocp_service_object, uint32 stack_size, int priority);

private:
	uint32	thread_id_;
	HANDLE	thread_handle_;
};
