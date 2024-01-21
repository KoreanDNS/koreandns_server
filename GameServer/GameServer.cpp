#include <time.h>
#include <process.h>
#include <WS2tcpip.h>
#include <Mstcpip.h>

#include "GameServer.h"
#include "Parser.h"
#include "CommonProtocol.h"
#include "SystemLog.h"
#include "HttpRequest.h"
#include "ContentsData.h"

#include "rapidjson/document.h"
#include "rapidjson/writer.h"
#include "rapidjson/stringbuffer.h"
using namespace rapidjson;

#pragma comment (lib, "ws2_32.lib")

GameServer::GameServer()
	:_CPdh("GameServer")
{
	_CPdh.NetworkEthernetInit();
}

GameServer::~GameServer()
{
}

void GameServer::Init()
{
	HTTPSetRetryCount(_iHTTPSetRetryCount);

	_bAuthHeartBeatFlag = false;
	_bGameHeartBeatFlag = false;

	srand((unsigned int)time(NULL));
	Packet::LoadConfig(m_iPacketBufferSize, _byPacket_Code, _byPacket_Key1, _byPacket_Key2);
	Packet::ObjectPool();

	InitializeSRWLock(&_srwConnectTokenLock);
	InitializeSRWLock(&_srwRoomLock);

	const int max_user_count = _iMaxUser;
	_pCPlayerArray = new Player * [max_user_count];
	for (int i = 0; i < max_user_count; i++)
		_pCPlayerArray[i] = new Player(this, i);

	pCNetArraySession = (NetSession**)_pCPlayerArray;

	(SystemLog::GetSingleton())->SysLog_Level((SystemLog::en_LOG_LEVEL)_iLogLevel);

	const int iInitRoomMax = _iInitRoomMax;
	for (int i = 0; i < iInitRoomMax; i++)
		CreateNewRoom();
}

void GameServer::NetworkInit()
{
	WSADATA WsaData;
	if (WSAStartup(MAKEWORD(2, 2), &WsaData))
		return;

	//소켓 생성
	_ListenSocket = socket(AF_INET, SOCK_STREAM, 0);
	if (INVALID_SOCKET == _ListenSocket)
		goto START_ERROR;

	//소켓 옵션 셋팅
	const int iZeroBuf = 0;
	setsockopt(_ListenSocket, SOL_SOCKET, SO_RCVBUF, (char*)&iZeroBuf, sizeof(iZeroBuf));
	setsockopt(_ListenSocket, IPPROTO_TCP, TCP_NODELAY, (char*)&_iNagle, sizeof(_iNagle));

	//소켓 주소 정보 기입
	SOCKADDR_IN SockAddr;
	memset(&SockAddr, 0, sizeof(SockAddr));

	SockAddr.sin_family = AF_INET;
	InetPton(AF_INET, _szServerBindIP, &SockAddr.sin_addr);
	SockAddr.sin_port = htons(_iServerBindPort);

	if (bind(_ListenSocket, (SOCKADDR*)&SockAddr, sizeof(SockAddr))) goto START_ERROR;
	if (listen(_ListenSocket, SOMAXCONN))                            goto START_ERROR;

	tcp_keepalive tcpkl;
	tcpkl.onoff = 1;				// KEEPALIVE ON
	tcpkl.keepalivetime = 10000;	// 10초 마다 KEEPALIVE 신호를 보내겠다. (윈도우 기본은 2시간)
	tcpkl.keepaliveinterval = 1000;	// keepalive 신호를 보내고 응답이 없으면 1초마다 재 전송하겠다. (ms tcp 는 10회 재시도 한다)

	DWORD dwResult;
	WSAIoctl(_ListenSocket, SIO_KEEPALIVE_VALS, &tcpkl, sizeof(tcp_keepalive), 0, 0, &dwResult, NULL, NULL);
	return;

START_ERROR:
	if (_ListenSocket) closesocket(_ListenSocket);
	WSACleanup();
	exit(-1);
}

