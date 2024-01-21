#pragma once
#include "ObjectPool.h"

template <typename Type>
class ObjectPoolTLS
{
	enum
	{
		kAllocCount = 200
	};

	class ChunkBlock
	{
		friend ObjectPoolTLS;

		struct BlockNode
		{
			Type		data;
			BlockNode*	next_block;
			ChunkBlock* chunk;
		};

	public:
		ChunkBlock();
		~ChunkBlock();

	private:
		BlockNode*	top_;
		BlockNode*	free_node_;
		LONG		alloc_count_;
		LONG		free_count_;
	};

public:
	ObjectPoolTLS();
	virtual	~ObjectPoolTLS() = default;

	Type*	Allocate();			//pop 행위
	bool	Free(Type* data);	//push

	DWORD	GetCapacityCount();
	DWORD	GetReservationCount();
	DWORD	GetUsageCount();

private:
	ObjectPool<ChunkBlock>	chunk_block_memory_pool_;
};

/*
	ChunkBlock
*/
template <typename DATA>
ObjectPoolTLS<DATA>::ChunkBlock::ChunkBlock()
	: alloc_count_(kAllocCount)
	, free_count_(kAllocCount)
{
	BlockNode* 	new_node	= new BlockNode[kAllocCount];
	BlockNode*	free_node	= nullptr;

	for (int i = 0; i < kAllocCount; i++)
	{
		BlockNode* temp_node	= &new_node[i];
		temp_node->next_block	= free_node;
		temp_node->chunk		= this;
		free_node				= temp_node;
	}

	free_node_	= free_node;
	top_		= free_node;
}

template <typename DATA>
ObjectPoolTLS<DATA>::ChunkBlock::~ChunkBlock()
{
	BlockNode* temp_free_node = free_node_;
	while (temp_free_node)
	{
		BlockNode* delete_node	= temp_free_node;
		temp_free_node			= temp_free_node->next_block;
		delete delete_node;
	}
}

/*
	ObjectPoolTLS
*/
template <typename DATA>
ObjectPoolTLS<DATA>::ObjectPoolTLS()
{
}

template <typename DATA>
thread_local typename ObjectPoolTLS<DATA>::ChunkBlock* g_thread_local_chunk = nullptr;

template <typename DATA>
DATA* ObjectPoolTLS<DATA>::Allocate(void)
{
	// 블럭 하나를 할당받는다.
	if (nullptr == g_thread_local_chunk<DATA>)
	{
		g_thread_local_chunk<DATA> = chunk_block_memory_pool_.Allocate();
		g_thread_local_chunk<DATA>->alloc_count_ = kAllocCount;
	}

	typename ChunkBlock::BlockNode* new_node	= g_thread_local_chunk<DATA>->free_node_;
	g_thread_local_chunk<DATA>->free_node_		= new_node->next_block;

	if (0 == --g_thread_local_chunk<DATA>->alloc_count_)
		g_thread_local_chunk<DATA> = nullptr;

	return &new_node->data;
}

template <typename DATA>
bool ObjectPoolTLS<DATA>::Free(DATA* data)
{
	if (nullptr == data)
		return false;

	// 사용중이던 블럭을 해제한다.
	ChunkBlock* chunk = reinterpret_cast<ChunkBlock::BlockNode*>(data)->chunk;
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
DWORD ObjectPoolTLS<DATA>::GetCapacityCount()
{
	return chunk_block_memory_pool_.GetCapacityCount();
}

template <typename DATA>
DWORD ObjectPoolTLS<DATA>::GetReservationCount()
{
	return chunk_block_memory_pool_.GetReservationCount();
}

template <typename DATA>
DWORD ObjectPoolTLS<DATA>::GetUsageCount()
{
	return chunk_block_memory_pool_.GetUsageCount();
}