/*---------------------------------------------------------------

ObjectPool.

메모리 풀 클래스.
특정 데이타(구조체,클래스,변수)를 일정량 할당 후 나눠쓴다.

- 사용법.

ObjectPool<DATA> MemPool(300, FALSE);
DATA *data = MemPool.Alloc();
data 사용
ObjectPool.Free(data);


----------------------------------------------------------------*/
#pragma once

#include <assert.h>
#include <new.h>
#include <Windows.h>

//CAS 는 Compare - And - Swap 의 약자로서 윈도우 API 에서는 InterlockedCompareExchange 와 같음.
template <typename DATA>
class ObjectPool
{
	enum { eCodeValue = 0x2f4f6f8f };

	/* **************************************************************** */
	// 각 블럭 앞에 사용될 노드 구조체.
	/* **************************************************************** */
	struct BlockNode
	{
		DATA		m_data;
		int			m_code		{eCodeValue};
		BlockNode*	m_nextBlock	{nullptr};
	};

	struct BlockTop
	{
		BlockNode*	m_freeTop;
		LONG64		m_count;
	};

public:
	ObjectPool();
	virtual	~ObjectPool();

	DATA*	Alloc(void);		//pop 행위
	bool	Free(DATA* data);	//push

	// 현재 확보 된 블럭 개수를 얻는다. (메모리풀 내부의 전체 개수)
	LONG	GetAllocCount(void)	const	{ return m_allocCount; }

	// 현재 사용중인 블럭 개수를 얻는다.
	LONG	GetUseCount(void)	const	{ return m_useCount; }

private:
	BlockTop*	m_blockTop;
	LONG		m_allocCount;
	LONG		m_useCount;

	DWORD		m_pageSize;
	DWORD		m_tlsIndex;
};



template <typename DATA>
ObjectPool<DATA>::ObjectPool()
{
	m_blockTop = static_cast<BlockTop*>(_aligned_malloc(sizeof(BlockTop), 16));
	m_blockTop->m_freeTop	= nullptr;
	m_blockTop->m_count		= 0;

	m_useCount		= 0;
	m_allocCount	= 0;
}

template <typename DATA>
ObjectPool<DATA>::~ObjectPool()
{
	const BlockNode* tempFreeNode = m_blockTop->m_freeTop;
	while (tempFreeNode)
	{
		BlockNode const * const deleteNode	= tempFreeNode;
		tempFreeNode						= tempFreeNode->m_nextBlock;
		delete deleteNode;
	}
	_aligned_free(m_blockTop);
}

template <typename DATA>
DATA* ObjectPool<DATA>::Alloc(void)
{
	// 블럭 하나를 할당받는다.

	BlockNode*	newNode		= nullptr;
	LONG		allocCount	= m_allocCount;
	LONG		useCount	= InterlockedIncrement(&m_useCount);

	if (allocCount < useCount)
	{
		newNode = new BlockNode;
		InterlockedIncrement(&m_allocCount);
	}
	else
	{
		BlockTop	blockCompareTop;
		BlockTop*	blockTop = m_blockTop;
		do
		{
			blockCompareTop.m_freeTop	= blockTop->m_freeTop;
			blockCompareTop.m_count		= blockTop->m_count;
			newNode						= blockCompareTop.m_freeTop;
		} while (!InterlockedCompareExchange128(reinterpret_cast<LONG64*>(blockTop), blockCompareTop.m_count + 1, reinterpret_cast<LONG64>(newNode->m_nextBlock), reinterpret_cast<LONG64*>(&blockCompareTop)));
		newNode->m_code = eCodeValue;
	}

	return &newNode->m_data;
}

template <typename DATA>
bool ObjectPool<DATA>::Free(DATA* data)
{
	// 사용중이던 블럭을 해제한다.

	if (nullptr == data)
		return false;

	BlockNode* tempNode = reinterpret_cast<BlockNode*>(data);
	if (nullptr == tempNode || eCodeValue != tempNode->m_code)
		return false;

	tempNode->m_code = 0;

	BlockTop	blockCompareTop;
	BlockTop*	blockTop = m_blockTop;
	do
	{
		blockCompareTop.m_freeTop	= blockTop->m_freeTop;
		blockCompareTop.m_count		= blockTop->m_count;
		tempNode->m_nextBlock		= blockCompareTop.m_freeTop;
	} while (!InterlockedCompareExchange128(reinterpret_cast<LONG64*>(blockTop), blockCompareTop.m_count + 1, reinterpret_cast<LONG64>(tempNode), reinterpret_cast<LONG64*>(&blockCompareTop)));

	InterlockedDecrement(&m_useCount);
	return true;
}