void GameServer::LoadConfig()
{
	//설정파일에서 정보 얻어오기
	Parser_LoadFile(L"Config.ini");
	Parser_ProvideArea(L"CNetServer");

	Parser_GetValue(L"ServerBindIP", _szServerBindIP, sizeof(_szServerBindIP));
	Parser_GetValue(L"ServerBindPort", &_iServerBindPort);

	Parser_GetValue(L"WorkerThread", &_iWorkerThread);
	Parser_GetValue(L"MaxUser", &_iMaxUser);

	Parser_GetValue(L"Nagle", &_iNagle);
	Parser_GetValue(L"SendZeroBuf", &_iSendZeroBuf);

	Parser_GetValue(L"AceeptDeqeueCount", &_iAceeptDeqeueCount);
	Parser_GetValue(L"RecvCompletePacketQSize", &_iRecvCompletePacketQSize);
	Parser_GetValue(L"AuthThreadSleep", &_iAuthThreadSleep);
	Parser_GetValue(L"GameThreadSleep", &_iGameThreadSleep);
	Parser_GetValue(L"SendThreadSleep", &_iSendThreadSleep);

	Parser_GetValue(L"InitRoomMax", &_iInitRoomMax);
	Parser_GetValue(L"RoomMaxUser", &_iRoomMaxUser);

	Parser_GetValue(L"ConnectTokenCycleTime", &_iConnectTokenCycleTime);
	Parser_GetValue(L"VER_CODE", &_uiVer_Code);

	Parser_ProvideArea(L"Packet");

	Parser_GetValue(L"PACKET_BUFFERSIZE", &_iPacketBufferSize);
	Parser_GetValue(L"PACKET_CODE", &_byPacket_Code);
	Parser_GetValue(L"PACKET_KEY1", &_byPacket_Key1);
	Parser_GetValue(L"PACKET_KEY2", &_byPacket_Key2);

	Parser_ProvideArea(L"HTTP");
	Parser_GetValue(L"RetryCount", &_iHTTPSetRetryCount);
	Parser_GetValue(L"ThreadCount", &_iHTTPThreadCount);
	Parser_GetValue(L"HostIP", _szHostIP, sizeof(_szHostIP));
	Parser_GetValue(L"HostPort", &_iHostPort);
	Parser_GetValue(L"HostSAccountPath", _szSAccountHostPath, sizeof(_szSAccountHostPath));
	Parser_GetValue(L"HostSContentsPath", _szSContentsHostPath, sizeof(_szSContentsHostPath));
	Parser_GetValue(L"HostUContentsPath", _szUContentsHostPath, sizeof(_szUContentsHostPath));

	Parser_ProvideArea(L"Log");
	Parser_GetValue(L"Log_Level", &_iLogLevel);
}

void GameServer::ReLoadConfig()
{
	Parser_LoadFile(L"Config.ini");
	Parser_ProvideArea(L"Log");
	Parser_GetValue(L"Log_Level", &_iLogLevel);

	SYSTEM_LOG(L"ReLoadConfig", SystemLog::LEVEL_ERROR, L"LogLevel [%d]", _iLogLevel);
	(SystemLog::GetSingleton())->SysLog_Level((SystemLog::en_LOG_LEVEL)_iLogLevel);
}

void GameServer::Start()
{
	srand((unsigned int)time(NULL));

	LoadConfig();

	Init();
	NetworkInit();
	InitThreadSetting();

	MMOServer::Start(_ListenSocket, _iWorkerThread, _iMaxUser, _iAceeptDeqeueCount, _iRecvCompletePacketQSize, _iAuthThreadSleep, _iGameThreadSleep, _iSendThreadSleep);
	//_CMonitorLanClient.Start();
	//_CGameLanServer.Start(this);
	//_CGameLanClient.Start(this);
}

void GameServer::Stop()
{
	delete[] _pCPlayerArray;
	CMMOServer::Stop();
	_CMonitorLanClient.Stop();
}

