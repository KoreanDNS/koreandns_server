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
		iocp_handle_ = nullptr;
		queue_count_ = 0;
		iocp_handle_ = ::CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 1, max_thread);
	}

	~TaskQueue()
	{

	}

	bool Enqueue(T data)
	{
		if (::PostQueuedCompletionStatus (iocp_handle_, sizeof(data), 0, reinterpret_cast<LPOVERLAPPED>(data)))
		{
			return TRUE;
		}

		return true;
	}

	bool Dequeue(T* out_data, DWORD time_out)
	{
		ULONG_PTR	completion_key = 0;
		DWORD		size = 0;

		if (::GetQueuedCompletionStatus (iocp_handle_, &size, &completion_key, reinterpret_cast<LPOVERLAPPED*>(out_data), time_out))
		{
			InterlockedDecrement(&queue_count_);
		}

		return true;
	}

private:
	HANDLE	iocp_handle_;
	LONG	queue_count_;
};

class Task
{
public:
	Task(uint32 task_id, BaseIocpService* iocp_service_object);
	~Task();

	bool				StartIocpService(uint32 thread_count, uint32 stack_size, int priority);
	uint32				GetID() const;
	BaseIocpService*	GetIocpService() const;
	bool				EnqueuePacket(Packet* packet);
	bool				DequeuePacket(Packet*& out_packet, DWORD time_out);

private:
	uint32				task_id_;
	BaseIocpService*	iocp_service_;
	TaskQueue<Packet*>	task_queue_;
};