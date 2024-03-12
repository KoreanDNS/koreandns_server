#include "pch.h"
#include "SendBuffer.h"

/*----------------
	SendBuffer
-----------------*/
SendBuffer::SendBuffer(SendBufferChunkRef owner, BYTE* buffer, int32 allocSize)
	:	_owner(owner),
		_buffer(buffer),
		_allocSize(allocSize),
		_writeSize(0)
{
}

SendBuffer::~SendBuffer()
{
}

void SendBuffer::Close(uint32 writeSize)
{
	ASSERT_CRASH(writeSize <= _allocSize);
	_writeSize = writeSize;
	_owner->Close(writeSize);
}

/*--------------------
	SendBufferChunk
--------------------*/
SendBufferChunk::SendBufferChunk()
	:	_open(false),
		_usedSize(0)
{
}

SendBufferChunk::~SendBufferChunk()
{
}

#ifdef REFACTORING_SEND_BUFFER_CHUNK_V1
void SendBufferChunk::Reset(uint32 allocSize)
{
	_open		= false;
	_usedSize	= 0;

	if (allocSize < SEND_BUFFER_CHUNK_SIZE)
		allocSize = SEND_BUFFER_CHUNK_SIZE;

	_buffer.resize(allocSize);
}
#else // REFACTORING_SEND_BUFFER_CHUNK_V1
void SendBufferChunk::Reset()
{
	_open		= false;
	_usedSize	= 0;
}
#endif // REFACTORING_SEND_BUFFER_CHUNK_V1

SendBufferRef SendBufferChunk::Open(uint32 allocSize)
{
#ifdef REFACTORING_SEND_BUFFER_CHUNK_V1
#else // REFACTORING_SEND_BUFFER_CHUNK_V1
	ASSERT_CRASH(allocSize <= SEND_BUFFER_CHUNK_SIZE);
#endif // REFACTORING_SEND_BUFFER_CHUNK_V1
	ASSERT_CRASH(false == _open);

	if (FreeSize() < allocSize)
		return nullptr;

	_open = true;

	return MakeSharedFromObjectPool<SendBuffer>(shared_from_this(), Buffer(), allocSize);
}

void SendBufferChunk::Close(uint32 writeSize)
{
	ASSERT_CRASH(true == _open);
	_open		= false;
	_usedSize	+= writeSize;
}

/*---------------------
	SendBufferManager
----------------------*/

SendBufferRef SendBufferManager::Open(uint32 size)
{
	if (nullptr == LSendBufferChunk)
	{
		LSendBufferChunk = Pop();
#ifdef REFACTORING_SEND_BUFFER_CHUNK_V1
		LSendBufferChunk->Reset(size);
#else // REFACTORING_SEND_BUFFER_CHUNK_V1
		LSendBufferChunk->Reset();
#endif // REFACTORING_SEND_BUFFER_CHUNK_V1
	}

	ASSERT_CRASH(false == LSendBufferChunk->IsOpen());

	// 다 사용했으면 버리고 새거로 교체
	if (LSendBufferChunk->FreeSize() < size)
	{
		LSendBufferChunk = Pop();
#ifdef REFACTORING_SEND_BUFFER_CHUNK_V1
		LSendBufferChunk->Reset(size);
#else // REFACTORING_SEND_BUFFER_CHUNK_V1
		LSendBufferChunk->Reset();
#endif // REFACTORING_SEND_BUFFER_CHUNK_V1
	}

	return LSendBufferChunk->Open(size);
}

SendBufferChunkRef SendBufferManager::Pop()
{
	if (false == _sendBufferChunks.empty())
	{
		SendBufferChunkRef sendBufferChunk;
		if (_sendBufferChunks.try_pop(sendBufferChunk))
			return sendBufferChunk;
	}

	return SendBufferChunkRef(ObjectPool<SendBufferChunk>::Allocate(), PushGlobal);
}

void SendBufferManager::Push(SendBufferChunkRef buffer)
{
	_sendBufferChunks.push(buffer);
}

void SendBufferManager::PushGlobal(SendBufferChunk* buffer)
{
	CORE_GLOBAL.GetSendBufferManager().Push(SendBufferChunkRef(buffer, PushGlobal));
}