void GameServer::InitThreadSetting()
{
	// IOCP 셋팅
	_hHTTPWaitIOCP = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);
	_hConnectTokenUpdateThread = (HANDLE)_beginthreadex(NULL, 0, ConnectTokenUpdateThread, this, 0, NULL);

	const int iHTTPThreadCount = _iHTTPThreadCount;
	for (int i = 0; i < iHTTPThreadCount; i++)
		_beginthreadex(NULL, 0, HTTPWorkerThread, this, 0, NULL);

	_beginthreadex(NULL, 0, HeartBeatThread, this, 0, NULL);
}

unsigned int WINAPI GameServer::ConnectTokenUpdateThread(PVOID param)
{
	((GameServer*)param)->OnConnectTokenUpdateThread();
	return 0;
}

void GameServer::OnConnectTokenUpdateThread()
{
	const DWORD dwConnectTokenCycleTime = _iConnectTokenCycleTime;
	while (1)
	{
		char sConnectToken[32];
		CreateConnectToken(sConnectToken);
		ConnectToken_Update(sConnectToken);

		Sleep(dwConnectTokenCycleTime);
	}
}

unsigned int WINAPI GameServer::HTTPWorkerThread(PVOID param)
{
	((GameServer*)param)->OnHTTPWorkerThread();
	return 0;
}

void GameServer::OnHTTPWorkerThread()
{
	while (1)
	{
		DWORD dwTransFerred = 0;
		stPLAYER_AUTHINFO* pPlayerAUTH = NULL;
		OVERLAPPED* OverLapped = NULL;

		GetQueuedCompletionStatus(_hHTTPWaitIOCP, &dwTransFerred, (PULONG_PTR)&pPlayerAUTH, &OverLapped, INFINITE);

		Player* player = _pCPlayerArray[pPlayerAUTH->Index_];
		if (false == player->logout_flag_ && player->session_id_ == pPlayerAUTH->session_id_)
			player->heart_beat_time_ = GetTickCount64();

		switch (dwTransFerred)
		{
		case 1:
			HTTPAuth(pPlayerAUTH);
			break;
		case 2:
			HTTPRecord(pPlayerAUTH);
			break;
		default:
			SYSTEM_LOG(L"HTTP_TYPE_ERROR", SystemLog::LEVEL_ERROR, L"Type [%d]", dwTransFerred);
			break;
		}
	}
}

unsigned int WINAPI GameServer::HeartBeatThread(PVOID param)
{
	((GameServer*)param)->OnHeartBeatThread();
	return 0;
}

void GameServer::OnHeartBeatThread()
{
	const DWORD dwHeartBeatTime = 30000;
	while (1)
	{
		_bAuthHeartBeatFlag = true;
		_bGameHeartBeatFlag = true;
		Sleep(dwHeartBeatTime);
	}
}

void GameServer::OnAuth_Update(unordered_set<NetSession*>* pAuthThreadNetSessionSet)
{
	const int max_user_count = _iMaxUser;
	Player** pCArrayPlayer = _pCPlayerArray;
	stPLAYER_AUTHINFO* pPlayerResult;

	/////////////////////////////////////////////////////
	// 하트 비트 체크
	/////////////////////////////////////////////////////
	if (_bAuthHeartBeatFlag)
		HeartBeatAuthCheck(pAuthThreadNetSessionSet);

	/////////////////////////////////////////////////////
	// HTTP 결과 뽑아서 응답 알려주기
	/////////////////////////////////////////////////////
	while (_PlayerAUTHResultQ.Dequeue(&pPlayerResult))
	{
		const int iIndex = pPlayerResult->Index_;
		Player* player = pCArrayPlayer[iIndex];
		if (player->mode_ == NetSession::kModeAuth)
		{
			if (pPlayerResult->session_id_ == player->session_id_)
			{
				const BYTE result = pPlayerResult->_byResult;
				if (1 == result)
				{
					player->account_no_ = pPlayerResult->account_no_;
					wmemcpy(player->nick_name_, pPlayerResult->nick_name_, 20);
					player->record_play_count_ = pPlayerResult->record_play_count_;
					player->record_play_time_ = pPlayerResult->record_play_time_;
					player->record_kill_ = pPlayerResult->record_kill_;
					player->record_die_ = pPlayerResult->record_die_;
					player->record_win_ = pPlayerResult->record_win_;
				}
				else
				{
					player->logout_flag_ = true;
				}

				player->SendPacket_CSGameResLogin(result);
			}
		}
		_CPlayerMemoryPool.Free(pPlayerResult);
	}
}

