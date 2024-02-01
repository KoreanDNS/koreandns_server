#pragma once

extern thread_local uint64				LEndTickCount;
extern thread_local SendBufferChunkRef	LSendBufferChunk;
extern thread_local JobQueue*			LCurrentJobQueue;