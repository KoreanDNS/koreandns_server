#include "pch.h"

#include "System.h"
#include "../NetworkEngine/TCPSocket.h"
#include "../NetworkEngine/TaskManager.h"
#include "../NetworkEngine/ThreadManager.h"
#include "../Memory/SendBuffer.h"

TaskManager*		GTaskManager		= nullptr;
ThreadManager*		GThreadManager		= nullptr;
SendBufferManager*	GSendBufferManager	= nullptr;

class System
{
public:
	System()
	{
		GTaskManager		= new TaskManager;
		GThreadManager		= new ThreadManager;
		GSendBufferManager	= new SendBufferManager;
		SocketUtils::Initialize();
	}

	~System()
	{
		delete GTaskManager;
		delete GThreadManager;
		delete GSendBufferManager;
		SocketUtils::Clear();
	}
} GSystem;
