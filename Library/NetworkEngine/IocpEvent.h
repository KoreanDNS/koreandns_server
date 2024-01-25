#pragma once

class Session;

enum class EventType : uint8
{
	CONNECT, // ServiceType::Client만 사용됨
	DISCONNECT,
	ACCEPT,
	RECV,
	SEND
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
	EventType		_eventType;
	IocpObjectRef	_owner;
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
	SessionRef	_session;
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
	std::vector<SendBufferRef> _sendBuffers;
};