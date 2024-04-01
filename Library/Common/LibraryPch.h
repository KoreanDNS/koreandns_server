#pragma once

#define STRINGIZE_DETAIL(x) #x
#define STRINGIZE(x) STRINGIZE_DETAIL(x)
#define TODO_MSG "TODO: "
#define TODO_MESSAGE(msg) __FILE__ "(" STRINGIZE(__LINE__) "): " TODO_MSG msg "\n"
#define TODO(x) message(TODO_MESSAGE(x))

#define WIN32_LEAN_AND_MEAN // 거의 사용되지 않는 내용을 Windows 헤더에서 제외합니다.
#define _SILENCE_STDEXT_ARR_ITERS_DEPRECATION_WARNING

#include "../../Common/JobDefine/PRIVATE_JOB_DEF.h"

#include <windows.h>
#include <iostream>

#include <winsock2.h>
#include <mswsock.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

#include "Common/Types.h"
#include "Common/Macro.h"
#include "Common/CoreTLS.h"
#include "Common/CoreGlobal.h"

#include "Memory/ObjectPool.h"
#include "Memory/SendBuffer.h"

#include "Network/Service.h"
#include "Network/NetworkAddress.h"
#include "Network/Session.h"

#ifdef ADD_EXECUTION_TIMER
#include "Utils/Profiler/ExecutionTimer.h"
#endif // ADD_EXECUTION_TIMER
#include "Job/JobTimer.h"
#include "Job/JobQueue.h"
#include "Utils/Concurrent/LockQueue.h"
#include "Job/GlobalQueue.h"
#include "Utils/Math/MathUtils.h"
#ifdef ADD_LOGGING_SYSTEM_V1
#include "Utils/Output/ReportLog.h"

#include "spdlog/spdlog.h"
#include "spdlog/sinks/base_sink.h"
#include "spdlog/sinks/rotating_file_sink.h"
#include "spdlog/sinks/daily_file_sink.h"
#endif // ADD_LOGGING_SYSTEM_V1

#include "Thread/ThreadManager.h"

#include <concurrent_queue.h>
#include <concurrent_vector.h>