void GameServer::OnGame_Update(unordered_set<NetSession*>* pGameThreadNetSessionSet)
{
	const UINT64 ui64NowTime = GetTickCount64();
	/////////////////////////////////////////////////////
	// 하트 비트 체크
	/////////////////////////////////////////////////////
	if (_bGameHeartBeatFlag)
		HeartBeatGameCheck(ui64NowTime, pGameThreadNetSessionSet);

	stROOM* paRoom[1500];
	int iRoomIndex = 0;

	AcquireSRWLockShared(&_srwRoomLock);
	unordered_map<int, stROOM*>::iterator ReadyRoomIter = _RoomMap.begin();
	for (; ReadyRoomIter != _RoomMap.end(); ++ReadyRoomIter)
	{
		/////////////////////////////////////////////
		// 방이 준비 상태이고, 10초 이상 지난 것
		/////////////////////////////////////////////
		stROOM* pRoom = ReadyRoomIter->second;
		const INT64 i64RoomTime = ui64NowTime - pRoom->_ui64ReadySec;
		if (READY_ROOM == pRoom->_byRoomState && 10000 <= i64RoomTime)
		{
			if (11000 <= i64RoomTime)
				SYSTEM_LOG(L"ROOM_READY_TIME", SystemLog::LEVEL_ERROR, L"RoomReadyTime [%I64d]", i64RoomTime);

			const int room_no = pRoom->room_no_;

			//////////////////////////////////////////////////
			// 10초이상 지난 방 인원에게 플레이한다고 알려주기
			//////////////////////////////////////////////////
			list<Player*>::iterator StartListIter = pRoom->_PlayerList.begin();
			list<Player*>::iterator EndListIter = pRoom->_PlayerList.end();
			for (; StartListIter != EndListIter; ++StartListIter)
				(*StartListIter)->SendPacket_CSGameResPlayStart(room_no);

			pRoom->_byRoomState = PLAY_ROOM;
			pRoom->_RedZoneManager.m_ui64RedZoneTime = ui64NowTime;

			InterlockedDecrement(&m_lMonitor_Counter_ReadyRoom);
			InterlockedIncrement(&m_lMonitor_Counter_PlayRoom);
		}
		else if (PLAY_ROOM == pRoom->_byRoomState)
		{
			paRoom[iRoomIndex++] = pRoom;
		}
	}
	ReleaseSRWLockShared(&_srwRoomLock);


	for (int i = 0; i < iRoomIndex; i++)
	{
		stROOM* pRoom = paRoom[i];

		///////////////////////////////////////////////////
		// 카운트 다운시 1명빼고 다 나갔을 경우를 대비해서
		///////////////////////////////////////////////////
		if (1 == pRoom->_iUserCount)
		{
			if (pRoom->_iLiveCount)
			{
				Packet* pmpCWinnerPacket = Packet::Alloc();
				Packet* pmpCRecordPacket = Packet::Alloc();

				Player* pWinnerPlayer = NULL;
				mpCSGameResWinner(pmpCWinnerPacket);

				list<Player*>::iterator PlayerIter = pRoom->_PlayerList.begin();
				list<Player*>::iterator EndIter = pRoom->_PlayerList.end();
				for (; PlayerIter != EndIter; ++PlayerIter)
				{
					pWinnerPlayer = *PlayerIter;
					if (pWinnerPlayer->_bLifeFlag)
					{
						pWinnerPlayer->logout_flag_ = true;
						pWinnerPlayer->record_win_++;
						pWinnerPlayer->record_play_time_ += (int)((ui64NowTime - pWinnerPlayer->_ui64Record_TempPlayTime) / 1000);
						pWinnerPlayer->SendPacket(pmpCWinnerPacket);
						mpCSGameResRecord(pmpCRecordPacket, pWinnerPlayer);
						pWinnerPlayer->SendPacket(pmpCRecordPacket);
						break;
					}
				}
				Packet::Free(pmpCWinnerPacket);
				Packet::Free(pmpCRecordPacket);

				pWinnerPlayer->_bLifeFlag = false;

				pRoom->_iLiveCount--;
				pRoom->_ui64CloseRoomTime = ui64NowTime;
				_CloseRoomSet.insert(pRoom);
			}
		}

		///////////////////////////////////////////
		// 레드존 발동 할 수 있으면
		// 20초 시간이 경과 했는지 체크
		///////////////////////////////////////////
		stREDZONE_MANAGER* pRedZoneManager = &pRoom->_RedZoneManager;
		if (pRedZoneManager->m_bRedZoneFlag)
		{
			const UINT64 ui64RedZoneTime = ui64NowTime - pRedZoneManager->m_ui64RedZoneTime;
			if (20000 < ui64RedZoneTime)
			{
				Player* paPlayer[10];
				int iPlayerCount = 0;

				list<Player*>::iterator PlayerIter = pRoom->_PlayerList.begin();
				list<Player*>::iterator EndIter = pRoom->_PlayerList.end();
				for (; PlayerIter != EndIter; ++PlayerIter)
					paPlayer[iPlayerCount++] = *PlayerIter;

				pRedZoneManager->m_ui64RedZoneTime = ui64NowTime;
				const int iRedZoneCount = ++pRedZoneManager->m_iRedZoneCount;
				if (8 == iRedZoneCount)
					pRedZoneManager->m_bRedZoneFlag = false;

				//////////////////////////////
				// 경고 & 활성화
				//////////////////////////////
				if (iRedZoneCount % 2)
				{
					//////////////////////
					// 경고
					//////////////////////
					const int iRedZoneType = pRedZoneManager->m_RedZone[iRedZoneCount / 2].m_iDir;
					pRedZoneManager->m_iAlertDir = iRedZoneType;
					SendPacket_GameResRedZoneAlert(paPlayer, iPlayerCount, iRedZoneType);
					/////////////////////////////////////////////////////////////
					// 메드킷 랜덤으로 정해진 좌표에 뿌려주기
					/////////////////////////////////////////////////////////////
					SendPacket_GameResRandMedkitCreate(pRoom, paPlayer, iPlayerCount, pRoom->aMedkit, iRedZoneCount / 2);
				}
				else
				{
					//////////////////////
					// 활성화
					//////////////////////
					pRedZoneManager->m_iRedZoneActiveCount++;
					SendPacket_GameResRedZoneActive(paPlayer, iPlayerCount, pRedZoneManager->m_iAlertDir);
				}
			}
		}

		/////////////////////////////////////////////////////////
		// 1초 후 레드존 데미지 범위안에 있으면 데미지 적용
		/////////////////////////////////////////////////////////
		if (1000 < ui64NowTime - pRedZoneManager->m_ui64RedZoneDamageTime)
			RedZoneCheck(pRedZoneManager, pRoom, ui64NowTime);
	}

	//////////////////////////////////////////////////////////////
	// 게임이 끝난 방이 5초가 지났으면 자동 파괴
	//////////////////////////////////////////////////////////////
	unordered_set<stROOM*>::iterator CloseRoomIter = _CloseRoomSet.begin();
	unordered_set<stROOM*>::iterator CloseEndIter = _CloseRoomSet.end();
	for (; CloseRoomIter != CloseEndIter;)
	{
		stROOM* pRoom = *CloseRoomIter;
		if (5000 < ui64NowTime - pRoom->_ui64CloseRoomTime)
		{
			list<Player*>::iterator ClosePlayerIter = pRoom->_PlayerList.begin();
			list<Player*>::iterator EndIter = pRoom->_PlayerList.end();

			for (; ClosePlayerIter != EndIter; ++ClosePlayerIter)
				(*ClosePlayerIter)->Disconnect();

			CloseRoomIter = _CloseRoomSet.erase(CloseRoomIter);
		}
		else
		{
			++CloseRoomIter;
		}
	}
}

