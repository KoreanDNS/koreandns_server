#pragma once

#include "ListStackLF.h"
#include "NetSession.h"

#include <unordered_map>
#include <unordered_set>
#include <vector>

class PerformanceExplorer
{
public:
	PerformanceExplorer()
	{
		counter_auth_update_	= 0;
		counter_game_update_	= 0;
		counter_send_update_	= 0;
		accept_total_			= 0;
	}

	void IncrementCounterSendUpdate()
	{
		++counter_send_update_;
	}

	void IncrementCounterAuthUpdate()
	{
		++counter_auth_update_;
	}

	void IncrementCounterGameUpdate()
	{
		++counter_game_update_;
	}

	void IncrementAcceptTotal()
	{
		++accept_total_;
	}

	void IncrementCounterRecvPacket()
	{
		++counter_recv_packet_;
	}

	void IncrementCounterSendPacket()
	{
#pragma TODO("Interlocked이 필요한지 검증이 필요함")
		InterlockedIncrement(&counter_send_packet_);
	}

private:
	/////////////////////////////////////////
	// 모니터링 변수
	/////////////////////////////////////////
	UINT64	accept_total_;
	long	accept_now_;

	long	session_all_mode_;
	long	session_auth_mode_;
	long	session_game_mode_;

	long	counter_auth_update_;
	long	counter_game_update_;
	long	counter_send_update_;

	long	counter_recv_packet_;
	long	counter_send_packet_;
};

class ServerConfiguration
{
public:
	void Initialize(int worker_thread_count, int max_user_count, int accept_dequeue_count, int recv_complete_packet_queue_size, int auth_thread_sleep, int game_thread_sleep, int send_thread_sleep)
	{
		worker_thread_count_				= worker_thread_count;
		max_user_count_						= max_user_count;
		accept_dequeue_count_				= accept_dequeue_count;
		recv_complete_packet_queue_size_	= recv_complete_packet_queue_size;
		auth_thread_sleep_					= auth_thread_sleep;
		game_thread_sleep_					= game_thread_sleep;
		send_thread_sleep_					= send_thread_sleep;
	}

	int GetMaxUserCount() const
	{
		return max_user_count_;
	}

	int GetWorkerThreadCount() const
	{
		return worker_thread_count_;
	}

	int GetSendThreadSleep() const
	{
		return send_thread_sleep_;
	}

	int GetAuthThreadSleep() const
	{
		return auth_thread_sleep_;
	}

	int GetGameThreadSleep() const
	{
		return game_thread_sleep_;
	}

	int GetAcceptDequeueCount() const
	{
		return accept_dequeue_count_;
	}

	int GetRecvCompletePacketQueueSize() const
	{
		return recv_complete_packet_queue_size_;
	}

private:
	/////////////////////////////////////////////
	// 서버 구동 관련 변수
	/////////////////////////////////////////////
	int		worker_thread_count_;
	int		max_user_count_;
	int		accept_dequeue_count_;
	int		recv_complete_packet_queue_size_;
	int		auth_thread_sleep_;
	int		game_thread_sleep_;
	int		send_thread_sleep_;
};

class MMOServer
{
public:
	struct SocketData
	{
		SOCKET	socket;
		DWORD	ip;
	};

protected:
//#pragma once TODO("m_pCNetArraySession 사용되는 곳 확인해서 수정하자 더블 포인터 사용은 하지말자")
	std::vector<NetSession>	net_sessions_;
	PerformanceExplorer		performance_explorer_;

private:
	//////////////////////////////////////////
	// 화이트 아이피 관련
	//////////////////////////////////////////
	enum WhiteIPType { kAdminMode, kFreeMode };
	WhiteIPType white_ip_type_;
	std::unordered_map<DWORD/*IP*/, bool> white_ip_;
	std::unordered_map<DWORD/*IP*/, bool> denial_ip_storage_;

	////////////////////////////////////////////
	// Aceept 관련
	////////////////////////////////////////////
	StreamSQ				accept_socket_;
	ObjectPool<SocketData>	accept_pool_;

	////////////////////////////////////////////
	// TEST GameThread 관련
	////////////////////////////////////////////
	StreamSQ						game_mode_user_queue_;
	std::unordered_set<NetSession*> auth_thread_net_session_;
	std::unordered_set<NetSession*> game_thread_net_session_;

	ServerConfiguration server_configuration_;
	SOCKET				listen_socket_;

	//////////////////////////////////////////////////////////////////////////////////////
	// 세션들 사용하고 있는 배열과 사용중이지 않는 배열 구분하기 위해서 스택이라는 자료구조
	//////////////////////////////////////////////////////////////////////////////////////
	ListStackLF<WORD> session_indexs_;

	///////////////////////////////////////
	// 핸들
	///////////////////////////////////////
	HANDLE	iocp_port_;
	HANDLE	thread_handlers_[100];

public:
	MMOServer();
	~MMOServer();

	/////////////////////////////////////////
	// 서버 가동 및 중지
	/////////////////////////////////////////
	void Start(SOCKET listen_socket, int worker_thread_count, int max_user_count, int aceept_dequeue_count, int recv_complete_packet_queue_size, int auth_thread_sleep, int game_thread_sleep, int send_thread_sleep);
	void Stop();

private:
	virtual void OnAuth_Update(std::unordered_set<NetSession*>* pAuthThreadNetSessionSet) = 0;
	virtual void OnGame_Update(std::unordered_set<NetSession*>* pGameThreadNetSessionSet) = 0;

	////////////////////////////////////////
	// 스레드
	////////////////////////////////////////
	static uint32_t WINAPI AcceptThread(PVOID param);
	void OnAcceptThread();
	static uint32_t WINAPI WorkerThread(PVOID param);
	void OnWorkerThread();
	static uint32_t WINAPI SendThread(PVOID param);
	void OnSendThread();
	static uint32_t WINAPI AuthThread(PVOID param);
	void OnAuthThread();
	static uint32_t WINAPI GameThread(PVOID param);
	void OnGameThread();

	//////////////////////////////////////////
	// 환경 파일 읽고, 초기 셋팅 관련
	//////////////////////////////////////////
	void InitializeThreadSetting();

	bool OnConnectionRequest(DWORD access_ip);
	void Initialize(SOCKET listen_socket, int worker_thread_count, int max_user_count, int aceept_dequeue_count, int recv_complete_packet_queue_size, int auth_thread_sleep, int game_thread_sleep, int send_thread_sleep);

	bool AcceptToQueueInsert();
	void NetProcRecv(NetSession& session, DWORD trans_ferred);
	void RecvPost(NetSession& session);
	void NetProcSend(NetSession& session, DWORD trans_ferred);
	void SendPost(NetSession& session);

	void NewAcceptProcessing();
	void NewAcceptProcessing_Init(NetSession& session, SocketData* accept);
	void CompleteRecvPacket_AuthProcessing();
	void AuthMode_UpdateProcessing();
	void AuthMode_LogoutFlagProcessing();
	void LogoutInAuthMode_ReleaseStageInrush();
	void AuthToGame_ModeChange();
	void AuthToGame_GameModeChange();
	void GameModeSession_PacketProcessing();
	void GameMode_UpdateProcessing();
	void GameMode_LogoutFlagProcessing();
	void LogoutInGameMode_ReleaseStageInrush();
	void WaitLogout_FinalRelease();
};