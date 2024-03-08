#include "pch.h"
#include "Report.h"

#include <spdlog/spdlog.h>

void Report::Dispatch(IocpEvent* iocpEvent, int32 numOfBytes)
{
	UNREFERENCED_PARAMETER(iocpEvent);
	UNREFERENCED_PARAMETER(numOfBytes);

	_iocpObject = nullptr;

	switch (_type)
	{
	case ReportType::INFO:
		spdlog::info(_message);
		break;
	case ReportType::WARNING:
		spdlog::warn(_message);
		break;
	case ReportType::CRITICAL:
		spdlog::critical(_message);
		break;
	case ReportType::DEBUG:
		spdlog::debug(_message);
		break;
	default:
		ASSERT_CRASH(0);
		break;
	}
}
