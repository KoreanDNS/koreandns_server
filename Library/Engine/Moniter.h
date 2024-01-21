#pragma once

class Moniter
{
public:
	Moniter()			= default;
	virtual	~Moniter()	= default;

	void IncrementAccept();
	LONG IncrementRecvPacketTPS();
	LONG IncrementSendPacketTPS();
	LONG GetAcceptNow();
	LONG DecrementAcceptNow();

private:
	LONG	m_AcceptTPS = 0;
	UINT64	m_AcceptTotal = 0;
	LONG	m_AcceptNow = 0;
	LONG	m_RecvPacketTPS = 0;
	LONG	m_SendPacketTPS = 0;
};