void GameServer::HeartBeatAuthCheck(std::unordered_set<NetSession*>* pAuthThreadNetSessionSet)
{
	const INT64 i64HeartBeatTime = 30000;
	const UINT64 ui64NowTime = GetTickCount64();

	std::unordered_set<NetSession*>::iterator NetIter = pAuthThreadNetSessionSet->begin();
	std::unordered_set<NetSession*>::iterator NetEndIter = pAuthThreadNetSessionSet->end();

	for (; NetIter != NetEndIter; ++NetIter)
	{
		Player* player = (Player*)*NetIter;
		if (NetSession::kModeAuth == player->mode_)
		{
			const INT64 i64Time = ui64NowTime - player->heart_beat_time_;
			if (i64HeartBeatTime < i64Time)
			{
				player->Disconnect();
			}
		}
	}

	_bAuthHeartBeatFlag = false;
}

void GameServer::HeartBeatGameCheck(const UINT64 ui64NowTime, unordered_set<NetSession*>* pGameThreadNetSessionSet)
{
	const INT64 i64HeartBeatTime = 30000;
	std::unordered_set<NetSession*>::iterator NetIter = pGameThreadNetSessionSet->begin();
	std::unordered_set<NetSession*>::iterator NetEndIter = pGameThreadNetSessionSet->end();
	for (; NetIter != NetEndIter; ++NetIter)
	{
		Player* player = (Player*)*NetIter;
		if (NetSession::kModeGame == player->mode_)
		{
			const INT64 i64Time = ui64NowTime - player->heart_beat_time_;
			if (i64HeartBeatTime < i64Time)
			{
				player->Disconnect();
			}
		}
	}

	_bGameHeartBeatFlag = false;
}

