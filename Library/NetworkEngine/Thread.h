#pragma once

class ServiceObject;

class Thread
{
public:
	Thread(uint32 threadId);
	~Thread();

	bool	Create(BaseIocpService* iocpServiceObject, uint32 stackSize, int priority);

private:
	uint32	_threadId;
	HANDLE	_threadHandle;
};
