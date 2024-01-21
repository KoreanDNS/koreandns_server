#pragma once

template <typename T>
class ArrayStack
{
public:
  explicit ArrayStack()
  {
    Init(100);
  }

  explicit ArrayStack(int iStackSize)
  {
    Init(iStackSize);
  }

  ~ArrayStack()
  {
    delete[] _pData;
  }

  bool IsEmpty() { return _iTop == 0 ? true : false; }
  int getSize() { return _iTop; }

  bool push(T InData)
  {
    //넣을 수 있는 공간이 있는지 확인
    if (_iMaxSize <= _iTop)
      return false;

    //*(_pData+ _iTop) = InData;
    _pData[_iTop] = InData;
    _iTop++;
    return true;
  }

  bool pop(T* OutData)
  {
    //데이터가 없으면 뺄 수 없다.
    if (_iTop <= 0)
      return false;

    _iTop--;
    //*OutData = *(_pData+_iTop);
    *OutData = _pData[_iTop];

    return true;
  }

  bool Peek(T* OutData)
  {
    if (_iTop <= 0)
      return false;

    *OutData = _pData[_iTop - 1];

    return true;
  }

  void Lock()
  {
    AcquireSRWLockExclusive(&_StackSRWLock);
  }

  void UnLock()
  {
    ReleaseSRWLockExclusive(&_StackSRWLock);
  }

//private:
  void Init(int iStackSize)
  {
    //InitializeSRWLock(&_StackSRWLock);
    _pData = new T[iStackSize];
    _iTop = 0;
    _iMaxSize = iStackSize;
  }

private:
  T* _pData;
  int _iTop;
  int _iMaxSize;
  //락 변수
  SRWLOCK _StackSRWLock;
};