void GameServer::SetChatServer(WCHAR* pIP, const WORD wPort)
{
	_CGameLanClient.SetChatServer(pIP, wPort);
}

void GameServer::OFFServerFlag()
{
	_CGameLanClient.OFFServerFlag();
}

void GameServer::Monitor()
{
#if 0
	printf("==============================================\n");
	printf("AcceptTotal : %I64d \n", _ui64Monitor_AcceptTotal);
	printf("AcceptNow : %d \n", _lMonitor_AcceptNow);
	printf("AcceptDenial : %d \n", _lMonitor_AcceptDenial);
	printf("AcceptSocketQ Size : %d \n", _lMonitor_AcceptSocketQ);
	printf("SessionAllMode : %d \n", _lMonitor_SessionAllMode);
	printf("SessionAuthMode : %d \n", _lMonitor_SessionAuthMode);
	printf("SessionGameMode : %d \n\n", _lMonitor_SessionGameMode);

	printf("Packet UseCount : %d \n", _lPacketUseCount);
	printf("Packet Chunk AllocCount : %d \n", Packet::GetAllocCount());
	printf("Packet Chunk UseCount : %d \n\n", Packet::GetUseCount());

	printf("Room Chunk AllocCount : %d \n", _CRoomMemoryPool.GetAllocCount());
	printf("PlayerAuth Chunk AllocCount : %d \n\n", _CPlayerMemoryPool.GetAllocCount());

	printf("Counter_AuthUpdate : %d \n", _lMonitor_Counter_AuthUpdate);
	printf("Counter_GameUpdate : %d \n", _lMonitor_Counter_GameUpdate);
	printf("Counter_SendUpdate : %d \n", _lMonitor_Counter_SendUpdate);
	printf("Counter_Accept FPS : %d \n", _lMonitor_Counter_Accept);
	printf("Counter_PacketProc : %d \n", _lMonitor_Counter_PacketProc);
	printf("Counter_PacketSend : %d \n\n", _lMonitor_Counter_PacketSend);

	printf("Counter_AllROOM   : %d \n", m_lMonitor_Counter_AllRoom);
	printf("Counter_WaitROOM  : %d \n", m_lMonitor_Counter_WaitRoom);
	printf("Counter_ReadyROOM : %d \n", m_lMonitor_Counter_ReadyRoom);
	printf("Counter_PlayROOM  : %d \n\n", m_lMonitor_Counter_PlayRoom);



	// dfMONITOR_DATA_TYPE_BATTLE_SERVER_ON,                       // 배틀서버 ON
	// dfMONITOR_DATA_TYPE_BATTLE_CPU,                             // 배틀서버 CPU 사용률 (커널 + 유저)
	// dfMONITOR_DATA_TYPE_BATTLE_MEMORY_COMMIT,                   // 배틀서버 메모리 유저 커밋 사용량 (Private) MByte
	// dfMONITOR_DATA_TYPE_BATTLE_PACKET_POOL,                     // 배틀서버 패킷풀 사용량
	// dfMONITOR_DATA_TYPE_BATTLE_AUTH_FPS,                        // 배틀서버 Auth 스레드 초당 루프 수
	// dfMONITOR_DATA_TYPE_BATTLE_GAME_FPS,                        // 배틀서버 Game 스레드 초당 루프 수
	// dfMONITOR_DATA_TYPE_BATTLE_SESSION_ALL,                     // 배틀서버 접속 세션전체
	// dfMONITOR_DATA_TYPE_BATTLE_SESSION_AUTH,                    // 배틀서버 Auth 스레드 모드 인원
	// dfMONITOR_DATA_TYPE_BATTLE_SESSION_GAME,                    // 배틀서버 Game 스레드 모드 인원
	// dfMONITOR_DATA_TYPE_BATTLE_ROOM_WAIT,                       // 배틀서버 대기방 수
	// dfMONITOR_DATA_TYPE_BATTLE_ROOM_PLAY,                       // 배틀서버 플레이방 수
	// dfMONITOR_DATA_TYPE_ALL_BATTLE_PLAYER,                      // 전체 배틀 접속 플레이어 수

	_CCpuUsage.UpdateCpuTime();
	_CPdh.CollectQueryData();
	long lBattleCpu = (long)_CCpuUsage.ProcessTotal();
	long lProcessMemoryCommit = (_CPdh.GetPdhFormattedCounterValue_long(Pdh::enPROCESS_PRIVATEBYTES) / 1024) / 1024;

	printf("BattleCpu : %d%% \n", lBattleCpu);
	printf("ProcessMemoryCommit : %dMB \n\n", lProcessMemoryCommit);

	_CMonitorLanClient.SendCSMonitorToolDataUpdate(dfMONITOR_DATA_TYPE_BATTLE_SERVER_ON, 1);
	_CMonitorLanClient.SendCSMonitorToolDataUpdate(dfMONITOR_DATA_TYPE_BATTLE_CPU, lBattleCpu);
	_CMonitorLanClient.SendCSMonitorToolDataUpdate(dfMONITOR_DATA_TYPE_BATTLE_MEMORY_COMMIT, lProcessMemoryCommit);
	_CMonitorLanClient.SendCSMonitorToolDataUpdate(dfMONITOR_DATA_TYPE_BATTLE_PACKET_POOL, _lPacketUseCount);
	_CMonitorLanClient.SendCSMonitorToolDataUpdate(dfMONITOR_DATA_TYPE_BATTLE_AUTH_FPS, _lMonitor_Counter_AuthUpdate);
	_CMonitorLanClient.SendCSMonitorToolDataUpdate(dfMONITOR_DATA_TYPE_BATTLE_GAME_FPS, _lMonitor_Counter_GameUpdate);
	_CMonitorLanClient.SendCSMonitorToolDataUpdate(dfMONITOR_DATA_TYPE_BATTLE_SESSION_ALL, _lMonitor_SessionAllMode);
	_CMonitorLanClient.SendCSMonitorToolDataUpdate(dfMONITOR_DATA_TYPE_BATTLE_SESSION_AUTH, _lMonitor_SessionAuthMode);
	_CMonitorLanClient.SendCSMonitorToolDataUpdate(dfMONITOR_DATA_TYPE_BATTLE_SESSION_GAME, _lMonitor_SessionGameMode);
	_CMonitorLanClient.SendCSMonitorToolDataUpdate(dfMONITOR_DATA_TYPE_BATTLE_ROOM_WAIT, m_lMonitor_Counter_AllRoom - (m_lMonitor_Counter_ReadyRoom + m_lMonitor_Counter_PlayRoom));
	_CMonitorLanClient.SendCSMonitorToolDataUpdate(dfMONITOR_DATA_TYPE_BATTLE_ROOM_PLAY, m_lMonitor_Counter_PlayRoom);

	_lMonitor_Counter_AuthUpdate = 0;
	_lMonitor_Counter_GameUpdate = 0;
	_lMonitor_Counter_SendUpdate = 0;
	_lMonitor_Counter_Accept = 0;
	_lMonitor_Counter_PacketProc = 0;
	_lMonitor_Counter_PacketSend = 0;
#endif // 0
}

