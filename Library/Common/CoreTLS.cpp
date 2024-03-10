#include "pch.h"
#include "CoreTLS.h"

thread_local uint32				LThreadId			= 0;
thread_local uint64				LEndTickCount		= 0;
#ifdef ADD_LOGGING_SYSTEM_V1
#else // ADD_LOGGING_SYSTEM_V1
thread_local JobQueue*			LCurrentJobQueue	= nullptr;
#endif // ADD_LOGGING_SYSTEM_V1
thread_local SendBufferChunkRef LSendBufferChunk;
