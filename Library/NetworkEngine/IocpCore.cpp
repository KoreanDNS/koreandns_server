#include "pch.h"

#include "IocpCore.h"
#include "IocpEvent.h"

IocpCore IocpCore::s_iocp_core_;

/*--------------
	IocpCore
---------------*/

IocpCore::IocpCore()
{
	iocp_handle_ = ::CreateIoCompletionPort(INVALID_HANDLE_VALUE, 0, 0, 0);
	ASSERT_CRASH(iocp_handle_ != INVALID_HANDLE_VALUE);
}

IocpCore::~IocpCore()
{
	::CloseHandle(iocp_handle_);
}

bool IocpCore::Register(IocpObjectRef iocp_object)
{
	return ::CreateIoCompletionPort(iocp_object->GetHandle(), iocp_handle_, /*key*/0, 0);
}

int IocpCore::DoWork()
{
	while (true)
	{
		DWORD		num_of_bytes	= 0;
		ULONG_PTR	key				= 0;
		IocpEvent*	iocp_event		= nullptr;

		if (::GetQueuedCompletionStatus(iocp_handle_, OUT &num_of_bytes, OUT &key, OUT reinterpret_cast<LPOVERLAPPED*>(&iocp_event), INFINITE))
		{
			IocpObjectRef iocp_object = iocp_event->owner_;
			iocp_object->Dispatch(iocp_event, num_of_bytes);
		}
		else
		{
			int32 err_code = ::WSAGetLastError();
			switch (err_code)
			{
			case WAIT_TIMEOUT:
				return false;
			default:
				// TODO : 로그 찍기
				IocpObjectRef iocp_object = iocp_event->owner_;
				iocp_object->Dispatch(iocp_event, num_of_bytes);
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
	EndlessLoopChecker
---------------*/
EndlessLoopChecker EndlessLoopChecker::s_endless_loop_checker_;

EndlessLoopChecker::EndlessLoopChecker()
{
}

EndlessLoopChecker::~EndlessLoopChecker()
{
}

bool EndlessLoopChecker::Register(IocpObjectRef iocp_object)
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