void GameServer::CSGameReqLoginCheck(const int iIndex, const UINT64 ui64SessionID, const INT64 account_no, char* pSessionKey, char* pConnectToken, const UINT uiVerCode)
{
	//------------------------------------------------------------
	// 로그인 응답
	//
	//	{
	//		WORD	Type
	//
	//		INT64	AccountNo
	//		BYTE	Result			//	1 : 성공 
	//									2 : 사용자 오류
	//									3 : 세션키 오류
	//									5 : 버전오류
	//									6 : 중복로그인 (기존사용자 / 이번사용자 모두 끊음)
	//	}
	//
	//	응답의 AccountNo 는 별 필요는 없으나 정확한 테스트를 위해서 넣음.
	//------------------------------------------------------------
	// en_PACKET_CS_GAME_RES_LOGIN,

	stPLAYER_AUTHINFO* pPlayerAUTH = _CPlayerMemoryPool.Alloc();

	pPlayerAUTH->Index_ = iIndex;
	pPlayerAUTH->account_no_ = account_no;
	pPlayerAUTH->session_id_ = ui64SessionID;

	BYTE result = 0;
	if (_uiVer_Code != uiVerCode)
	{
		SYSTEM_LOG(L"ERROR", SystemLog::LEVEL_ERROR, L"VerCode Error [%d]", uiVerCode);
		result = 5;
	}

	//중복 로그인 처리
	if (DuplicateSessionCheck(pPlayerAUTH))
		result = 6;

	if (!ConnectTokenCheck(pConnectToken))
		result = 2;

	if (result)
	{
		pPlayerAUTH->_byResult = result;
		_PlayerAUTHResultQ.Enqueue(pPlayerAUTH);
		return;
	}

	memcpy(pPlayerAUTH->_sSessionKey, pSessionKey, 64);
	pPlayerAUTH->_sSessionKey[64] = '\0';
	PostQueuedCompletionStatus(_hHTTPWaitIOCP, 1, (ULONG_PTR)pPlayerAUTH, NULL);
}


bool GameServer::SessionKeyCheck(const INT64 account_no, char* pSessionKey, stPLAYER_AUTHINFO* pPlayerAUTH)
{
	return true;
}

void GameServer::HTTPAuth()
{
}

void GameServer::HTTPRecord()
{
}

void GameServer::FinalRelease(Player* player, const int room_no, const INT64 account_no)
{
	
}