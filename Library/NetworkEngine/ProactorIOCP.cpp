#include "pch.h"

#include "ProactorIOCP.h"
#include "TCPSocket.h"

ProactorIOCP ProactorIOCP::proactor_iocp_;

ProactorIOCP::ProactorIOCP()
{
	SYSTEM_INFO sysinfo;
	::GetSystemInfo(&sysinfo);

	current_thread_num_	= sysinfo.dwNumberOfProcessors * 2;
	iocp_handle_		= ::CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, current_thread_num_);
	if (nullptr == iocp_handle_)
		MessageBoxA(nullptr, "ProactorIOCP Handle Is Null", "ProactorIOCP Handle Is Null", MB_OK);
}

bool ProactorIOCP::RegisterHandle(HANDLE handle, ULONG_PTR completion_key)
{
	if (nullptr == ::CreateIoCompletionPort(handle, iocp_handle_, completion_key, current_thread_num_))
	{
		// log
		// dump
		return false;
	}

	return true;
}

int ProactorIOCP::DoWork()
{
	int result_code = 0;

	while (true)
	{
		DWORD		transferred		= 0;
		ULONG_PTR	completion_key	= 0;
		OVERLAPPED*	overlapped		= nullptr;

		::GetQueuedCompletionStatus(iocp_handle_, &transferred, &completion_key, &overlapped, INFINITE);

		if (0 == transferred && nullptr == overlapped)
		{
			//SYSTEM_LOG(SystemLog::kLogLevelFatal, "WorkerThread Error");
			break;
		}

		EventHandler* event_handler = reinterpret_cast<EventHandler*>(completion_key);
		event_handler->EventInvoke(overlapped, transferred);
	}

	return result_code;
}

int ProactorIOCP::EndWork()
{
	return 0;
}