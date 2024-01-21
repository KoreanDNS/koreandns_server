#pragma once

#include <winsock2.h>

class Task;

class ServiceObject
{
public:
	virtual int		DoWork()	abstract;
	virtual int		EndWork()	abstract;
	virtual bool	RegisterHandle(HANDLE handle, ULONG_PTR completion_key) abstract;

protected:
	HANDLE	iocp_handle_;
	DWORD	current_thread_num_;

public:
	Task*	owner_task_;
};

class ProactorIOCP : public ServiceObject
{
public:
	static ProactorIOCP proactor_iocp_;

public:
	ProactorIOCP();

	virtual int		DoWork() override;
	virtual int		EndWork() override;
	virtual bool	RegisterHandle(HANDLE handle, ULONG_PTR completion_key) override;
};