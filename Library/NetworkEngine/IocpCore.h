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

/*----------------
	BaseIocpService
-----------------*/
class BaseIocpService
{
public:
	virtual int		DoWork()							= 0;
	virtual int		EndWork()							= 0;
	virtual	bool	Register(IocpObjectRef iocp_object)	= 0;
	HANDLE			GetHandle() { return _iocpHandle; }

protected:
	HANDLE		_iocpHandle;
	DWORD		_currentThreadNum;

public:
	TaskRef		_ownerTask;
};

/*--------------
	IocpCore
---------------*/
class IocpCore : public BaseIocpService
{
public:
	static IocpCore _SIocpCore;

public:
	IocpCore();
	~IocpCore();

	virtual	bool	Register(IocpObjectRef iocpObject) override;

	virtual int		DoWork() override;
	virtual int		EndWork() override;
};

/*--------------
	EndlessLoopChecker
---------------*/
class EndlessLoopChecker : public BaseIocpService
{
public:
	static EndlessLoopChecker _SEndlessLoopChecker;

public:
	EndlessLoopChecker();
	~EndlessLoopChecker();

	virtual	bool	Register(IocpObjectRef iocpObject) override;

	virtual int		DoWork() override;
	virtual int		EndWork() override;
};