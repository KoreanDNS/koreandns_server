/*---------------------------------------------------------------

procademy MemoryPool.

메모리 풀 클래스.
특정 데이타(구조체,클래스,변수)를 일정량 할당 후 나눠쓴다.

- 사용법.

procademy::CMemoryPool<DATA> MemPool(300, FALSE);
DATA *pData = MemPool.Alloc();

pData 사용

MemPool.Free(pData);


----------------------------------------------------------------*/
#pragma once

#include <assert.h>
#include <new.h>
#include <stdlib.h>

namespace KoreanDNS
{
  template <class DATA>
  class CMemoryPool
  {
  public:

    //////////////////////////////////////////////////////////////////////////
    // 생성자, 파괴자.
    //
    // Parameters:	(int) 최대 블럭 개수.
    //				(bool) 생성자 호출 여부.
    // Return:
    //////////////////////////////////////////////////////////////////////////
    CMemoryPool(int iBlockNum, bool bPlacementNew = false)
    {
      InitializeSRWLock(&m_sl);
      InitializeSRWLock(&m_slAlloc);

      m_stpFreeNode = NULL;
      m_iUseCount = 0;
      m_iAllocCount = 0;
      m_bPlacementNew = bPlacementNew;
      m_bFixedAlloc = false;

      if (!iBlockNum)
        return;

      InitAlloc(iBlockNum);

      m_iAllocCount = iBlockNum;
      m_bFixedAlloc = true;
    }

    virtual	~CMemoryPool()
    {
      st_BLOCK_NODE* TempFreeNode = m_stpFreeNode;
      while (NULL != TempFreeNode)
      {
        st_BLOCK_NODE* stpDeleteNode = TempFreeNode;
        TempFreeNode = TempFreeNode->m_stpNextBlock;
        delete stpDeleteNode;
      }
    }

    //////////////////////////////////////////////////////////////////////////
    // 블럭 하나를 할당받는다.
    //
    // Parameters: 없음.
    // Return: (DATA *) 데이타 블럭 포인터.
    //////////////////////////////////////////////////////////////////////////
    DATA* Alloc(void)
    {
      st_BLOCK_NODE* NewNode = NULL;

      //락 설정..
      AcquireSRWLockExclusive(&m_sl);

      if (NULL == m_stpFreeNode)
      {
        if (m_bFixedAlloc && m_iAllocCount <= m_iUseCount) // 고정이 아닐 경우를 위해서..(처음에 할당 받으면 AllocCount : 1 / UseCount : 1 일때 또 Alloc을 받으면 조건에서 NULL이 떨어짐..)
          return NULL;                                     // 그래서 고정이 아닐 경우 NULL이 안 떨어지게 하기 위해서 플래그를 두었음..

        NewNode = new st_BLOCK_NODE;
        InterlockedIncrement((unsigned long*)&m_iAllocCount);
      }
      else
      {
        NewNode = m_stpFreeNode;

        if (m_bPlacementNew) NewNode = new(NewNode) st_BLOCK_NODE;
        else                 NewNode->m_iCode = e_CODE_VALUE;

        m_stpFreeNode = m_stpFreeNode->m_stpNextBlock;
      }

      ReleaseSRWLockExclusive(&m_sl);
      InterlockedIncrement((unsigned long*)&m_iUseCount);

      return &NewNode->m_Data;
    }

    //////////////////////////////////////////////////////////////////////////
    // 사용중이던 블럭을 해제한다.
    //
    // Parameters: (DATA *) 블럭 포인터.
    // Return: (BOOL) TRUE, FALSE.
    //////////////////////////////////////////////////////////////////////////
    bool Free(DATA *pData)
    {
      st_BLOCK_NODE* TempNode = ((st_BLOCK_NODE*)pData);
      if (NULL == TempNode || e_CODE_VALUE != TempNode->m_iCode)
        return false;

      TempNode->m_iCode = 0;

      //쓰레드 동기화를 맞춰줘야 한다..
      AcquireSRWLockExclusive(&m_sl);

      TempNode->m_stpNextBlock = m_stpFreeNode;
      m_stpFreeNode = TempNode;

      ReleaseSRWLockExclusive(&m_sl);

      InterlockedDecrement((unsigned long*)&m_iUseCount);

      return true;
    }


    //////////////////////////////////////////////////////////////////////////
    // 현재 확보 된 블럭 개수를 얻는다. (메모리풀 내부의 전체 개수)
    //
    // Parameters: 없음.
    // Return: (int) 메모리 풀 내부 전체 개수
    //////////////////////////////////////////////////////////////////////////
    int	GetAllocCount(void) { return m_iAllocCount; }

    //////////////////////////////////////////////////////////////////////////
    // 현재 사용중인 블럭 개수를 얻는다.
    //
    // Parameters: 없음.
    // Return: (int) 사용중인 블럭 개수.
    //////////////////////////////////////////////////////////////////////////
    int		GetUseCount(void) { return m_iUseCount; }

  private:

    enum e_CODE { e_CODE_VALUE = 0x2f4f6f8f };

    /* **************************************************************** */
    // 각 블럭 앞에 사용될 노드 구조체.
    /* **************************************************************** */
    struct st_BLOCK_NODE
    {
      st_BLOCK_NODE()
      {
        m_stpNextBlock = NULL;
        m_iCode = e_CODE_VALUE;
      }

      DATA m_Data;
      int m_iCode;
      st_BLOCK_NODE* m_stpNextBlock;
    };

    void InitAlloc(int iBlockNum)
    {
      st_BLOCK_NODE* NewNode = NULL;
      NewNode = (st_BLOCK_NODE*)malloc(sizeof(st_BLOCK_NODE) * iBlockNum);

      for (int i = 0; i < iBlockNum; i++)
      {
        st_BLOCK_NODE* TempNode = &NewNode[i];
        TempNode->m_iCode = e_CODE_VALUE;
        TempNode->m_stpNextBlock = m_stpFreeNode;
        m_stpFreeNode = TempNode;
      }
    }

  private:
    st_BLOCK_NODE* m_stpFreeNode;
    int m_iAllocCount;
    int m_iUseCount;
    bool m_bPlacementNew;
    bool m_bFixedAlloc;

    //락
    SRWLOCK m_sl;
    SRWLOCK m_slAlloc;
  };
}