#pragma once

class StreamBuffer
{
public:
	StreamBuffer(int bufferSize = 8192);
	virtual ~StreamBuffer();

	char*	GetBufferPtr()			const;
	char*	GetReadBufferPtr()		const;
	char*	GetWriteBufferPtr()		const;

	int		GetReadPos()			const;
	int		GetWritePos()			const;

	int		GetBufferSize()			const;
	int		GetRemainBytesToRead()	const;
	int		GetRemainBytesToWrite()	const;

	int		GetNotBrokenGetSize();
	int		GetNotBrokenPutSize();

	int		Enqueue(char* data, int size);
	int		Dequeue(char* data, int size);
	int		Peek(char* data, int size);

	int		MoveReadPos(int size);
	int		MoveWritePos(int size);
	void	ResetReadAndWritePos();

private:
	int		GetRemainBytesToRead(int read, int write, int bufferSize);
	int		GetRemainBytesToWrite(int read, int write, int bufferSize);
	int		GetNotBrokenGetSize(int read, int write, int bufferSize);
	int		GetNotBrokenPutSize(int read, int write, int bufferSize);

private:
	char*	_buffer;
	int		_readPos;
	int		_writePos;
	int		_bufferSize;
	int		_nowUseSize;
};