#include "pch.h"

#include "TaskManager.h"

bool TaskManager::RegisterTask(uint32 taskId, BaseIocpService* iocpServiceObject)
{
	if (_tasks.count(taskId))
		return false;

	TaskRef task = MakeSharedFromObjectPool<Task>(taskId, iocpServiceObject);
#pragma TODO("임시로.. 여기다가 하;;")
	iocpServiceObject->_ownerTask = task;

	_tasks[taskId] = task;
	return true;
}

bool TaskManager::StartIocpService(uint32 taskId, uint32 threadCount, uint32 stackSize, int priority)
{
	auto taskIterator = _tasks.find(taskId);
	if (taskIterator == _tasks.end())
		return false;

	taskIterator->second->StartIocpService(threadCount, stackSize, priority);

	return true;
}

TaskRef TaskManager::GetTask(uint32 taskId) const
{
#pragma TODO("너무 반복적으로 많이 task를 찾는 곳이 있다. 나중에 함수로 빼버리자")
	auto taskIterator = _tasks.find(taskId);
	if (taskIterator == _tasks.end())
		return nullptr;

	return taskIterator->second;
}

BaseIocpService* TaskManager::GetIocpService(uint32 taskId) const
{
	auto taskIterator = _tasks.find(taskId);
	if (taskIterator == _tasks.end())
		return nullptr;

	return taskIterator->second->GetIocpService();
}