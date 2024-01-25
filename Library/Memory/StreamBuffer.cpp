#include "pch.h"
#include "StreamBuffer.h"

StreamBuffer::StreamBuffer(const int bufferSize)
{
	_buffer		= reinterpret_cast<char*>(malloc(bufferSize + 1));
	_bufferSize	= bufferSize;
	_readPos	= 0;
	_writePos	= 0;
	_nowUseSize	= 0;
}

StreamBuffer::~StreamBuffer()
{
	free(_buffer);
}

char* StreamBuffer::GetBufferPtr() const
{
	return _buffer;
}

char* StreamBuffer::GetReadBufferPtr() const
{
	return _buffer + _readPos;
}

char* StreamBuffer::GetWriteBufferPtr() const
{
	return _buffer + _writePos;
}

int StreamBuffer::GetBufferSize() const
{
	return _bufferSize;
}

int StreamBuffer::GetRemainBytesToRead() const
{
	int read		= _readPos;
	int write		= _writePos;
	int bufferSize	= _bufferSize;
	return ((read <= write) ? write - read : bufferSize - read + (write + 1));
}

int StreamBuffer::GetReadPos() const
{
	return _readPos;
}

int StreamBuffer::GetWritePos() const
{
	return _writePos;
}

int StreamBuffer::GetRemainBytesToWrite() const
{
	int read		= _readPos;
	int write		= _writePos;
	int bufferSize	= _bufferSize;
	return ((read <= write) ? bufferSize - (write - read) : read - (write + 1));
}

int StreamBuffer::GetNotBrokenGetSize()
{
	int originalRead	= _readPos;
	int originalWrite	= _writePos;
	int bufferSize		= _bufferSize;

	int use_size = GetRemainBytesToRead(originalRead, originalWrite, bufferSize);
	if (use_size <= 0)
		return use_size;

	int dequeue_size = use_size;

	if (originalWrite <= originalRead)
	{
		if ((bufferSize + 1) < (originalRead + dequeue_size))
			dequeue_size = (bufferSize + 1) - originalRead;
	}

	return dequeue_size;
}

int StreamBuffer::GetNotBrokenPutSize()
{
	int originalRead	= _readPos;
	int originalWrite	= _writePos;
	int bufferSize		= _bufferSize;

	int free_size = GetRemainBytesToWrite(originalRead, originalWrite, bufferSize);
	if (free_size <= 0)
		return free_size;

	int enqueue_size = free_size;

	if (originalRead <= originalWrite)
	{
		if ((bufferSize + 1) < (originalWrite + enqueue_size))
			enqueue_size = (bufferSize + 1) - originalWrite;
	}

	return enqueue_size;
}

int StreamBuffer::Enqueue(char* data, int size)
{
	int originalWrite	= _writePos;
	int originalRead	= _readPos;
	int bufferSize		= _bufferSize;

	int freeSize = GetRemainBytesToWrite(originalRead, originalWrite, bufferSize);
	if (freeSize <= 0)
		return freeSize;

	int enqueueSize = freeSize;
	if (size < enqueueSize)
		enqueueSize = size;

	int splitCount = 0;
	if (originalRead <= originalWrite)
	{
		if ((bufferSize + 1) < (originalWrite + enqueueSize))
			splitCount = (originalWrite + enqueueSize) - (bufferSize + 1);
	}

	int pos = 0;
	if (splitCount)
	{
		int copy_size = enqueueSize - splitCount;
		memcpy(_buffer + originalWrite, data, copy_size);

		data += copy_size;

		memcpy(_buffer + pos, data, splitCount);
		pos += splitCount;
	}
	else
	{
		memcpy(_buffer + originalWrite, data, enqueueSize);
		originalWrite += enqueueSize;

		if (originalWrite <= bufferSize)
			pos = originalWrite;
	}
	_writePos = pos;

	//now_use_size_ += enqueue_size;

	return enqueueSize;
}

int StreamBuffer::Dequeue(char* data, int size)
{
	int originalRead	= _readPos;
	int originalWrite	= _writePos;
	int bufferSize		= _bufferSize;

	int useSize = GetRemainBytesToRead(originalRead, originalWrite, bufferSize);
	if (useSize <= 0)
		return useSize;

	int dequeueSize = useSize;
	if (size < dequeueSize)
		dequeueSize = size;

	int splitCount = 0;
	if (originalWrite <= originalRead)
	{
		if ((bufferSize + 1) < (originalRead + dequeueSize))
			splitCount = (originalRead + dequeueSize) - (bufferSize + 1);
	}

	if (splitCount)
	{
		int copySize = dequeueSize - splitCount;
		memcpy(data, _buffer + originalRead, copySize);

		data += copySize;

		originalRead = 0;
		memcpy(data, _buffer + originalRead, splitCount);
		originalRead += splitCount;
		_readPos = originalRead;
	}
	else
	{
		memcpy(data, _buffer + originalRead, dequeueSize);
		originalRead += dequeueSize;
		_readPos = ((bufferSize < originalRead) ? 0 : originalRead);
	}

	return dequeueSize;
}

