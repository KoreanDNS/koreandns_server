#pragma once

#include "IocpCore.h"
#include "SocketUtils.h"
#include <vector>

class AcceptEvent;
class ServerService;

/*--------------
	Accepter
---------------*/
class Accepter : public IocpObject
{
public:
	Accepter(ServerServiceRef& service);
	~Accepter();

public:
	/* 외부에서 사용 */
	bool			StartAccept();
	void			CloseSocket()			{ SocketUtils::Close(_socket); }

public:
	/* 인터페이스 구현 */
	virtual HANDLE	GetHandle() override	{ return reinterpret_cast<HANDLE>(_socket); }
	virtual void	Dispatch(class IocpEvent* iocpEvent, int32 numOfBytes = 0) override;

private:
	/* 수신 관련 */
	void			RegisterAccept(AcceptEvent* acceptEvent);
	void			ProcessAccept(AcceptEvent* acceptEvent);

protected:
	SOCKET							_socket;
	std::vector<AcceptEvent*>		_acceptEvents;
	ServerServiceRef&				_service;
};