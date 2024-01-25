#include "pch.h"
#include "SendBuffer.h"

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

void SendBufferChunk::Reset()
{
	_open		= false;
	_usedSize	= 0;
}

SendBufferRef SendBufferChunk::Open(uint32 allocSize)
{
	ASSERT_CRASH(allocSize <= SEND_BUFFER_CHUNK_SIZE);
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
		LSendBufferChunk->Reset();
	}

	ASSERT_CRASH(false == LSendBufferChunk->IsOpen());

	// 다 사용했으면 버리고 새거로 교체
	if (LSendBufferChunk->FreeSize() < size)
	{
		LSendBufferChunk = Pop();
		LSendBufferChunk->Reset();
	}

	std::cout << "Free : " << LSendBufferChunk->FreeSize() << std::endl;
	return LSendBufferChunk->Open(size);
}

SendBufferChunkRef SendBufferManager::Pop()
{
	std::cout << "Pop SendBufferChunk" << std::endl;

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
	std::cout << "PushGlobal SendBufferChunk" << std::endl;
	GSendBufferManager->Push(SendBufferChunkRef(buffer, PushGlobal));
}
