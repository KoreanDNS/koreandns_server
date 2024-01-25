#pragma once

#include <windows.h>
#include "../Common/Types.h"

class ServiceObject;
class Packet;
class BaseIocpService;

template<typename T>
class TaskQueue
{
public:
	TaskQueue(DWORD max_thread = 4)
	{
		_iocpHandle = nullptr;
		_queueCount = 0;
		_iocpHandle = ::CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 1, max_thread);
	}

	~TaskQueue()
	{

	}

	bool Enqueue(T data)
	{
		if (::PostQueuedCompletionStatus (_iocpHandle, sizeof(data), 0, reinterpret_cast<LPOVERLAPPED>(data)))
		{
			return TRUE;
		}

		return true;
	}

	bool Dequeue(OUT T* outData, DWORD timeOut)
	{
		ULONG_PTR	completion_key = 0;
		DWORD		size = 0;

		if (::GetQueuedCompletionStatus (_iocpHandle, &size, &completion_key, reinterpret_cast<LPOVERLAPPED*>(outData), timeOut))
		{
			InterlockedDecrement(&_queueCount);
		}

		return true;
	}

private:
	HANDLE	_iocpHandle;
	LONG	_queueCount;
};

class Task
{
public:
	Task(uint32 taskId, BaseIocpService* iocpServiceObject);
	~Task();

	bool				StartIocpService(uint32 threadCount, uint32 stackSize, int priority);
	uint32				GetID() const;
	BaseIocpService*	GetIocpService() const;
	bool				EnqueuePacket(Packet* packet);
	bool				DequeuePacket(OUT Packet*& outPacket, DWORD timeOut);

private:
	uint32				_taskId;
	BaseIocpService*	_iocpService;
	TaskQueue<Packet*>	_taskQueue;
};