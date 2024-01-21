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
	enum { kAllocCount = 200 };

	class ChunkBlock
	{
		friend ObjectPoolTLS;

		struct BlockNode
		{
			DATA		data_;
			BlockNode*	next_block_;
			ChunkBlock* chunk_;
		};

	public:
		ChunkBlock();
		~ChunkBlock();

	private:
		void initializeAlloc(const int blockNum);

	private:
		BlockNode*	top_;
		BlockNode*	free_node_;
		LONG		alloc_count_;
		LONG		free_count_;
	};

public:
	ObjectPoolTLS();
	virtual	~ObjectPoolTLS() = default;

	DATA*	Alloc(void);		//pop 행위
	bool	Free(DATA* data);	//push

	DWORD	GetAllocCount(void);
	DWORD	GetUseCount(void);

private:
	ObjectPool<ChunkBlock>	chunk_block_memory_pool_;
	DWORD					free_count_;
};

/*
	ChunkBlock
*/
template <typename DATA>
ObjectPoolTLS<DATA>::ChunkBlock::ChunkBlock()
	: alloc_count_(kAllocCount)
	, free_count_(kAllocCount)
{
	initializeAlloc(kAllocCount);
}

template <typename DATA>
ObjectPoolTLS<DATA>::ChunkBlock::~ChunkBlock()
{
	const BlockNode* temp_free_node = free_node_;
	while (temp_free_node)
	{
		BlockNode const * const delete_node	= temp_free_node;
		temp_free_node						= temp_free_node->next_block_;
		delete delete_node;
	}
}

template <typename DATA>
void ObjectPoolTLS<DATA>::ChunkBlock::initializeAlloc(const int blockNum)
{
	BlockNode* const	new_node	= new BlockNode[blockNum];
	BlockNode*			free_node	= nullptr;

	for (int i = 0; i < blockNum; i++)
	{
		BlockNode* const temp_node	= &new_node[i];
		temp_node->next_block_		= free_node;
		temp_node->chunk_			= this;
		free_node					= temp_node;
	}

	free_node_	= free_node;
	top_		= free_node;
}



/*
	ObjectPoolTLS
*/
template <typename DATA>
ObjectPoolTLS<DATA>::ObjectPoolTLS()
	: free_count_(0)
{
}

template <typename DATA>
thread_local typename ObjectPoolTLS<DATA>::ChunkBlock* g_thread_local_chunk = nullptr;

template <typename DATA>
DATA* ObjectPoolTLS<DATA>::Alloc(void)
{
	// 블럭 하나를 할당받는다.
	if (nullptr == g_thread_local_chunk<DATA>)
	{
		g_thread_local_chunk<DATA> = chunk_block_memory_pool_.Alloc();
		g_thread_local_chunk<DATA>->alloc_count_ = kAllocCount;
	}

	typename ChunkBlock::BlockNode* const new_node	= g_thread_local_chunk<DATA>->free_node_;
	g_thread_local_chunk<DATA>->free_node_			= new_node->next_block_;

	if (0 == --g_thread_local_chunk<DATA>->alloc_count_)
		g_thread_local_chunk<DATA> = nullptr;

	return &new_node->data_;
}

template <typename DATA>
bool ObjectPoolTLS<DATA>::Free(DATA* data)
{
	if (nullptr == data)
		return false;

	// 사용중이던 블럭을 해제한다.
	ChunkBlock* const chunk = reinterpret_cast<ChunkBlock::BlockNode*>(data)->chunk_;
	if (nullptr == chunk)
		return false;

	if (0 == InterlockedDecrement(&chunk->free_count_))
	{
		chunk->free_count_	= kAllocCount;
		chunk->free_node_	= chunk->top_;
		chunk_block_memory_pool_.Free(chunk);
	}

	return true;
}

template <typename DATA>
DWORD ObjectPoolTLS<DATA>::GetAllocCount(void)
{
	// 현재 확보 된 블럭 개수를 얻는다. (메모리풀 내부의 전체 개수)
	return chunk_block_memory_pool_.GetAllocCount();
}

template <typename DATA>
DWORD ObjectPoolTLS<DATA>::GetUseCount(void)
{
	// 현재 사용중인 블럭 개수를 얻는다.
	return chunk_block_memory_pool_.GetUseCount();
}