int StreamBuffer::Peek(char* data, int size)
{
	int originalRead	= _readPos;
	int originalWrite	= _writePos;
	int bufferSize		= _bufferSize;

	int useSize = GetRemainBytesToRead(originalRead, originalWrite, bufferSize);
	if (useSize <= 0)
		return useSize;

	int peekSize = useSize;
	if (size < peekSize)
		peekSize = size;

	int splitCount = 0;
	if (originalWrite <= originalRead)
	{
		if ((bufferSize + 1) < (originalRead + peekSize))
			splitCount = (originalRead + peekSize) - (bufferSize + 1);
	}

	int tempSize = peekSize;
	if (splitCount)
	{
		int copySize = peekSize - splitCount;
		memcpy(data, _buffer + originalRead, copySize);

		data += copySize;

		originalRead	= 0;
		tempSize		= splitCount;
	}

	memcpy(data, _buffer + originalRead, tempSize);
	return peekSize;
}

int StreamBuffer::MoveReadPos(int size)
{
	int originalRead	= _readPos;
	int originalWrite	= _writePos;
	int bufferSize		= _bufferSize;

	int useSize = GetRemainBytesToRead(originalRead, originalWrite, bufferSize);
	if (useSize <= 0)
		return useSize;

	int dequeueSize = useSize;
	if (size < dequeueSize)
		dequeueSize = size;

	int splitCount = 0;
	if (originalWrite <= originalRead)
	{
		if ((bufferSize + 1) < (originalRead + dequeueSize))
			splitCount = (originalRead + dequeueSize) - (bufferSize + 1);
	}

	if (splitCount)
	{
		originalRead = 0;
		originalRead += splitCount;
		_readPos = originalRead;
	}
	else
	{
		originalRead += dequeueSize;
		if (bufferSize < originalRead)	_readPos = 0;
		else							_readPos = originalRead;
	}

	_nowUseSize -= dequeueSize;
	return dequeueSize;
}

int StreamBuffer::MoveWritePos(int size)
{
	int originalWrite	= _writePos;
	int originalRead	= _readPos;
	int bufferSize		= _bufferSize;

	int freeSize = GetRemainBytesToWrite(originalRead, originalWrite, bufferSize);
	if (freeSize <= 0)
		return freeSize;

	int enqueueSize = freeSize;
	if (size < enqueueSize)
		enqueueSize = size;

	int splitCount = 0;
	if (originalRead <= originalWrite)
	{
		if ((bufferSize + 1) < (originalWrite + enqueueSize))
			splitCount = (originalWrite + enqueueSize) - (bufferSize + 1);
	}

	int pos = splitCount;
	if (0 == splitCount)
	{
		pos = originalWrite + enqueueSize;
		if (bufferSize < pos)
			pos = 0;
	}
	_writePos = pos;

	_nowUseSize += enqueueSize;
	return enqueueSize;
}

void StreamBuffer::ResetReadAndWritePos()
{
	_readPos	= 0;
	_writePos	= 0;
}

int StreamBuffer::GetRemainBytesToRead(int read, int write, int bufferSize)
{
	return ((read <= write) ? write - read : bufferSize - read + (write + 1));
}

int StreamBuffer::GetRemainBytesToWrite(int read, int write, int bufferSize)
{
	return ((read <= write) ? bufferSize - (write - read) : read - (write + 1));
}

int StreamBuffer::GetNotBrokenGetSize(int read, int write, int bufferSize)
{
	int useSize = GetRemainBytesToRead(read, write, bufferSize);
	if (useSize <= 0)
		return useSize;

	int dequeue_size = useSize;

	if (write <= read)
	{
		if ((bufferSize + 1) < (read + dequeue_size))
			dequeue_size = (bufferSize + 1) - write;
	}

	return dequeue_size;
}

int StreamBuffer::GetNotBrokenPutSize(int read, int write, int bufferSize)
{
	int freeSize = GetRemainBytesToWrite(read, write, bufferSize);
	if (freeSize <= 0)
		return freeSize;

	int enqueue_size = freeSize;

	if (read <= write)
	{
		if ((bufferSize + 1) < (write + enqueue_size))
			enqueue_size = (bufferSize + 1) - write;
	}

	return enqueue_size;
}
