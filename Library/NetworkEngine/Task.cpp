#include "pch.h"
#include "Task.h"

#include "../Common/System.h"
#include "ThreadManager.h"

Task::Task(uint32 taskId, BaseIocpService* iocpServiceObject)
{
	_taskId			= taskId;
	_iocpService	= iocpServiceObject;
}

Task::~Task()
{
	_taskId = 0;
}

bool Task::StartIocpService(uint32 threadCount, uint32 stackSize, int priority)
{
#pragma TODO("아직 여기 스레드 카운트 마무리가 안 되었네?")
	for (uint32 i = 0; i < threadCount; ++i)
		GThreadManager->CreateThread(_iocpService, stackSize, priority);

	return true;
}

uint32 Task::GetID() const
{
	return _taskId;
}

BaseIocpService* Task::GetIocpService() const
{
	return _iocpService;
}

bool Task::EnqueuePacket(Packet* packet)
{
	_taskQueue.Enqueue(packet);
	return true;
}

bool Task::DequeuePacket(OUT Packet*& outPacket, DWORD timeOut)
{
	return _taskQueue.Dequeue(&outPacket, timeOut);
}