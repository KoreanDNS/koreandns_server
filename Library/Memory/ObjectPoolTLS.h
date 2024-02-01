#pragma once
#include "ObjectPool.h"

template <typename Type>
class ObjectPoolTLS
{
	enum
	{
		ALLOC_COUNT = 200
	};

	class ChunkBlock
	{
		friend ObjectPoolTLS;

		struct BlockNode
		{
			Type		data;
			BlockNode*	nextBlock;
			ChunkBlock* chunk;
		};

	public:
		template <typename... Args>
		ChunkBlock(Args&&... args);
		~ChunkBlock();

	private:
		BlockNode*	_top;
		BlockNode*	_freeNode;
		LONG		_allocCount;
		LONG		_freeCount;
	};

public:
	ObjectPoolTLS();
	virtual	~ObjectPoolTLS() = default;

	template <typename... Args>
	Type*	Allocate(Args&&... args);	//pop 행위
	bool	Free(Type* data);			//push

	DWORD	GetCapacityCount();
	DWORD	GetReservationCount();
	DWORD	GetUsageCount();

private:
	ObjectPool<ChunkBlock>	_chunkBlockMemoryPool;
};

/*
	ChunkBlock
*/
template <typename DATA> template <typename... Args>
ObjectPoolTLS<DATA>::ChunkBlock::ChunkBlock(Args&&... args)
	: _allocCount(ALLOC_COUNT)
	, _freeCount(ALLOC_COUNT)
{
	BlockNode* 	newNode		= new BlockNode[ALLOC_COUNT](args);
	BlockNode*	freeNode	= nullptr;

	for (int i = 0; i < ALLOC_COUNT; i++)
	{
		BlockNode* tempNode	= &newNode[i];
		tempNode->nextBlock	= freeNode;
		tempNode->chunk		= this;
		freeNode			= tempNode;
	}

	_freeNode	= freeNode;
	_top		= freeNode;
}

template <typename DATA>
ObjectPoolTLS<DATA>::ChunkBlock::~ChunkBlock()
{
	BlockNode* tempFreeNode = _freeNode;
	while (tempFreeNode)
	{
		BlockNode* deleteNode	= tempFreeNode;
		tempFreeNode			= tempFreeNode->nextBlock;
		delete deleteNode;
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
thread_local typename ObjectPoolTLS<DATA>::ChunkBlock* LChunk = nullptr;

template <typename DATA> template<typename... Args>
DATA* ObjectPoolTLS<DATA>::Allocate(Args&&... args)
{
	// 블럭 하나를 할당받는다.
	if (nullptr == LChunk<DATA>)
	{
		LChunk<DATA> = _chunkBlockMemoryPool.Allocate(args);
		LChunk<DATA>->_allocCount = ALLOC_COUNT;
	}

	typename ChunkBlock::BlockNode* newNode	= LChunk<DATA>->_freeNode;
	LChunk<DATA>->_freeNode					= newNode->nextBlock;

	if (0 == --LChunk<DATA>->_allocCount)
		LChunk<DATA> = nullptr;

	return &newNode->data;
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

	if (0 == InterlockedDecrement(&chunk->_freeCount))
	{
		chunk->_freeCount	= ALLOC_COUNT;
		chunk->_freeNode	= chunk->_top;
		_chunkBlockMemoryPool.Free(chunk);
	}

	return true;
}

template <typename DATA>
DWORD ObjectPoolTLS<DATA>::GetCapacityCount()
{
	return _chunkBlockMemoryPool.GetCapacityCount();
}

template <typename DATA>
DWORD ObjectPoolTLS<DATA>::GetReservationCount()
{
	return _chunkBlockMemoryPool.GetReservationCount();
}

template <typename DATA>
DWORD ObjectPoolTLS<DATA>::GetUsageCount()
{
	return _chunkBlockMemoryPool.GetUsageCount();
}