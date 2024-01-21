// ReSharper disable CppClangTidyClangDiagnosticInvalidUtf8
#pragma once

/*---------------------------------------------------------------

KoreanDNS ObjectPool.

메모리 풀 클래스.
특정 데이타(구조체,클래스,변수)를 일정량 할당 후 나눠쓴다.

- 사용법.

KoreanDNS::ObjectPool<DATA> MemPool(300, FALSE);
DATA *pData = MemPool.Alloc();

pData 사용

MemPool.Free(pData);


----------------------------------------------------------------*/
#include "ObjectPool.h"

//CAS 는 Compare - And - Swap 의 약자로서 윈도우 API 에서는 InterlockedCompareExchange 와 같음.
template <typename DATA>
class ObjectPoolTLS
{
	enum { eAllocCount = 200 };

	class ChunkBlock
	{
		friend ObjectPoolTLS;

		struct BlockNode
		{
			DATA		m_data;
			ChunkBlock* m_chunk;
			BlockNode*	m_nextBlock;
		};

	public:
		ChunkBlock();
		~ChunkBlock();

	private:
		void initializeAlloc(const int blockNum);

	private:
		BlockNode*	m_top;
		BlockNode*	m_freeNode;
		LONG		m_allocCount;
		LONG		m_freeCount;
	};

public:
	ObjectPoolTLS();
	virtual	~ObjectPoolTLS() = default;

	DATA*	Alloc(void);		//pop 행위
	bool	Free(DATA* data);	//push

	DWORD	GetAllocCount(void);
	DWORD	GetUseCount(void);

private:
	ObjectPool<ChunkBlock>	m_chunkBlockMemoryPool;
	DWORD					m_freeCount;
	thread_local static ChunkBlock*	thread_local_chunk_;
};

template <typename DATA>
thread_local typename ObjectPoolTLS<DATA>::ChunkBlock* thread_local_chunk_ = nullptr;


/*
	ChunkBlock
*/
template <typename DATA>
ObjectPoolTLS<DATA>::ChunkBlock::ChunkBlock()
	: m_allocCount(eAllocCount)
	, m_freeCount(eAllocCount)
{
	initializeAlloc(eAllocCount);
}

template <typename DATA>
ObjectPoolTLS<DATA>::ChunkBlock::~ChunkBlock()
{
	const BlockNode* tempFreeNode = m_freeNode;
	while (tempFreeNode)
	{
		BlockNode const * const deleteNode	= tempFreeNode;
		tempFreeNode						= tempFreeNode->m_nextBlock;
		delete deleteNode;
	}
}

template <typename DATA>
void ObjectPoolTLS<DATA>::ChunkBlock::initializeAlloc(const int blockNum)
{
	BlockNode* const	newNode		= new BlockNode[blockNum];
	BlockNode*			freeNode	= nullptr;

	for (int i = 0; i < blockNum; i++)
	{
		BlockNode* const tempNode	= &newNode[i];
		tempNode->m_nextBlock		= freeNode;
		tempNode->m_chunk			= this;
		freeNode					= tempNode;
	}

	m_freeNode	= freeNode;
	m_top		= freeNode;
}



/*
	ObjectPoolTLS
*/
template <typename DATA>
ObjectPoolTLS<DATA>::ObjectPoolTLS()
	: m_freeCount(0)
{
}

template <typename DATA>
DATA* ObjectPoolTLS<DATA>::Alloc(void)
{
	// 블럭 하나를 할당받는다.
	if (nullptr == thread_local_chunk_)
	{
		thread_local_chunk_ = m_chunkBlockMemoryPool.Alloc();
		thread_local_chunk_->m_allocCount = eAllocCount;
	}

	typename ChunkBlock::BlockNode* const newNode	= thread_local_chunk_->m_freeNode;
	thread_local_chunk_->m_freeNode					= newNode->m_nextBlock;

	if (0 == --thread_local_chunk_->m_allocCount)
		thread_local_chunk_ = nullptr;

	return &newNode->m_data;
}

template <typename DATA>
bool ObjectPoolTLS<DATA>::Free(DATA* data)
{
	if (nullptr == data)
		return false;

	// 사용중이던 블럭을 해제한다.
	ChunkBlock* const chunk = reinterpret_cast<ChunkBlock::BlockNode*>(data)->m_chunk;
	if (nullptr == chunk)
		return false;

	if (0 == InterlockedDecrement(&chunk->m_freeCount))
	{
		chunk->m_freeCount	= eAllocCount;
		chunk->m_freeNode	= chunk->m_top;
		m_chunkBlockMemoryPool.Free(chunk);
	}

	return true;
}

template <typename DATA>
DWORD ObjectPoolTLS<DATA>::GetAllocCount(void)
{
	// 현재 확보 된 블럭 개수를 얻는다. (메모리풀 내부의 전체 개수)
	return m_chunkBlockMemoryPool.GetAllocCount();
}

template <typename DATA>
DWORD ObjectPoolTLS<DATA>::GetUseCount(void)
{
	// 현재 사용중인 블럭 개수를 얻는다.
	return m_chunkBlockMemoryPool.GetUseCount();
}