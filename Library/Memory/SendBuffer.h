#pragma once
#include <array>
#include <vector>

#include "concurrent_queue.h"

class SendBufferChunk;

/*----------------
	SendBuffer
-----------------*/
class SendBuffer
{
public:
	SendBuffer(SendBufferChunkRef owner, BYTE* buffer, int32 allocSize);
	~SendBuffer();

	BYTE*	Buffer()	{ return _buffer; }
	int32	WriteSize()	{ return _writeSize; }
	void	Close(uint32 writeSize);

private:
	SendBufferChunkRef	_owner;
	BYTE*				_buffer;
	uint32				_allocSize;
	uint32				_writeSize;
};

/*--------------------
	SendBufferChunk
--------------------*/
class SendBufferChunk : public std::enable_shared_from_this<SendBufferChunk>
{
	enum
	{
		SEND_BUFFER_CHUNK_SIZE = 4096
	};

public:
	SendBufferChunk()	= default;
	~SendBufferChunk()	= default;

#ifdef REFACTORING_SEND_BUFFER_CHUNK_V1
	void				Reset(uint32 allocSize);
#else // REFACTORING_SEND_BUFFER_CHUNK_V1
	void				Reset();
#endif // REFACTORING_SEND_BUFFER_CHUNK_V1
	SendBufferRef		Open(uint32 allocSize);
	void				Close(uint32 writeSize);

	bool				IsOpen()	{ return _open; }
	BYTE*				Buffer()	{ return &_buffer[_usedSize]; }
	uint32				FreeSize()	{ return static_cast<uint32>(_buffer.size()) - _usedSize; }

private:
#ifdef REFACTORING_SEND_BUFFER_CHUNK_V1
	std::vector<BYTE>							_buffer;
#else // REFACTORING_SEND_BUFFER_CHUNK_V1
	std::array<BYTE, SEND_BUFFER_CHUNK_SIZE>	_buffer;
#endif // REFACTORING_SEND_BUFFER_CHUNK_V1
	bool										_open{false};
	uint32										_usedSize{0};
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
	concurrency::concurrent_queue<SendBufferChunkRef> _sendBufferChunks;
};