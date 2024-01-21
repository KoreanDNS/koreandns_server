#include "stdafx.h"

#include <Windows.h>
#include "Moniter.h"

void Moniter::IncrementAccept()
{
	InterlockedIncrement(&m_AcceptTPS);
	InterlockedIncrement(&m_AcceptTotal);
	InterlockedIncrement(&m_AcceptNow);
}

LONG Moniter::IncrementRecvPacketTPS()
{
	return InterlockedIncrement(&m_RecvPacketTPS);
}

LONG Moniter::IncrementSendPacketTPS()
{
	return InterlockedIncrement(&m_SendPacketTPS);
}

LONG Moniter::GetAcceptNow()
{
	return m_AcceptNow;
}

LONG Moniter::DecrementAcceptNow()
{
	return InterlockedDecrement(&m_AcceptNow);
}
