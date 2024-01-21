#include "pch.h"

#include "TaskManager.h"

bool TaskManager::RegisterTask(uint32 task_id, BaseIocpService* iocp_service_object)
{
	if (tasks_.count(task_id))
		return false;

	TaskRef task = MakeSharedFromObjectPool<Task>(task_id, iocp_service_object);
#pragma TODO("임시로.. 여기다가 하;;")
	iocp_service_object->owner_task_ = task;

	tasks_[task_id] = task;
	return true;
}

bool TaskManager::StartIocpService(uint32 task_id, uint32 thread_count, uint32 stack_size, int priority)
{
	auto task_iterator = tasks_.find(task_id);
	if (task_iterator == tasks_.end())
		return false;

	task_iterator->second->StartIocpService(thread_count, stack_size, priority);

	return true;
}

TaskRef TaskManager::GetTask(uint32 task_id) const
{
#pragma TODO("너무 반복적으로 많이 task를 찾는 곳이 있다. 나중에 함수로 빼버리자")
	auto task_iterator = tasks_.find(task_id);
	if (task_iterator == tasks_.end())
		return nullptr;

	return task_iterator->second;
}

BaseIocpService* TaskManager::GetIocpService(uint32 task_id) const
{
	auto task_iterator = tasks_.find(task_id);
	if (task_iterator == tasks_.end())
		return nullptr;

	return task_iterator->second->GetIocpService();
}