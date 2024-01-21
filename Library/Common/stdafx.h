#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#define STRINGIZE_DETAIL(x) #x
#define STRINGIZE(x) STRINGIZE_DETAIL(x)
#define TODO_MSG "TODO: "
#define TODO_MESSAGE(msg) __FILE__ "(" STRINGIZE(__LINE__) "): " TODO_MSG msg "\n"
#define TODO(x) message(TODO_MESSAGE(x))

#define WIN32_LEAN_AND_MEAN // 거의 사용되지 않는 내용을 Windows 헤더에서 제외합니다.

#include "Types.h"
#include "Macro.h"
#include "../Memory/Container.h"

#include <windows.h>
#include <iostream>
using namespace std;

#include <winsock2.h>
#include <mswsock.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32.lib")

#include "../Memory/ObjectPool.h"
#include "../Common/Types.h"
#include "../Common/Macro.h"
#include "../Memory/Memory.h"
//#include "private.h"


#include "../NetworkEngine/Service.h"
#include "../Memory/Memory.h"
#include "../NetworkEngine/NetworkAddress.h"
#include "../NetworkEngine/Session.h"