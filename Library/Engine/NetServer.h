#pragma once

class NetServer
{
	enum Limit			{ kSendQueueLimit = 3000, kPayloadSizeLimit = 300 };
	enum CreateSession	{ kResultSuccess, kResultFailed, kResultInvalidSocket };

	struct ReleaseInfo
	{
		LONG	io_count		= 0;
		ULONG	release_flag	= 0;
	};

	struct Session
	{
		// io_count 목적은 Session을 언제 반납하게 할지 정하기 위해서 필요합니다.
		LONG									io_count;
		ULONG									release_flag;
		SOCKET									socket;
		concurrency::concurrent_queue<Packet*>	send_queue;
		StreamSQ								recv_queue;
		OVERLAPPED								send_overlapped;
		OVERLAPPED								recv_overlapped;
		OVERLAPPED								send_post_overlapped;
		UINT64									session_id;
		std::vector<Packet*>					temporary_storage_of_sent_packets;
		ULONG									send_flag;
		ULONG									send_and_stop_flag;
		bool									cancel_Io_ex_flag;
		IN_ADDR									connection_address;
	};

public:
	NetServer()				= default;
	virtual ~NetServer()	= default;

protected:
	virtual void OnClientJoin(UINT64 session_id, LONG aceept_now)	= 0;	// Accept 접속 완료 후 호출
	virtual void OnClientLeave(UINT64 session_id, LONG aceept_now)	= 0;	// Disconnect 후 호출
	virtual bool OnConnectionRequest(char* client_ip) const			= 0;	// Accept 직후 / false : 클라이언트 거부 / true : 접속 허용

	virtual void OnRecv(UINT64 session_id, Packet* packet)			= 0;	// 패킷 수신 완료 후
	virtual void OnSend(UINT64 session_id, int send_size)			= 0;	// 패킷 송신 완료 후

	virtual void OnWokerThreadBegin()								= 0;	// 워커스레드 GQCS 바로 하단에서 호출
	virtual void OnWokerThreadEnd()									= 0;	// 워커스레드 1루프 종료 후

	virtual void OnError(int error_code, char* msg)					= 0;	// 에러 발생시

	void	Disconnect(UINT64 session_id);
	UINT64	GetClientCount() const;
	void	SendPacket(UINT64 session_id, Packet* packet);
	void	SendAndStopPacket(UINT64 session_id, Packet* packet);
	void	FindIP(UINT64 session_id, char*& ip_address) const;

	void	Start(SOCKET listen_socket, WORD worker_thread_count, WORD max_user_count);
	void	Stop() const;

private:
	////////////////////////////////////////////////
	// 환경 파일 읽고, 초기 셋팅 관련
	////////////////////////////////////////////////
	void Initialize(SOCKET listen_socket, WORD worker_thread_count, WORD max_user_count);
	void InitializeThreadSetting();

	///////////////////////////////////////////////
	// 비동기 송수신 관련 함수
	///////////////////////////////////////////////
	void SendPost(Session* session);
	void RecvPost(Session* session);
	void Release(Session* session);

	//////////////////////////////////////////////
	// 스레드 관련
	//////////////////////////////////////////////
	static uint32_t WINAPI AcceptThread(PVOID param);
	void OnAcceptThread();

	static uint32_t WINAPI WorkerThread(PVOID param);
	void OnWorkerThread();

	//////////////////////////////////////////////
	// 접속 받는 부분
	//////////////////////////////////////////////
	LONG CreateSession(Session*& session);

	///////////////////////////////////////////
	// 해당 세션 찾기
	///////////////////////////////////////////
	bool FindSession(UINT64 session_id, Session*& session) const;

	//////////////////////////////////////////////
	// 패킷 처리 하는 부분
	//////////////////////////////////////////////
	void NetProcRecv(Session* session, DWORD trans_ferred);
	void NetProcSend(Session* session, DWORD trans_ferred);

private:
	Moniter				m_monitor; // 모니터용 변수

	/////////////////////////////////////////////////
	// 환경 파일 관련 변수
	/////////////////////////////////////////////////
	WORD				m_worker_Thread_Count;
	WORD				m_max_User;

	/////////////////////////////////////////////////
	// 서버 구동 관련 변수
	/////////////////////////////////////////////////
	SOCKET				m_listen_socket;
	HANDLE				m_net_server_iocp;
	UINT64				m_session_count;
	std::vector<HANDLE>	m_multiple_thread_handles;

	/////////////////////////////////////////////////
	// 세션들 관리할 동적 배열
	/////////////////////////////////////////////////
	Session*			m_array_session;

	////////////////////////////////////////////////////////////////////////////////////////
	// 세션들 사용하고 있는 배열과 사용중이지 않는 배열 구분하기 위해서 스택이라는 자료구조
	////////////////////////////////////////////////////////////////////////////////////////
	concurrency::concurrent_queue<WORD> m_session_index;
};