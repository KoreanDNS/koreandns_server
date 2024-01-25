#pragma once
#include <concurrent_queue.h>

#include "IocpCore.h"
#include "IocpEvent.h"
#include "NetworkAddress.h"
#include "../Common/Types.h"
#include "../Memory/StreamBuffer.h"

class Service;

/*--------------
	Session
---------------*/

class Session : public IocpObject
{
	friend class Accepter;
	friend class IocpCore;
	friend class Service;

public:
	Session();
	virtual ~Session();

								/* 외부에서 사용 */
	void						Send(SendBufferRef send_buffer);
	bool						Connect()										{ return RegisterConnect(); }
	void						Disconnect(const char* cause);

	std::shared_ptr<Service>	GetService()									{ return service_.lock(); }
	void						SetService(std::shared_ptr<Service> service)	{ service_ = service; }

								/* 정보 관련 */
	void						SetNetworkAddress(NetworkAddress address)		{ network_address_ = address; }
	NetworkAddress				GetAddress()									{ return network_address_; }
	SOCKET						GetSocket()										{ return socket_; }
	bool						IsConnected()									{ return connected_; }
	SessionRef					GetSessionRef()									{ return static_pointer_cast<Session>(shared_from_this()); }

protected:
								/* 컨텐츠 코드에서 재정의 */
	virtual void				OnConnected()									{ }
	virtual int32				OnRecv(BYTE* buffer, int32 len)					{ UNREFERENCED_PARAMETER(buffer); return len; }
	virtual void				OnSend(int32 len)								{ UNREFERENCED_PARAMETER(len); }
	virtual void				OnDisconnected()								{ }

private:
								/* 인터페이스 구현 */
	virtual HANDLE				GetHandle()														override { return reinterpret_cast<HANDLE>(socket_); }
	virtual void				Dispatch(class IocpEvent* iocp_event, int32 num_of_bytes = 0)	override;

								/* 전송 관련 */
	bool						RegisterConnect();
	bool						RegisterDisconnect();
	void						RegisterRecv();
	void						RegisterSend();

	void						ProcessConnect();
	void						ProcessDisconnect();
	void						ProcessRecv(int32 num_of_bytes);
	void						ProcessSend(int32 num_of_bytes);

	void						HandleError(int32 error_code);

private:
	using SendQueue = Concurrency::concurrent_queue<SendBufferRef>;

	std::weak_ptr<Service>	service_;
	SOCKET					socket_;
	NetworkAddress			network_address_;
	std::atomic<bool>		connected_;

							/* 수신 관련 */
	StreamBuffer			_recvBuffer;

							/* 송신 관련 */
	SendQueue				send_queue_;
	ULONG					send_registered_;

							/* IocpEvent 재사용 */
	ConnectEvent			connect_event_;
	DisconnectEvent			disconnect_event_;
	RecvEvent				recv_event_;
	SendEvent				send_event_;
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
	virtual int32		OnRecvPacket(BYTE* buffer, int32 len)	= 0;
};