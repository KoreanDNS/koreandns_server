#pragma once
#include <array>
#include "concurrent_queue.h"

class SendBufferChunk;

/*----------------
	SendBuffer
-----------------*/

class SendBuffer
{
public:
	SendBuffer(SendBufferChunkRef owner, BYTE* buffer, int32 alloc_size);
	~SendBuffer();

	BYTE*	Buffer()	{ return buffer_; }
	int32	WriteSize()	{ return write_size_; }
	void	Close(uint32 write_size);

private:
	SendBufferChunkRef	owner_;
	BYTE*				buffer_;
	uint32				alloc_size_;
	uint32				write_size_;
};

/*--------------------
	SendBufferChunk
--------------------*/

class SendBufferChunk : public std::enable_shared_from_this<SendBufferChunk>
{
	enum
	{
		kSendBufferChunkSize = 6000
	};

public:
	SendBufferChunk();
	~SendBufferChunk();

	void				Reset();
	SendBufferRef		Open(uint32 alloc_size);
	void				Close(uint32 write_size);

	bool				IsOpen()	{ return open_; }
	BYTE*				Buffer()	{ return &buffer_[used_size_]; }
	uint32				FreeSize()	{ return static_cast<uint32>(buffer_.size()) - used_size_; }

private:
	std::array<BYTE, kSendBufferChunkSize>	buffer_;
	bool									open_;
	uint32									used_size_;
};

/*---------------------
	SendBufferManager
----------------------*/

class SendBufferManager
{
public:
	SendBufferManager()		= default;
	~SendBufferManager()	= default;

	SendBufferRef		Open(uint32 size = 4096);

private:
	SendBufferChunkRef	Pop();
	void				Push(SendBufferChunkRef buffer);

	static void			PushGlobal(SendBufferChunk* buffer);

private:
	concurrency::concurrent_queue<SendBufferChunkRef> send_buffer_chunks_;
};