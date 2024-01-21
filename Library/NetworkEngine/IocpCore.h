#pragma once

/*----------------
	IocpObject
-----------------*/

class IocpObject : public std::enable_shared_from_this<IocpObject>
{
public:
	virtual HANDLE	GetHandle()														= 0;
	virtual void	Dispatch(class IocpEvent* iocp_event, int32 num_of_bytes = 0)	= 0;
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
	HANDLE			GetHandle() { return iocp_handle_; }

protected:
	HANDLE		iocp_handle_;
	DWORD		current_thread_num_;

public:
	TaskRef		owner_task_;
};

/*--------------
	IocpCore
---------------*/
class IocpCore : public BaseIocpService
{
public:
	static IocpCore s_iocp_core_;

public:
	IocpCore();
	~IocpCore();

	virtual	bool	Register(IocpObjectRef iocp_object) override;

	virtual int		DoWork() override;
	virtual int		EndWork() override;
};

/*--------------
	EndlessLoopChecker
---------------*/
class EndlessLoopChecker : public BaseIocpService
{
public:
	static EndlessLoopChecker s_endless_loop_checker_;

public:
	EndlessLoopChecker();
	~EndlessLoopChecker();

	virtual	bool	Register(IocpObjectRef iocp_object) override;

	virtual int		DoWork() override;
	virtual int		EndWork() override;
};