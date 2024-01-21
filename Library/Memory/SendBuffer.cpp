#include "pch.h"
#include "SendBuffer.h"

SendBuffer::SendBuffer(SendBufferChunkRef owner, BYTE* buffer, int32 alloc_size)
	:	owner_(owner),
		buffer_(buffer),
		alloc_size_(alloc_size),
		write_size_(0)
{
}

SendBuffer::~SendBuffer()
{
}

void SendBuffer::Close(uint32 write_size)
{
	ASSERT_CRASH(write_size <= alloc_size_);
	write_size_ = write_size;
	owner_->Close(write_size);
}

/*--------------------
	SendBufferChunk
--------------------*/

SendBufferChunk::SendBufferChunk()
	:	open_(false),
		used_size_(0)
{
}

SendBufferChunk::~SendBufferChunk()
{
}

void SendBufferChunk::Reset()
{
	open_		= false;
	used_size_	= 0;
}

SendBufferRef SendBufferChunk::Open(uint32 alloc_size)
{
	ASSERT_CRASH(alloc_size <= kSendBufferChunkSize);
	ASSERT_CRASH(false == open_);

	if (FreeSize() < alloc_size)
		return nullptr;

	open_ = true;
	return MakeSharedFromObjectPool<SendBuffer>(shared_from_this(), Buffer(), alloc_size);
}

void SendBufferChunk::Close(uint32 write_size)
{
	ASSERT_CRASH(true == open_);
	open_		= false;
	used_size_	+= write_size;
}

/*---------------------
	SendBufferManager
----------------------*/

SendBufferRef SendBufferManager::Open(uint32 size)
{
	if (nullptr == tl_send_buffer_chunk)
	{
		tl_send_buffer_chunk = Pop();
		tl_send_buffer_chunk->Reset();
	}

	ASSERT_CRASH(false == tl_send_buffer_chunk->IsOpen());

	// 다 사용했으면 버리고 새거로 교체
	if (tl_send_buffer_chunk->FreeSize() < size)
	{
		tl_send_buffer_chunk = Pop();
		tl_send_buffer_chunk->Reset();
	}

	std::cout << "Free : " << tl_send_buffer_chunk->FreeSize() << std::endl;
	return tl_send_buffer_chunk->Open(size);
}

SendBufferChunkRef SendBufferManager::Pop()
{
	std::cout << "Pop SendBufferChunk" << std::endl;

	if (false == send_buffer_chunks_.empty())
	{
		SendBufferChunkRef send_buffer_chunk;
		if (send_buffer_chunks_.try_pop(send_buffer_chunk))
			return send_buffer_chunk;
	}

	return SendBufferChunkRef(ObjectPool<SendBufferChunk>::Allocate(), PushGlobal);
}

void SendBufferManager::Push(SendBufferChunkRef buffer)
{
	send_buffer_chunks_.push(buffer);
}

void SendBufferManager::PushGlobal(SendBufferChunk* buffer)
{
	std::cout << "PushGlobal SendBufferChunk" << std::endl;
	g_send_buffer_manager_->Push(SendBufferChunkRef(buffer, PushGlobal));
}
