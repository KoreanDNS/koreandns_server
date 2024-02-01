#pragma once

#define WIN32_LEAN_AND_MEAN // 거의 사용되지 않는 내용을 Windows 헤더에서 제외합니다.

#pragma comment(lib, "Library.lib")
#pragma comment(lib, "libprotobuf.lib")

#include "Common/LibraryPch.h"
#include "../Protocol/Enum.pb.h"

// shared_ptr
#define USING_SHARED_PTR(name) using name##Ref = std::shared_ptr<class name>

USING_SHARED_PTR(Room);
USING_SHARED_PTR(GameSession);
USING_SHARED_PTR(Player);

#define SEND_PACKET(packet)													\
	SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(packet);	\
	session->Send(sendBuffer);