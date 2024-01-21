#pragma once

#include <malloc.h>
#include "ObjectPool.h"
//#include "MemoryPool_mail-LockFreePrevious.h"

template <typename T>
class ListStackLF
{
public:
  explicit ListStackLF()
  {
    _stpTop = (stTOP*) _aligned_malloc(sizeof(stTOP), 16);
    _stpTop->_Top = nullptr;
    _stpTop->_Count = 0;
  }

  ~ListStackLF()
  {
    _aligned_free(_stpTop);
  }

  bool push(T InData)
  {
    stNODE* pNewNode	= _objectPool.Alloc();
    pNewNode->_Data		= InData;

    stTOP* stpTop = _stpTop;
    stTOP TempTop;
    bool bAuthorityAcquireTry = false;

    do
    {
      TempTop._Top = stpTop->_Top;
      TempTop._Count = stpTop->_Count;
      pNewNode->_NextNode = TempTop._Top;

      if (bAuthorityAcquireTry)
      {
        for (int i = 0; i<1024; i++)
          YieldProcessor();
      }
      bAuthorityAcquireTry = true;
    } while (!InterlockedCompareExchange128((LONG64*)stpTop, (LONG64)TempTop._Count + 1, (LONG64)pNewNode, (LONG64*)&TempTop));

    return true;
  }

  bool pop(T* OutData)
  {
    stTOP* stpTop = _stpTop;
    stTOP TempTop;
    stNODE* Top;
    bool bAuthorityAcquireTry = false;

    do
    {
      TempTop._Top = stpTop->_Top;
      Top = TempTop._Top;
      TempTop._Count = stpTop->_Count;
      if (NULL == Top)
        continue;

      if (bAuthorityAcquireTry)
      {
        for (int i = 0; i<1024; i++)
          YieldProcessor();
      }
      bAuthorityAcquireTry = true;
    } while (!InterlockedCompareExchange128((LONG64*)stpTop, (LONG64)TempTop._Count + 1, (LONG64)Top->_NextNode, (LONG64*)&TempTop));

    *OutData = Top->_Data;
    _objectPool.Free(Top);

    return true;
  }

  bool Empty()
  {
    return NULL == _stpTop->_Top ? true:false;
  }

private:
  struct stNODE
  {
    T _Data;
    stNODE* _NextNode;
  };

  struct stTOP
  {
    stNODE* _Top;
    LONG64 _Count;
  };

private:
  stTOP* _stpTop;
  ObjectPool<stNODE> _objectPool;
};