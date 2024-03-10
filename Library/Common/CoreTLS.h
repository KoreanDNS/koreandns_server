#pragma once

extern thread_local uint32				LThreadId;
extern thread_local uint64				LEndTickCount;
#ifdef ADD_LOGGING_SYSTEM_V1
#else // ADD_LOGGING_SYSTEM_V1
extern thread_local JobQueue*			LCurrentJobQueue;
#endif // ADD_LOGGING_SYSTEM_V1
extern thread_local SendBufferChunkRef	LSendBufferChunk;