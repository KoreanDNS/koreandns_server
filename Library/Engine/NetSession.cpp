#include "stdafx.h"

#include <WinSock2.h>
#include "NetSession.h"
#include "SystemLog.h"

NetSession::NetSession()
{
	io_count_			= 0;
	mode_				= kModeNone;
	logout_flag_		= false;
	auth_to_game_flag_	= false;
	send_flag_			= false;
}

NetSession::~NetSession()
{
}

void NetSession::Clear()
{
	Packet* packet;
	while (send_queue_.Dequeue(&packet))
		Packet::Free(packet);

	if (send_flag_)
		return;

	closesocket(socket_);
	mode_				= kModeNone;
	logout_flag_		= false;
	auth_to_game_flag_	= false;

	while (send_save_stack_.pop(&packet))
		Packet::Free(packet);

	while (recv_complete_packet_queue_.Dequeue(reinterpret_cast<char*>(&packet), sizeof(char*)))
		Packet::Free(packet);

	recv_queue_.ResetReadAndWritePos();
}

void NetSession::Disconnect()
{
	logout_flag_		= true;
	cancel_Io_ex_flag_	= true;
	CancelIoEx(reinterpret_cast<HANDLE>(socket_), nullptr);
	shutdown(socket_, SD_BOTH);
}

void NetSession::SendPacket(Packet* packet)
{
	if (cancel_Io_ex_flag_)
		return;

	if (eSendQLimit::kSendQueueLimit < send_queue_.GetUseSize() + 1)
	{
		SYSTEM_LOG(SystemLog::kLogLevelFatal, "SendQ Size [%d]", send_queue_.GetUseSize());
		Disconnect();
		return;
	}

	packet->Encode();
	packet->AddRef();
	send_queue_.Enqueue(packet);
}

void NetSession::CompleteRecvPacket(Packet* packet)
{
	packet->AddRef();
	recv_complete_packet_queue_.Enqueue(reinterpret_cast<char*>(&packet), sizeof(char*));
}

void NetSession::OnAuthToGameFlag()
{
	auth_to_game_flag_ = true;
}