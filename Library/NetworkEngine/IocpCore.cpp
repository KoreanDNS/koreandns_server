#include "pch.h"

#include "IocpCore.h"
#include "IocpEvent.h"

IocpCore	IocpCore::_SIocpCore;
JobExecutor	JobExecutor::_SJobExecutor;

/*--------------
	IocpCore
---------------*/

IocpCore::IocpCore()
{
	_iocpHandle = ::CreateIoCompletionPort(INVALID_HANDLE_VALUE, 0, 0, 0);
	ASSERT_CRASH(_iocpHandle != INVALID_HANDLE_VALUE);
}

IocpCore::~IocpCore()
{
	::CloseHandle(_iocpHandle);
}

bool IocpCore::Register(IocpObjectRef iocpObject)
{
	return ::CreateIoCompletionPort(iocpObject->GetHandle(), _iocpHandle, /*key*/0, 0);
}

int IocpCore::DoWork()
{
	while (true)
	{
		DWORD		numOfBytes	= 0;
		ULONG_PTR	key			= 0;
		IocpEvent*	iocpEvent	= nullptr;

		if (::GetQueuedCompletionStatus(_iocpHandle, OUT &numOfBytes, OUT &key, OUT reinterpret_cast<LPOVERLAPPED*>(&iocpEvent), INFINITE))
		{
			IocpObjectRef iocpObject = iocpEvent->_owner;
			iocpObject->Dispatch(iocpEvent, numOfBytes);
		}
		else
		{
			int32 errCode = ::WSAGetLastError();
			switch (errCode)
			{
			case WAIT_TIMEOUT:
				return false;
			default:
				// TODO : 로그 찍기
				IocpObjectRef iocpObject = iocpEvent->_owner;
				iocpObject->Dispatch(iocpEvent, numOfBytes);
				break;
			}
		}
	}

	return 0;
}

int IocpCore::EndWork()
{

	return 0;
}



/*--------------
	JobExecutor
---------------*/
JobExecutor::JobExecutor()
{
}

JobExecutor::~JobExecutor()
{
}

bool JobExecutor::Register(IocpObjectRef iocpObject)
{
	return true;
}

int JobExecutor::DoWork()
{
	while (true)
	{
		LEndTickCount = ::GetTickCount64() + WORKER_TICK;

		DistributeReservedJobs();
		DoGlobalQueueWork();

		std::this_thread::sleep_for(std::chrono::milliseconds(100));
	}

	return 0;
}

int JobExecutor::EndWork()
{
	return 0;
}

void JobExecutor::DistributeReservedJobs()
{
	const uint64 now = ::GetTickCount64();
	GJobTimer->Distribute(now);
}

void JobExecutor::DoGlobalQueueWork()
{
	while (true)
	{
		uint64 now = ::GetTickCount64();
		if (LEndTickCount < now)
			break;

		JobQueueRef jobQueue = GGlobalQueue->Pop();
		if (nullptr == jobQueue)
			break;

		jobQueue->Execute();
	}
}


/*--------------
	EndlessLoopChecker
---------------*/
EndlessLoopChecker EndlessLoopChecker::_SEndlessLoopChecker;

EndlessLoopChecker::EndlessLoopChecker()
{
}

EndlessLoopChecker::~EndlessLoopChecker()
{
}

bool EndlessLoopChecker::Register(IocpObjectRef iocpObject)
{
	return true;
}

int EndlessLoopChecker::DoWork()
{
	while (true)
	{
		std::this_thread::sleep_for(std::chrono::seconds(10));

		// 10초 마다 깨어나서 task의 스레드 얼마나 걸렸는지 확인을 해보자.
	}

	return 0;
}

int EndlessLoopChecker::EndWork()
{
	return 0;
}
