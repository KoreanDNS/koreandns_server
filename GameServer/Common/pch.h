#pragma once

#define WIN32_LEAN_AND_MEAN // 거의 사용되지 않는 내용을 Windows 헤더에서 제외합니다.

#pragma comment(lib, "Library.lib")
#ifdef _DEBUG
#pragma comment(lib, "libprotobufd.lib")
#else // _DEBUG
#pragma comment(lib, "libprotobuf.lib")
#endif // _DEBUG

#include "Common/LibraryPch.h"
#include "../Protocol/Enum.pb.h"
#include "../Protocol/Protocol.pb.h"
#include "../Protocol/Struct.pb.h"

USING_SHARED_PTR(GameSession);
USING_SHARED_PTR(Player);
USING_SHARED_PTR(Monster);
USING_SHARED_PTR(Creature);
USING_SHARED_PTR(Object);
USING_SHARED_PTR(Room);

#define SEND_PACKET(packet)													\
	SendBufferRef sendBuffer = ServerPacketHandler::MakeSendBuffer(packet);	\
	session->Send(sendBuffer);