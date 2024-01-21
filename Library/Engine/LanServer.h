#pragma once

#include <WinSock2.h>

#include "Packet.h"
#include "StreamSQ.h"
#include "ArrayStack.h"
#include "ListQueueLF.h"

class LanServer
{
public:
	//모니터용 변수
	LONG _lMonitor_AcceptTPS;
	LONG _lMonitor_AcceptTotal;
	LONG _lMonitor_AcceptNow;
	LONG _lMonitor_RecvPacketTPS;
	LONG _lMonitor_SendPacketTPS;

private:
	enum eSendQLimit { FULL = 3000 };

	struct Session
	{
		LONG _lIOCount;
		SOCKET socket_;
		ListQueueLF<Packet*> send_queue_;
		StreamSQ recv_queue_;
		OVERLAPPED _SendOverLapped;
		OVERLAPPED _RecvOverLapped;
		OVERLAPPED _SendPostOverLapped;
		UINT64 session_id_;
		ArrayStack<Packet*> _CSendSaveStack;
		ULONG _ulSendFlag;
		bool _bCancelIoExFlag;
		bool _bRecvZeroByte;
		WCHAR _szIP[17];
	};

	//환경 파일 관련 변수
	int _iWorkerThread;
	int _iMaxUser;

	//서버 구동 관련 변수
	SOCKET _ListenSocket;
	HANDLE _hIOPort;
	UINT64 _ui64SessionCount;
	HANDLE _hThread[200];

	//세션들 관리할 동적 배열
	Session* _SessionArray;

	//세션들 사용하고 있는 배열과 사용중이지 않는 배열 구분하기 위해서 스택이라는 자료구조
	ArrayStack<WORD> _SessionIndexStack;

public:
	LanServer();
	~LanServer();
	void Start(SOCKET ListenSocket, int iWorkerThread, int iMaxUser);
	void Stop();
	void Disconnect(const UINT64 ui64SessionID);
	UINT64 GetClientCount();
	void SendPacket(const UINT64 ui64SessionID, Packet* packet);
	void FindIP(const UINT64 ui64SessionID, WCHAR** pOutszIP);
	void Monitor();

protected:
	virtual void OnClientJoin(const UINT64 ui64SessionID) = 0;  // Accept 접속 완료 후 호출
	virtual void OnClientLeave(const UINT64 ui64SessionID) = 0; // Disconnect 후 호출
	virtual bool OnConnectionRequest(WCHAR* szClientIP) = 0; // Accept 직후 / false : 클라이언트 거부 / true : 접속 허용

	virtual void OnRecv(const UINT64 ui64SessionID, Packet* packet) = 0; // 패킷 수신 완료 후
	virtual void OnSend(const UINT64 ui64SessionID, const int iSendSize) = 0; // 패킷 송신 완료 후

	virtual void OnWokerThreadBegin() = 0; // 워커스레드 GQCS 바로 하단에서 호출
	virtual void OnWokerThreadEnd() = 0; // 워커스레드 1루프 종료 후

	virtual void OnError(const int iErrorCode, WCHAR* szMsg) = 0; // 에러 발생시

private:
	void Init(SOCKET ListenSocket, int iWorkerThread, int iMaxUser);
	void InitThreadSetting();

	//비동기 송*수신 관련 함수
	void SendPost(Session* pSession);
	void RecvPost(Session* pSession);
	void Release(Session* pSession);

	//스레드 관련
	static unsigned int WINAPI AcceptThread(PVOID param);
	void OnAcceptThread();

	static unsigned int WINAPI WorkerThread(PVOID param);
	void OnWorkerThread();

	//접속 받는 부분
	Session* CreateSession();

	//패킷 처리 하는 부분
	void NetProcRecv(Session* pSession, const DWORD dwTransFerred);
	void NetProcSend(Session* pSession, const DWORD dwTransFerred);

	//해당 세션 찾기
	bool FindSession(const UINT64 ui64SessionID, Session** pSession);
};