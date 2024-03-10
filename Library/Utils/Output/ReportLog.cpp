#include "pch.h"
#ifdef ADD_LOGGING_SYSTEM_V1
#include "ReportLog.h"
#include <spdlog/spdlog.h>

///////////////////////////////////////
// ReportLog
void ReportLog::Create(ReportLogType type, std::string&& message)
{
	_type				= type;
	_message			= std::move(message);
	_iocpEvent._owner	= shared_from_this();

	PostQueuedCompletionStatus(MainThreadLoopIocpCore::GetSingleton().GetHandle(), 1, 1, &_iocpEvent);
}

void ReportLog::Dispatch(IocpEvent* iocpEvent, int32 numOfBytes)
{
	UNREFERENCED_PARAMETER(iocpEvent);
	UNREFERENCED_PARAMETER(numOfBytes);

	_iocpEvent._owner = nullptr;

#pragma TODO("뭔가 길어지네? 함수 포인터.. 고려해봐야되나?")
	switch (_type)
	{
	case ReportLogType::CONSOLE_INFO:
		spdlog::info(_message);
		break;
	case ReportLogType::CONSOLE_WARNING:
		spdlog::warn(_message);
		break;
	case ReportLogType::CONSOLE_CRITICAL:
		spdlog::critical(_message);
		break;
	case ReportLogType::CONSOLE_DEBUG:
		spdlog::debug(_message);
		break;
	case ReportLogType::FILE_INFO:
		spdlog::info(_message);
		break;
	case ReportLogType::FILE_WARNING:
		spdlog::warn(_message);
		break;
	case ReportLogType::FILE_CRITICAL:
		spdlog::critical(_message);
		break;
	case ReportLogType::FILE_DEBUG:
		spdlog::debug(_message);
		break;
	default:
		ASSERT_CRASH(0);
		break;
	}
}
#endif // ADD_LOGGING_SYSTEM_V1