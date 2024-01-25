#pragma once

class ServiceObject;

enum TaskID : uint32
{
	DEFAULT_TASK,
	NETWORK_IOCP_TASK,
};

class TaskManager
{
public:
	TaskManager()	= default;
	~TaskManager()	= default;

	bool				RegisterTask(uint32 task_id, BaseIocpService* iocp_service_object);
	bool				StartIocpService(uint32 task_id, uint32 thread_count, uint32 stack_size, int priority);
	TaskRef				GetTask(uint32 task_id) const;
	BaseIocpService*	GetIocpService(uint32 task_id) const;

private:
	std::unordered_map<uint32, TaskRef> tasks_;
};