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
#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	Accepter(ServerServiceRef& service);
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
	Accepter();
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
	~Accepter();

public:
	/* 외부에서 사용 */
#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	bool			StartAccept();
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
	bool			StartAccept(ServerServiceRef service);
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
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
	SOCKET							_socket{INVALID_SOCKET};
	std::vector<AcceptEvent*>		_acceptEvents;
#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	std::weak_ptr<ServerService>	_service;
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
	ServerServiceRef				_service;
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
};