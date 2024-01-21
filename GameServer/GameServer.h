#pragma once
#include "MonitorLanClient.h"
#include "MMOServer.h"
#include "Pdh.h"
#include "CpuUsage.h"
#include "GameLanServer.h"
#include "GameLanClient.h"

#include <unordered_set>

class Player;

class GameServer : public MMOServer
{
private:
	///////////////////////////////
	// 모니터 관련
	///////////////////////////////
	Pdh					_CPdh;
	CpuUsage			_CCpuUsage;
	MonitorLanClient	_CMonitorLanClient;

	////////////////////////////////////
	// 핸들 관련
	////////////////////////////////////
	HANDLE _hConnectTokenUpdateThread;
	HANDLE _hHttpThread;
	HANDLE _hHTTPWaitIOCP;
	HANDLE _hWaitOnHTTP[10];

	///////////////////////////////
	// HTTP
	///////////////////////////////
	//WCHAR _szHostIP[16];
	//int _iHostPort;
	//WCHAR _szSAccountHostPath[512];
	//WCHAR _szSContentsHostPath[512];
	//WCHAR _szUContentsHostPath[512];
	//CMemoryPool<stPLAYER_AUTHINFO> _CPlayerMemoryPool;
	//ListQueueLF<stPLAYER_AUTHINFO*> _PlayerAUTHResultQ;

	//////////////////////////////
	// SRW Lock 관련
	//////////////////////////////
	SRWLOCK _srwConnectTokenLock;
	SRWLOCK _srwRoomLock;

	/////////////////////////////////
	// 플래그 관련
	/////////////////////////////////
	bool _bAuthHeartBeatFlag;
	bool _bGameHeartBeatFlag;

	///////////////////////////////////////////////
	// 외부 통신용
	///////////////////////////////////////////////
	Player** _pCPlayerArray;
	GameLanServer _CGameLanServer;
	GameLanClient _CGameLanClient;

public:
	GameServer();
	~GameServer();

	///////////////////////////////////////////////
	// 서버 가동 / 중지
	///////////////////////////////////////////////
	void Start();
	void Stop();

	//////////////////////////////////////////////////
	// LanServer -> LanClient 채팅 정보 넘겨주기
	//////////////////////////////////////////////////
	void SetChatServer(WCHAR* pIP, const WORD wPort);

	/////////////////////////////////////////////////
	// LanServer 나가면 LanClient쪽 ServerFlag 끄기
	/////////////////////////////////////////////////
	void OFFServerFlag();

	///////////////////////////////////////////////
	// 모니터 출력용
	///////////////////////////////////////////////
	void Monitor();

	////////////////////////////////////////
	// 환경설정 파일 다시 읽기
	////////////////////////////////////////
	void ReLoadConfig();

	///////////////////////////////////////
	// 최종 릴리즈 정리
	///////////////////////////////////////
	void FinalRelease(Player* player, const int room_no, const INT64 account_no);

private:
	///////////////////////////////////////
	// 가상 함수
	///////////////////////////////////////
	virtual void OnAuth_Update(std::unordered_set<NetSession*>* pAuthThreadNetSessionSet);
	virtual void OnGame_Update(std::unordered_set<NetSession*>* pGameThreadNetSessionSet);

	///////////////////////////////////////////////
	// 스레드 관련
	///////////////////////////////////////////////
	static unsigned int WINAPI ConnectTokenUpdateThread(PVOID param);
	void OnConnectTokenUpdateThread();

	static unsigned int WINAPI HTTPWorkerThread(PVOID param);
	void OnHTTPWorkerThread();

	static unsigned int WINAPI HeartBeatThread(PVOID param);
	void OnHeartBeatThread();

	/////////////////////////////
	// 서버 구동시 한번 호출
	/////////////////////////////
	void LoadConfig();
	void Init();
	void NetworkInit();
	void InitThreadSetting();

	///////////////////////////////
	// 하트 비트 체크
	///////////////////////////////
	void HeartBeatAuthCheck(std::unordered_set<NetSession*>* pAuthThreadNetSessionSet);
	void HeartBeatGameCheck(const UINT64 ui64NowTime, std::unordered_set<NetSession*>* pGameThreadNetSessionSet);

	////////////////////////////////////////
	// HTTP 관련
	////////////////////////////////////////
	void HTTPAuth();
	void HTTPRecord();
};