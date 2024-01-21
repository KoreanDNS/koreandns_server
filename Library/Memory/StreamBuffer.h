#pragma once

class StreamBuffer
{
public:
	StreamBuffer(int buffer_size = 8192);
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
	int		GetRemainBytesToRead(int read, int write, int buffer_size);
	int		GetRemainBytesToWrite(int read, int write, int buffer_size);
	int		GetNotBrokenGetSize(int read, int write, int buffer_size);
	int		GetNotBrokenPutSize(int read, int write, int buffer_size);

private:
	char*	buffer_;
	int		read_pos_;
	int		write_pos_;
	int		buffer_size_;
	int		now_use_size_;
};