#include "pch.h"
#include "Tls.h"

thread_local uint64				LEndTickCount;
thread_local SendBufferChunkRef LSendBufferChunk;
thread_local JobQueue*			LCurrentJobQueue = nullptr;
