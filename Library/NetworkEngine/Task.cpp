#include "pch.h"
#include "Task.h"

#include "../Common/System.h"
#include "ThreadManager.h"

Task::Task(uint32 task_id, BaseIocpService* iocp_service_object)
{
	task_id_				= task_id;
	iocp_service_	= iocp_service_object;
}

Task::~Task()
{
	task_id_ = 0;
}

bool Task::StartIocpService(uint32 thread_count, uint32 stack_size, int priority)
{
#pragma TODO("아직 여기 스레드 카운트 마무리가 안 되었네?")
	for (uint32 i = 0; i < thread_count; ++i)
		g_thread_manager_->CreateThread(iocp_service_, stack_size, priority);

	return true;
}

uint32 Task::GetID() const
{
	return task_id_;
}

BaseIocpService* Task::GetIocpService() const
{
	return iocp_service_;
}

bool Task::EnqueuePacket(Packet* packet)
{
	task_queue_.Enqueue(packet);
	return true;
}

bool Task::DequeuePacket(Packet*& out_packet, DWORD time_out)
{
	return task_queue_.Dequeue(&out_packet, time_out);
}