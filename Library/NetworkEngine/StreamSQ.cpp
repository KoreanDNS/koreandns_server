#include "stdafx.h"

#include "StreamSQ.h"
#include <stdlib.h>
#include <memory.h>

StreamSQ::~StreamSQ()
{
#ifdef dfCRITICAL
	DeleteCriticalSection(&m_cs);
#endif

	free(buffer_);
}

StreamSQ::StreamSQ(const int buffer_size)
{
	Initial(buffer_size);
}

void StreamSQ::Initial(const int buffer_size)
{
#ifdef dfCRITICAL
	InitializeCriticalSection(&m_cs);
#else
	InitializeSRWLock(&m_sl);
#endif

	buffer_			= reinterpret_cast<char*>(malloc(buffer_size + 1));
	buffer_size_	= buffer_size;
	read_pos_		= 0;
	write_pos_		= 0;
	now_use_size_	= 0;
}

//void StreamSQ::ReInitial(const int buffer_size)
//{
//	if (buffer_)
//		free(buffer_);
//
//	buffer_ = (char*)malloc(buffer_size + 1);
//	buffer_size_ = buffer_size;
//	read_pos_ = 0;
//	write_pos_ = 0;
//	now_use_size_ = 0;
//}

int StreamSQ::GetBufferSize()
{
	return buffer_size_;
}

int StreamSQ::GetFrontValue()
{
	return read_pos_;
}

int StreamSQ::GetRearValue()
{
	return write_pos_;
}

int StreamSQ::GetUseSize()
{
	int read		= read_pos_;
	int write		= write_pos_;
	int buffer_size	= buffer_size_;
	return ((read <= write) ? write - read : buffer_size - read + (write + 1));
}

int StreamSQ::GetUseSize(int read, int write, int buffer_size)
{
	return ((read <= write) ? write - read : buffer_size - read + (write + 1));
}

int StreamSQ::GetFreeSize()
{
	int read		= read_pos_;
	int write		= write_pos_;
	int buffer_size	= buffer_size_;
	return ((read <= write) ? buffer_size - (write - read) : read - (write + 1));
}

int StreamSQ::GetFreeSize(int read, int write, int buffer_size)
{
	return ((read <= write) ? buffer_size - (write - read) : read - (write + 1));
}

int StreamSQ::GetNotBrokenGetSize()
{
	int original_read	= read_pos_;
	int original_write	= write_pos_;
	int buffer_size		= buffer_size_;

	int use_size = GetUseSize(original_read, original_write, buffer_size);
	if (use_size <= 0)
		return use_size;

	int dequeue_size = use_size;

	if (original_write <= original_read)
	{
		if ((buffer_size + 1) < (original_read + dequeue_size))
			dequeue_size = (buffer_size + 1) - original_read;
	}

	return dequeue_size;
}

int StreamSQ::GetNotBrokenGetSize(int read, int write, int buffer_size)
{
	int use_size = GetUseSize(read, write, buffer_size);
	if (use_size <= 0)
		return use_size;

	int dequeue_size = use_size;

	if (write <= read)
	{
		if ((buffer_size + 1) < (read + dequeue_size))
			dequeue_size = (buffer_size + 1) - write;
	}

	return dequeue_size;
}

int StreamSQ::GetNotBrokenPutSize()
{
	int original_read	= read_pos_;
	int original_write	= write_pos_;
	int buffer_size		= buffer_size_;

	int free_size = GetFreeSize(original_read, original_write, buffer_size);
	if (free_size <= 0)
		return free_size;

	int enqueue_size = free_size;

	if (original_read <= original_write)
	{
		if ((buffer_size + 1) < (original_write + enqueue_size))
			enqueue_size = (buffer_size + 1) - original_write;
	}

	return enqueue_size;
}

int StreamSQ::GetNotBrokenPutSize(int read, int write, int buffer_size)
{
	int free_size = GetFreeSize(read, write, buffer_size);
	if (free_size <= 0)
		return free_size;

	int enqueue_size = free_size;

	if (read <= write)
	{
		if ((buffer_size + 1) < (write + enqueue_size))
			enqueue_size = (buffer_size + 1) - write;
	}

	return enqueue_size;
}

int StreamSQ::Enqueue(char* data, int size)
{
	int original_write	= write_pos_;
	int original_read	= read_pos_;
	int buffer_size		= buffer_size_;

	int free_size = GetFreeSize(original_read, original_write, buffer_size);
	if (free_size <= 0)
		return free_size;

	int enqueue_size = free_size;
	if (size < enqueue_size)
		enqueue_size = size;

	int split_count = 0;
	if (original_read <= original_write)
	{
		if ((buffer_size + 1) < (original_write + enqueue_size))
			split_count = (original_write + enqueue_size) - (buffer_size + 1);
	}

	int pos = 0;
	if (split_count)
	{
		int copy_size = enqueue_size - split_count;
		memcpy(buffer_ + original_write, data, copy_size);

		data += copy_size;

		memcpy(buffer_ + pos, data, split_count);
		pos += split_count;
	}
	else
	{
		memcpy(buffer_ + original_write, data, enqueue_size);
		original_write += enqueue_size;

		if (original_write <= buffer_size)
			pos = original_write;
	}
	write_pos_ = pos;

	//now_use_size_ += enqueue_size;

	return enqueue_size;
}

