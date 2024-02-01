#include "pch.h"

#include "System.h"
#include "../NetworkEngine/TaskManager.h"
#include "../NetworkEngine/ThreadManager.h"
#include "../Memory/SendBuffer.h"
#include "../Job/GlobalQueue.h"
#include "../Job/JobTimer.h"

TaskManager*		GTaskManager		= nullptr;
ThreadManager*		GThreadManager		= nullptr;
SendBufferManager*	GSendBufferManager	= nullptr;
GlobalQueue*		GGlobalQueue		= nullptr;
JobTimer*			GJobTimer			= nullptr;

class System
{
public:
	System()
	{
		GTaskManager		= new TaskManager;
		GThreadManager		= new ThreadManager;
		GSendBufferManager	= new SendBufferManager;
		GGlobalQueue		= new GlobalQueue;
		GJobTimer			= new JobTimer;
		SocketUtils::Initialize();
	}

	~System()
	{
		delete GTaskManager;
		delete GThreadManager;
		delete GSendBufferManager;
		delete GGlobalQueue;
		delete GJobTimer;
		SocketUtils::Clear();
	}
} GSystem;
