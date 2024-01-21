#include "pch.h"
#include "IocpEvent.h"

/*--------------
	IocpEvent
---------------*/

IocpEvent::IocpEvent(EventType type)
	: event_type_(type)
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
	:	IocpEvent(EventType::kConnect)
{
}

/*--------------------
	DisconnectEvent
----------------------*/

DisconnectEvent::DisconnectEvent()
	:	IocpEvent(EventType::kDisconnect)
{
}

/*----------------
	AcceptEvent
-----------------*/

AcceptEvent::AcceptEvent()
	:	IocpEvent(EventType::kAccept),
		session_(nullptr)
{
}

/*----------------
	RecvEvent
-----------------*/

RecvEvent::RecvEvent()
	:	IocpEvent(EventType::kRecv)
{
}

/*----------------
	SendEvent
-----------------*/
SendEvent::SendEvent()
	:	IocpEvent(EventType::kSend)
{
}