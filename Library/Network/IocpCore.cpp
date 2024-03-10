#include "pch.h"
#include "IocpCore.h"
#include "IocpEvent.h"

/*--------------
	IocpCore
---------------*/
IocpCore::IocpCore()
{
	_iocpHandle = ::CreateIoCompletionPort(INVALID_HANDLE_VALUE, nullptr, 0, 0);
	ASSERT_CRASH(INVALID_HANDLE_VALUE != _iocpHandle);
}

IocpCore::~IocpCore()
{
	::CloseHandle(_iocpHandle);
}

bool IocpCore::Register(IocpObjectRef iocpObject)
{
	return ::CreateIoCompletionPort(iocpObject->GetHandle(), _iocpHandle, /*key*/0, 0);
}

bool IocpCore::Dispatch(uint32 timeoutMilliseconds)
{
	DWORD		numOfBytes	= 0;
	ULONG_PTR	key			= 0;
	IocpEvent*	iocpEvent	= nullptr;

	if (FALSE == ::GetQueuedCompletionStatus(_iocpHandle, OUT &numOfBytes, OUT &key, OUT reinterpret_cast<LPOVERLAPPED*>(&iocpEvent), timeoutMilliseconds))
	{
		int32 errorCode = ::WSAGetLastError();
		if (errorCode == WAIT_TIMEOUT)
			return true;

		if (nullptr == iocpEvent && 0 == numOfBytes && 0 == key)
		{
#ifdef ADD_LOGGING_SYSTEM_V1
			ReportLog::Register(ReportLogType::CONSOLE_CRITICAL, "nullptr == iocpEvent && 0 == numOfBytes && 0 == key / errorCode[{}]", errorCode);
#endif // ADD_LOGGING_SYSTEM_V1
			return false;
		}
	}

	IocpObjectRef iocpObject = iocpEvent->_owner;
	iocpObject->Dispatch(iocpEvent, numOfBytes);

	return true;
}