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
	IocpEvent(EventType type) : _eventType(type) { Initialize(); }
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
	ConnectEvent() : IocpEvent(EventType::CONNECT) {}
};

/*--------------------
	DisconnectEvent
----------------------*/
class DisconnectEvent : public IocpEvent
{
public:
	DisconnectEvent() :	IocpEvent(EventType::DISCONNECT) {}
};

/*----------------
	AcceptEvent
-----------------*/
class AcceptEvent : public IocpEvent
{
public:
	AcceptEvent() :	IocpEvent(EventType::ACCEPT) {}

public:
	SessionRef _session{nullptr};
};

/*----------------
	RecvEvent
-----------------*/
class RecvEvent : public IocpEvent
{
public:
	RecvEvent() : IocpEvent(EventType::RECV) {}
};

/*----------------
	SendEvent
-----------------*/
class SendEvent : public IocpEvent
{
public:
	SendEvent() : IocpEvent(EventType::SEND) {}

public:
	std::vector<SendBufferRef> _sendBuffers;
};