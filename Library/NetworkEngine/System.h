#pragma once

#include "Singleton.h"

class TaskManager;
class ThreadManager;
class SessionManager;

class System : public Singleton<System>
{
public:
	System();
	~System();

	TaskManager*	GetTaskManager();
	ThreadManager*	GetThreadManager();
	SessionManager*	GetSessionManager();

private:
	TaskManager*					task_manager_;
	ThreadManager*					thread_manager_;
	SessionManager*					session_manager_;
};

#define SYSTEM System::GetSingleton()