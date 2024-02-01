#pragma once

class ServiceObject;

enum TaskID : uint32
{
	NETWORK_IOCP_TASK,
	JOB_EXECUTOR_TASK,
};

class TaskManager
{
public:
	TaskManager()	= default;
	~TaskManager()	= default;

	bool				RegisterTask(uint32 taskId, BaseIocpService* iocpServiceObject);
	bool				StartIocpService(uint32 taskId, uint32 threadCount, uint32 stackSize, int priority);
	TaskRef				GetTask(uint32 taskId) const;
	BaseIocpService*	GetIocpService(uint32 taskId) const;

private:
	std::unordered_map<uint32, TaskRef> _tasks;
};