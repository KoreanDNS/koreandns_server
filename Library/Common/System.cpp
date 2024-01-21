#include "pch.h"

#include "System.h"
#include "../NetworkEngine/TCPSocket.h"
#include "../NetworkEngine/TaskManager.h"
#include "../NetworkEngine/ThreadManager.h"
#include "../Memory/SendBuffer.h"

TaskManager*		g_task_manager_			= nullptr;
ThreadManager*		g_thread_manager_		= nullptr;
SendBufferManager*	g_send_buffer_manager_	= nullptr;

class System
{
public:
	System()
	{
		g_task_manager_			= new TaskManager;
		g_thread_manager_		= new ThreadManager;
		g_send_buffer_manager_	= new SendBufferManager;
		SocketUtils::Initialize();
	}

	~System()
	{
		delete g_task_manager_;
		delete g_thread_manager_;
		delete g_send_buffer_manager_;
		SocketUtils::Clear();
	}
} g_system;
