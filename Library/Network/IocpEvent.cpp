#include "pch.h"
#include "IocpEvent.h"

/*--------------
	IocpEvent
---------------*/

IocpEvent::IocpEvent(EventType type)
	: _eventType(type)
{
	Initialize();
}

void IocpEvent::Initialize()
{
	OVERLAPPED::hEvent			= 0;
	OVERLAPPED::Internal		= 0;
	OVERLAPPED::InternalHigh	= 0;
	OVERLAPPED::Offset			= 0;
	OVERLAPPED::OffsetHigh		= 0;
}

/*----------------
	ConnectEvent
-----------------*/

ConnectEvent::ConnectEvent()
	:	IocpEvent(EventType::CONNECT)
{
}

/*--------------------
	DisconnectEvent
----------------------*/

DisconnectEvent::DisconnectEvent()
	:	IocpEvent(EventType::DISCONNECT)
{
}

/*----------------
	AcceptEvent
-----------------*/

AcceptEvent::AcceptEvent()
	:	IocpEvent(EventType::ACCEPT),
		_session(nullptr)
{
}

/*----------------
	RecvEvent
-----------------*/

RecvEvent::RecvEvent()
	:	IocpEvent(EventType::RECV)
{
}

/*----------------
	SendEvent
-----------------*/
SendEvent::SendEvent()
	:	IocpEvent(EventType::SEND)
{
}