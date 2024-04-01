#include "pch.h"
#include "IocpEvent.h"

/*--------------
	IocpEvent
---------------*/
void IocpEvent::Initialize()
{
	OVERLAPPED::hEvent			= 0;
	OVERLAPPED::Internal		= 0;
	OVERLAPPED::InternalHigh	= 0;
	OVERLAPPED::Offset			= 0;
	OVERLAPPED::OffsetHigh		= 0;
}