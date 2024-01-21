#pragma once

class Session;

enum class EventType : uint8
{
	kConnect, // ServiceType::Client만 사용됨
	kDisconnect,
	kAccept,
	kRecv,
	kSend
};

/*--------------
	IocpEvent
---------------*/

class IocpEvent : public OVERLAPPED
{
public:
	IocpEvent(EventType type);

	void Initialize();

public:
	EventType		event_type_;
	IocpObjectRef	owner_;
};

/*----------------
	ConnectEvent
-----------------*/

class ConnectEvent : public IocpEvent
{
public:
	ConnectEvent();
};

/*--------------------
	DisconnectEvent
----------------------*/

class DisconnectEvent : public IocpEvent
{
public:
	DisconnectEvent();
};

/*----------------
	AcceptEvent
-----------------*/

class AcceptEvent : public IocpEvent
{
public:
	AcceptEvent();

public:
	SessionRef	session_;
};

/*----------------
	RecvEvent
-----------------*/

class RecvEvent : public IocpEvent
{
public:
	RecvEvent();
};

/*----------------
	SendEvent
-----------------*/

class SendEvent : public IocpEvent
{
public:
	SendEvent();

public:
#pragma TODO("여기 나중에 확인 필요")
	std::vector<SendBufferRef> send_buffers_;
};