#pragma once

#define WIN32_LEAN_AND_MEAN // 거의 사용되지 않는 내용을 Windows 헤더에서 제외합니다.

#pragma comment(lib, "Library.lib")
#pragma comment(lib, "libprotobuf.lib")

#include "Common/LibraryPch.h"
#include "../Protocol/Enum.pb.h"
#include "../Protocol/Protocol.pb.h"
#include "../Protocol/Struct.pb.h"