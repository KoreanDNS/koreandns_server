#include "stdafx.h"
#include "System.h"

#include "TCPSocket.h"
#include "TaskManager.h"
#include "ThreadManager.h"
#include "SessionManager.h"

System::System()
{
	task_manager_		= new TaskManager;
	thread_manager_		= new ThreadManager;
	session_manager_	= new SessionManager;
}

System::~System()
{
	delete task_manager_;
	delete thread_manager_;
	delete session_manager_;
}

TaskManager* System::GetTaskManager()
{
	return task_manager_;
}

ThreadManager* System::GetThreadManager()
{
	return thread_manager_;
}

SessionManager*	System::GetSessionManager()
{
	return session_manager_;
}