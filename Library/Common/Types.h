#pragma once
#include <cstdint>
#include <memory>

using uint8					= uint8_t;
using uint16				= uint16_t;
using uint32				= uint32_t;
using uint64				= uint64_t;

using int8					= int8_t;
using int16					= int16_t;
using int32					= int32_t;
using int64					= int64_t;

// shared_ptr
#define USING_SHARED_PTR(name) using name##Ref = std::shared_ptr<class name>

USING_SHARED_PTR(IocpCore);
USING_SHARED_PTR(IocpObject);
USING_SHARED_PTR(Session);
USING_SHARED_PTR(Accepter);
USING_SHARED_PTR(ServerService);
USING_SHARED_PTR(ClientService);
USING_SHARED_PTR(SendBuffer);
USING_SHARED_PTR(SendBufferChunk);
USING_SHARED_PTR(PacketSession);
USING_SHARED_PTR(Task);
USING_SHARED_PTR(Thread);
USING_SHARED_PTR(JobQueue);
USING_SHARED_PTR(Job);