int StreamSQ::Dequeue(char* data, int size)
{
	int original_read	= read_pos_;
	int original_write	= write_pos_;
	int buffer_size		= buffer_size_;

	int use_size = GetUseSize(original_read, original_write, buffer_size);
	if (use_size <= 0)
		return use_size;

	int dequeue_size = use_size;
	if (size < dequeue_size)
		dequeue_size = size;

	int split_count = 0;
	if (original_write <= original_read)
	{
		if ((buffer_size + 1) < (original_read + dequeue_size))
			split_count = (original_read + dequeue_size) - (buffer_size + 1);
	}

	if (split_count)
	{
		int copy_size = dequeue_size - split_count;
		memcpy(data, buffer_ + original_read, copy_size);

		data += copy_size;

		original_read = 0;
		memcpy(data, buffer_ + original_read, split_count);
		original_read += split_count;
		read_pos_ = original_read;
	}
	else
	{
		memcpy(data, buffer_ + original_read, dequeue_size);
		original_read += dequeue_size;
		read_pos_ = ((buffer_size < original_read) ? 0 : original_read);
	}

	return dequeue_size;
}

int StreamSQ::Peek(char* data, int size)
{
	int original_read	= read_pos_;
	int original_write	= write_pos_;
	int buffer_size		= buffer_size_;

	int use_size = GetUseSize(original_read, original_write, buffer_size);
	if (use_size <= 0)
		return use_size;

	int peek_size = use_size;
	if (size < peek_size)
		peek_size = size;

	int split_count = 0;
	if (original_write <= original_read)
	{
		if ((buffer_size + 1) < (original_read + peek_size))
			split_count = (original_read + peek_size) - (buffer_size + 1);
	}

	int temp_size = peek_size;
	if (split_count)
	{
		int copySize = peek_size - split_count;
		memcpy(data, buffer_ + original_read, copySize);

		data += copySize;

		original_read	= 0;
		temp_size		= split_count;
	}

	memcpy(data, buffer_ + original_read, temp_size);
	return peek_size;
}

int StreamSQ::RemoveData(int size)
{
	int original_read	= read_pos_;
	int original_write	= write_pos_;
	int buffer_size		= buffer_size_;

	int use_size = GetUseSize(original_read, original_write, buffer_size);
	if (use_size <= 0)
		return use_size;

	int dequeue_size = use_size;
	if (size < dequeue_size)
		dequeue_size = size;

	int split_count = 0;
	if (original_write <= original_read)
	{
		if ((buffer_size + 1) < (original_read + dequeue_size))
			split_count = (original_read + dequeue_size) - (buffer_size + 1);
	}

	if (split_count)
	{
		original_read = 0;
		original_read += split_count;
		read_pos_ = original_read;
	}
	else
	{
		original_read += dequeue_size;
		if (buffer_size < original_read)	read_pos_ = 0;
		else								read_pos_ = original_read;
	}

	now_use_size_ -= dequeue_size;
	return dequeue_size;
}

int StreamSQ::MoveWritePos(int size)
{
	int original_write	= write_pos_;
	int original_read	= read_pos_;
	int buffer_size		= buffer_size_;

	int free_size = GetFreeSize(original_read, original_write, buffer_size);
	if (free_size <= 0)
		return free_size;

	int enqueue_size = free_size;
	if (size < enqueue_size)
		enqueue_size = size;

	int split_count = 0;
	if (original_read <= original_write)
	{
		if ((buffer_size + 1) < (original_write + enqueue_size))
			split_count = (original_write + enqueue_size) - (buffer_size + 1);
	}

	int pos = split_count;
	if (0 == split_count)
	{
		pos = original_write + enqueue_size;
		if (buffer_size < pos)
			pos = 0;
	}
	write_pos_ = pos;

	now_use_size_ += enqueue_size;
	return enqueue_size;
}

void StreamSQ::ResetReadAndWritePos()
{
	read_pos_	= 0;
	write_pos_	= 0;
}

char* StreamSQ::GetBufferPtr()
{
	return buffer_;
}

char* StreamSQ::GetReadBufferPtr()
{
	return buffer_ + read_pos_;
}

char* StreamSQ::GetWriteBufferPtr() const
{
	return buffer_ + write_pos_;
}

void StreamSQ::Lock()
{
#ifdef dfCRITICAL
	EnterCriticalSection(&m_cs);
#else
	AcquireSRWLockExclusive(&m_sl);
#endif
}

void StreamSQ::UnLock()
{
#ifdef dfCRITICAL
	LeaveCriticalSection(&m_cs);
#else
	ReleaseSRWLockExclusive(&m_sl);
#endif
}