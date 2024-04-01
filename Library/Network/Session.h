#pragma once
#include <concurrent_queue.h>

#include "IocpCore.h"
#include "IocpEvent.h"
#include "NetworkAddress.h"
#include "../Common/Types.h"
#include "RecvBuffer.h"

class Service;

/*--------------
	Session
---------------*/
class Session : public IocpObject
{
	friend class Accepter;
	friend class IocpCore;
	friend class Service;

	enum
	{
		BUFFER_SIZE = 0x10000, // 64KB
	};

public:
	Session();
	virtual ~Session();

								/* 외부에서 사용 */
	void						Send(SendBufferRef sendBuffer);
	bool						Connect()										{ return RegisterConnect(); }
	void						Disconnect(const char* cause);

	std::shared_ptr<Service>	GetService()									{ return _service.lock(); }
	void						SetService(std::shared_ptr<Service> service)	{ _service = service; }

								/* 정보 관련 */
	void						SetNetworkAddress(NetworkAddress address)		{ _networkAddress = address; }
	NetworkAddress				GetAddress()									{ return _networkAddress; }
	SOCKET						GetSocket()										{ return _socket; }
	bool						IsConnected()									{ return _connected; }
	SessionRef					GetSessionRef()									{ return static_pointer_cast<Session>(shared_from_this()); }

protected:
								/* 컨텐츠 코드에서 재정의 */
	virtual void				OnConnected()									{ }
	virtual int32				OnRecv(BYTE* buffer, int32 len)					{ UNREFERENCED_PARAMETER(buffer); return len; }
	virtual void				OnSend(int32 len)								{ UNREFERENCED_PARAMETER(len); }
	virtual void				OnDisconnected()								{ }

private:
								/* 인터페이스 구현 */
	virtual HANDLE				GetHandle()													override { return reinterpret_cast<HANDLE>(_socket); }
	virtual void				Dispatch(class IocpEvent* iocpEvent, int32 numOfBytes = 0)	override;

								/* 전송 관련 */
	bool						RegisterConnect();
	bool						RegisterDisconnect();
	void						RegisterRecv();
	void						RegisterSend();

	void						ProcessConnect();
	void						ProcessDisconnect();
	void						ProcessRecv(int32 numOfBytes);
	void						ProcessSend(int32 numOfBytes);

	void						HandleError(int32 errorCode);

private:
	using SendQueue = Concurrency::concurrent_queue<SendBufferRef>;

	std::weak_ptr<Service>	_service;
	SOCKET					_socket;
	NetworkAddress			_networkAddress;
	std::atomic<bool>		_connected;

							/* 수신 관련 */
	RecvBuffer				_recvBuffer{BUFFER_SIZE};

							/* 송신 관련 */
	SendQueue				_sendQueue;
	ULONG					_sendRegistered;

							/* IocpEvent 재사용 */
	ConnectEvent			_connectEvent;
	DisconnectEvent			_disconnectEvent;
	RecvEvent				_recvEvent;
	SendEvent				_sendEvent;
};

/*-----------------
	PacketSession
------------------*/
struct PacketHeader
{
	uint16 size;
	uint16 id; // 프로토콜 ID (ex. 1=로그인, 2=이동 요청)
};

class PacketSession : public Session
{
public:
	PacketSession();
	virtual ~PacketSession();

	PacketSessionRef	GetPacketSessionRef() { return std::static_pointer_cast<PacketSession>( shared_from_this()); }

protected:
	virtual int32		OnRecv(BYTE* buffer, int32 len)			final;
	virtual void		OnRecvPacket(BYTE* buffer, int32 len)	= 0;
};