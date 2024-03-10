#pragma once

/*----------------
	IocpObject
-----------------*/
class IocpObject : public std::enable_shared_from_this<IocpObject>
{
public:
	virtual HANDLE	GetHandle()													= 0;
	virtual void	Dispatch(class IocpEvent* iocpEvent, int32 numOfBytes = 0)	= 0;
};

/*--------------
	IocpCore
---------------*/
class IocpCore
{
public:
	IocpCore();
	~IocpCore();

	HANDLE	GetHandle() { return _iocpHandle; }

	bool	Register(IocpObjectRef iocpObject);
	bool	Dispatch(uint32 timeoutMilliseconds = INFINITE);

private:
	HANDLE	_iocpHandle;
};

#ifdef ADD_LOGGING_SYSTEM_V1
/*-------------------------
	MainThreadLoopIocpCore
--------------------------*/
#pragma TODO("CoreGlobal은 싱글톤이니.. 거기에 넣을지 고민은 해보자..")
class MainThreadLoopIocpCore : public IocpCore
{
	MAKE_SINGLETON(MainThreadLoopIocpCore)

private:
	void Constructor() {}
	void Destructor() {}
};
#endif // ADD_LOGGING_SYSTEM_V1