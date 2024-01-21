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
	Accepter();
	~Accepter();

public:
	/* 외부에서 사용 */
	bool			StartAccept(ServerServiceRef service);
	void			CloseSocket()			{ SocketUtils::Close(socket_); }

public:
	/* 인터페이스 구현 */
	virtual HANDLE	GetHandle() override	{ return reinterpret_cast<HANDLE>(socket_); }
	virtual void	Dispatch(class IocpEvent* iocp_event, int32 num_of_bytes = 0) override;

private:
	/* 수신 관련 */
	void			RegisterAccept(AcceptEvent* accept_event);
	void			ProcessAccept(AcceptEvent* accept_event);

protected:
	SOCKET						socket_;
	std::vector<AcceptEvent*>	accept_events_;
	ServerServiceRef			service_;
};

