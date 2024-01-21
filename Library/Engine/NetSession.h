#pragma once

#include "ListQueueLF.h"
#include "Packet.h"
#include "ArrayStack.h"
#include "StreamSQ.h"

#include <Windows.h>

class NetSession
{
public:
	enum eSendQLimit { kSendQueueLimit = 3000 };
	////////////////////////////////
	// 세션의 모드 상태
	////////////////////////////////
	enum Mode
	{
		kModeNone,			// 세션 미사용 상태
		kModeAuth,			// 연결 후 인증모드 상태
		kModeAuthToGame,	// 인증 모드에서 게임 모드로 전환
		kModeGame,			// 인증 후 게임모드 상태
		kModeLogoutInAuth,	// 인증 후, 종료 준비
		kModeLogoutInGame,	// 게임 후, 종료 준비
		kModeWaitLogout		// 최종 종료
	};

	////////////////////////////////////
	// 세션 정보
	////////////////////////////////////
	SOCKET					socket_;
	LONG					io_count_;
	ListQueueLF<Packet*>	send_queue_;
	StreamSQ				recv_complete_packet_queue_;
	StreamSQ				recv_queue_;
	OVERLAPPED				send_overlapped_;
	OVERLAPPED				recv_overlapped_;
	ArrayStack<Packet*>		send_save_stack_;
	ULONG					send_flag_;
	ULONG					send_and_stop_flag_;
	DWORD					connect_ip_;
	bool					cancel_Io_ex_flag_;

	///////////////////////////////
	// 플래그
	///////////////////////////////
	Mode					mode_;
	bool					logout_flag_;
	bool					auth_to_game_flag_;

public:
	NetSession();
	~NetSession();

	////////////////////////////////////
	// 상속자 처리용 핸들러
	////////////////////////////////////
	virtual void OnAuth_ClientJoin(void)			= 0;
	virtual void OnAuth_ClientLeave(void)			= 0;
	virtual void OnAuth_Packet(Packet* packet)		= 0;
	virtual void OnGame_ClientJoin(void)			= 0;
	virtual void OnGame_ClientLeave(void)			= 0;
	virtual void OnGame_Packet(Packet* packet)		= 0;
	virtual void OnGame_ClientRelease(void)			= 0;

	void Clear();
	void Disconnect();
	void SendPacket(Packet* packet);
	void CompleteRecvPacket(Packet* packet);
	void OnAuthToGameFlag();
};