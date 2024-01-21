#pragma once
#include "ObjectPool.h"
//#include "MemoryPool_mail-LockFreePrevious.h"

template <typename T>
class ListQueueLF
{
private:
	struct stNODE
	{
		T _pData;
		stNODE* _pNextNode;
	};

	struct stHead
	{
		stNODE* _pHead;
		LONG64 _Count;
	};

	struct stTail
	{
		stNODE* _pTail;
		LONG64 _Count;
	};

	stHead* _stpHead;
	stTail* _stpTail;

	LONG _lSize;
	ObjectPool<stNODE> _objectPool;

public:
	ListQueueLF()
	{
		_stpHead = (stHead*)_aligned_malloc(sizeof(stHead), 16);
		_stpHead->_pHead = _objectPool.Alloc();
		_stpHead->_pHead->_pNextNode = NULL;
		_stpHead->_Count = 0;

		_stpTail = (stTail*)_aligned_malloc(sizeof(stTail), 16);
		_stpTail->_pTail = _stpHead->_pHead;
		_stpTail->_Count = 0;

		_lSize = 0;
	}

	~ListQueueLF()
	{
		_aligned_free(_stpHead);
		_aligned_free(_stpTail);
	}

	void Enqueue(T InData)
	{
		stNODE* pNewNode = _objectPool.Alloc();
		pNewNode->_pData = InData;
		pNewNode->_pNextNode = NULL;

		stTail* stpTail = _stpTail;
		stTail tail;
		while (1)
		{
			stNODE* pTail = stpTail->_pTail;
			tail._pTail = pTail;
			tail._Count = stpTail->_Count;

			stNODE* next = pTail->_pNextNode;
			if (NULL == next)
			{
				if (next == InterlockedCompareExchangePointer((PVOID*)&pTail->_pNextNode, (PVOID)pNewNode, (PVOID)next))
				{
					InterlockedCompareExchange128((LONG64*)stpTail, (LONG64)tail._Count + 1, (LONG64)pNewNode, (LONG64*)&tail);
					break;
				}
			}
			else
			{
				InterlockedCompareExchange128((LONG64*)stpTail, (LONG64)tail._Count + 1, (LONG64)next, (LONG64*)&tail);
			}
		}

		InterlockedIncrement(&_lSize);
	}

	bool Dequeue(T* OutData)
	{
		const LONG lUseSize = InterlockedDecrement(&_lSize);
		if (lUseSize < 0)
		{
			InterlockedIncrement(&_lSize);
			return false;
		}

		stNODE* pNext;

		stHead* stpHead = _stpHead;
		stHead TempHead;

		T TempData = NULL;
		do
		{
			TempHead._pHead = stpHead->_pHead;
			TempHead._Count = stpHead->_Count;
			pNext = TempHead._pHead->_pNextNode;
			if (NULL == pNext)
				continue;

			TempData = pNext->_pData;
		} while (!InterlockedCompareExchange128((LONG64*)stpHead, (LONG64)TempHead._Count + 1, (LONG64)pNext, (LONG64*)&TempHead));

		stTail tail;
		stTail* stpTail = _stpTail;
		tail._pTail = stpTail->_pTail;
		tail._Count = stpTail->_Count;
		if (TempHead._pHead == tail._pTail)
			InterlockedCompareExchange128((LONG64*)stpTail, (LONG64)tail._Count + 1, (LONG64)tail._pTail->_pNextNode, (LONG64*)&tail);

		*OutData = TempData;
		_objectPool.Free(TempHead._pHead);

		return true;
	}

	LONG GetUseSize()
	{
		return _lSize;
	}

	int Peek(T* OutData, const int iCount)
	{
		stNODE* pCurrentNode = _stpHead->_pHead->_pNextNode;
		int iSuccessCount;
		for (iSuccessCount = 0; iSuccessCount < iCount; iSuccessCount++)
		{
			if (NULL == pCurrentNode)
				break;

			OutData[iSuccessCount] = pCurrentNode->_pData;
			pCurrentNode = pCurrentNode->_pNextNode;
		}

		return iSuccessCount;
	}
};