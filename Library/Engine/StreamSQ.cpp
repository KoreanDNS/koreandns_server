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


StreamSQ::StreamSQ(const int iBufferSize)
{
	Initial(iBufferSize);
}

void StreamSQ::Initial(const int iBufferSize)
{
#ifdef dfCRITICAL
	InitializeCriticalSection(&m_cs);
#else
	InitializeSRWLock(&m_sl);
#endif

	buffer_			= reinterpret_cast<char*>(malloc(iBufferSize + 1));
	buffer_size_	= iBufferSize;
	read_pos_		= 0;
	write_pos_		= 0;
	m_nowUseSize	= 0;
}


//void StreamSQ::ReInitial(const int iBufferSize)
//{
//	if (buffer_)
//		free(buffer_);
//
//	buffer_ = (char*)malloc(iBufferSize + 1);
//	buffer_size_ = iBufferSize;
//	read_pos_ = 0;
//	write_pos_ = 0;
//	m_nowUseSize = 0;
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
	int iSize;

	const int iFront = read_pos_;
	const int iRear = write_pos_;

	if (iFront <= iRear) iSize = iRear - iFront;
	else                 iSize = buffer_size_ - iFront + (iRear + 1);

	return iSize;
	//return m_nowUseSize;
}

int StreamSQ::GetUseSize(const int iFront, const int iRear, const int iBufferSize)
{
	int iSize;
	if (iFront <= iRear) iSize = iRear - iFront;
	else                 iSize = iBufferSize - iFront + (iRear + 1);

	return iSize;
}

int StreamSQ::GetFreeSize()
{
	int iSize;

	const int iFront = read_pos_;
	const int iRear = write_pos_;

	if (iFront <= iRear) iSize = buffer_size_ - (iRear - iFront);
	else                 iSize = iFront - (iRear + 1);

	return iSize;
}

int StreamSQ::GetFreeSize(const int iFront, const int iRear, const int iBufferSize)
{
	int iSize;
	if (iFront <= iRear) iSize = iBufferSize - (iRear - iFront);
	else                 iSize = iFront - (iRear + 1);
	return iSize;
}

int StreamSQ::GetNotBrokenGetSize()
{
	const int iOriginalFront = read_pos_;
	const int iOriginalRear = write_pos_;
	const int iBufferSize = buffer_size_;

	const int iUseSize = GetUseSize(iOriginalFront, iOriginalRear, iBufferSize);
	if (iUseSize <= 0)
		return iUseSize;

	int iDeqSize = iUseSize;

	if (iOriginalRear <= iOriginalFront)
	{
		if ((iBufferSize + 1) < (iOriginalFront + iDeqSize))
			iDeqSize = (iBufferSize + 1) - iOriginalFront;
	}

	return iDeqSize;
}

int StreamSQ::GetNotBrokenGetSize(const int iFront, const int iRear, const int iBufferSize)
{
	const int iUseSize = GetUseSize(iFront, iRear, iBufferSize);
	if (iUseSize <= 0)
		return iUseSize;

	int iDeqSize = iUseSize;

	if (iRear <= iFront)
	{
		if ((iBufferSize + 1) < (iFront + iDeqSize))
			iDeqSize = (iBufferSize + 1) - iRear;
	}

	return iDeqSize;
}

int StreamSQ::GetNotBrokenPutSize()
{
	const int iOriginalFront = read_pos_;
	const int iOriginalRear = write_pos_;
	const int iBufferSize = buffer_size_;

	const int iFreeSize = GetFreeSize(iOriginalFront, iOriginalRear, iBufferSize);
	if (iFreeSize <= 0)
		return iFreeSize;

	int iEnqSize = iFreeSize;

	if (iOriginalFront <= iOriginalRear)
	{
		if ((iBufferSize + 1) < (iOriginalRear + iEnqSize))
			iEnqSize = (iBufferSize + 1) - iOriginalRear;
	}

	return iEnqSize;
}

int StreamSQ::GetNotBrokenPutSize(const int iFront, const int iRear, const int iBufferSize)
{
	const int iFreeSize = GetFreeSize(iFront, iRear, iBufferSize);
	if (iFreeSize <= 0)
		return iFreeSize;

	int iEnqSize = iFreeSize;

	if (iFront <= iRear)
	{
		if ((iBufferSize + 1) < (iRear + iEnqSize))
			iEnqSize = (iBufferSize + 1) - iRear;
	}

	return iEnqSize;
}

int StreamSQ::Enqueue(char* chpData, const int iSize)
{
	int iOriginalRear = write_pos_;
	const int iOriginalFront = read_pos_;
	const int iBufferSize = buffer_size_;

	const int iFreeSize = GetFreeSize(iOriginalFront, iOriginalRear, iBufferSize);
	if (iFreeSize <= 0)
		return iFreeSize;

	int iEnqSize = iFreeSize;
	if (iSize < iEnqSize)
		iEnqSize = iSize;

	int iSplitCnt = 0;
	if (iOriginalFront <= iOriginalRear)
	{
		if ((iBufferSize + 1) < (iOriginalRear + iEnqSize))
			iSplitCnt = (iOriginalRear + iEnqSize) - (iBufferSize + 1);
	}

	if (iSplitCnt)
	{
		int iCopySize = iEnqSize - iSplitCnt;
		memcpy(buffer_ + iOriginalRear, chpData, iCopySize);

		chpData += iCopySize;

		iOriginalRear = 0;
		memcpy(buffer_ + iOriginalRear, chpData, iSplitCnt);
		iOriginalRear += iSplitCnt;
		write_pos_ = iOriginalRear;
	}
	else
	{
		memcpy(buffer_ + iOriginalRear, chpData, iEnqSize);
		iOriginalRear += iEnqSize;
		if (iBufferSize < iOriginalRear) write_pos_ = 0;
		else                             write_pos_ = iOriginalRear;
	}

	//m_nowUseSize += iEnqSize;

	return iEnqSize;
}

int StreamSQ::Dequeue(char* chpDest, const int iSize)
{
	int iOriginalFront = read_pos_;
	const int iOriginalRear = write_pos_;
	const int iBufferSize = buffer_size_;

	const int iUseSize = GetUseSize(iOriginalFront, iOriginalRear, iBufferSize);
	if (iUseSize <= 0)
		return iUseSize;

	int iDeqSize = iUseSize;
	if (iSize < iDeqSize)
		iDeqSize = iSize;

	int iSplitCnt = 0;
	if (iOriginalRear <= iOriginalFront)
	{
		if ((iBufferSize + 1) < (iOriginalFront + iDeqSize))
			iSplitCnt = (iOriginalFront + iDeqSize) - (iBufferSize + 1);
	}

	if (iSplitCnt)
	{
		int iCopySize = iDeqSize - iSplitCnt;
		memcpy(chpDest, buffer_ + iOriginalFront, iCopySize);

		chpDest += iCopySize;

		iOriginalFront = 0;
		memcpy(chpDest, buffer_ + iOriginalFront, iSplitCnt);
		iOriginalFront += iSplitCnt;
		read_pos_ = iOriginalFront;
	}
	else
	{
		memcpy(chpDest, buffer_ + iOriginalFront, iDeqSize);
		iOriginalFront += iDeqSize;
		read_pos_ = ((iBufferSize < iOriginalFront) ? 0 : iOriginalFront);
	}

	return iDeqSize;
}

int StreamSQ::Peek(char* chpDest, const int iSize)
{
	int originalFront		= read_pos_;
	const int originalRear	= write_pos_;
	const int bufferSize	= buffer_size_;

	const int useSize = GetUseSize(originalFront, originalRear, bufferSize);
	if (useSize <= 0)
		return useSize;

	int peekSize = useSize;
	if (iSize < peekSize)
		peekSize = iSize;

	int splitCnt = 0;
	if (originalRear <= originalFront)
	{
		if ((bufferSize + 1) < (originalFront + peekSize))
			splitCnt = (originalFront + peekSize) - (bufferSize + 1);
	}

	int tempSize = peekSize;
	if (splitCnt)
	{
		int copySize = peekSize - splitCnt;
		memcpy(chpDest, buffer_ + originalFront, copySize);

		chpDest += copySize;

		originalFront	= 0;
		tempSize		= splitCnt;
	}

	memcpy(chpDest, buffer_ + originalFront, tempSize);
	return peekSize;
}

int StreamSQ::RemoveData(const int iSize)
{
	int iOriginalFront = read_pos_;
	const int iOriginalRear = write_pos_;
	const int iBufferSize = buffer_size_;

	const int iUseSize = GetUseSize(iOriginalFront, iOriginalRear, iBufferSize);
	if (iUseSize <= 0)
		return iUseSize;

	int iDeqSize = iUseSize;
	if (iSize < iDeqSize)
		iDeqSize = iSize;

	int iSplitCnt = 0;
	if (iOriginalRear <= iOriginalFront)
	{
		if ((iBufferSize + 1) < (iOriginalFront + iDeqSize))
			iSplitCnt = (iOriginalFront + iDeqSize) - (iBufferSize + 1);
	}

	if (iSplitCnt)
	{
		iOriginalFront = 0;
		iOriginalFront += iSplitCnt;
		read_pos_ = iOriginalFront;
	}
	else
	{
		iOriginalFront += iDeqSize;
		if (iBufferSize < iOriginalFront) read_pos_ = 0;
		else                              read_pos_ = iOriginalFront;
	}

	m_nowUseSize -= iDeqSize;
	return iDeqSize;
}

int StreamSQ::MoveWritePos(const int iSize)
{
	int iOriginalRear = write_pos_;
	const int iOriginalFront = read_pos_;
	const int iBufferSize = buffer_size_;

	const int iFreeSize = GetFreeSize(iOriginalFront, iOriginalRear, iBufferSize);
	if (iFreeSize <= 0)
		return iFreeSize;

	int iEnqSize = iFreeSize;
	if (iSize < iEnqSize)
		iEnqSize = iSize;

	int iSplitCnt = 0;
	if (iOriginalFront <= iOriginalRear)
	{
		if ((iBufferSize + 1) < (iOriginalRear + iEnqSize))
			iSplitCnt = (iOriginalRear + iEnqSize) - (iBufferSize + 1);
	}

	if (iSplitCnt)
	{

		iOriginalRear = 0;
		iOriginalRear += iSplitCnt;
		write_pos_ = iOriginalRear;
	}
	else
	{
		iOriginalRear += iEnqSize;
		if (iBufferSize < iOriginalRear) write_pos_ = 0;
		else                             write_pos_ = iOriginalRear;
	}

	m_nowUseSize += iEnqSize;
	return iEnqSize;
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