#include "MonitorLanClient.h"
#include "CommonProtocol.h"
#include "Parser.h"
#include "CommonProtocol.h"

#include <time.h>

MonitorLanClient::MonitorLanClient()
{
}

MonitorLanClient::~MonitorLanClient()
{
}

void MonitorLanClient::LoadConfig()
{
  //설정파일에서 정보 얻어오기
  Parser_LoadFile(L"Config.ini");
  Parser_ProvideArea(L"MonitorLanClient");

  Parser_GetValue(L"ConnectIP", _szConnectIP, sizeof(_szConnectIP));
  Parser_GetValue(L"ConnectPort", &_iConnectPort);

  Parser_GetValue(L"WorkerThread", &_iWorkerThread);

  Parser_GetValue(L"Nagle", &_iNagle);
  Parser_GetValue(L"SendZeroBuf", &_iSendZeroBuf);

  Parser_GetValue(L"ServerNo", &_iServerNo);

}

void MonitorLanClient::NetworkInit()
{
  //윈속 초기화
  WSADATA WsaData;
  if (WSAStartup(MAKEWORD(2, 2), &WsaData))
    return;
}

void MonitorLanClient::Start()
{
  LoadConfig();
  NetworkInit();
  LanClient::Start(_szConnectIP, _iConnectPort, _iWorkerThread, _iNagle, _iSendZeroBuf);
}

void MonitorLanClient::Stop()
{
  LanClient::Stop();
}

void MonitorLanClient::OnEnterJoinServer()
{
  //------------------------------------------------------
  // Server -> Monitor Protocol
  //------------------------------------------------------
  //------------------------------------------------------------
  // LoginServer, GameServer , ChatServer , Agent 가 모니터링 서버에 로그인 함
  //
  // 
  //	{
  //		WORD	Type
  //
  //		int		ServerNo		// 서버 타입 없이 각 서버마다 고유 번호를 부여하여 사용
  //	}
  //
  //------------------------------------------------------------
  //en_PACKET_SS_MONITOR_LOGIN

  Packet* pCPacket = Packet::Alloc();
  
  *pCPacket << (WORD)en_PACKET_SS_MONITOR_LOGIN;
  *pCPacket << _iServerNo;

  SendPacket(pCPacket);

  Packet::Free(pCPacket);
}

void MonitorLanClient::OnLeaveServer()
{
}

void MonitorLanClient::OnRecv(Packet* pCPacket)
{

}

void MonitorLanClient::OnSend(int iSendSize)
{
}

void MonitorLanClient::OnWokerThreadBegin()
{
}

void MonitorLanClient::OnWokerThreadEnd()
{
}

void MonitorLanClient::OnError(int iErrorCode, WCHAR* szMsg)
{
}

void MonitorLanClient::SendCSMonitorToolDataUpdate(const BYTE byDataType, const int iDataValue)
{
  Packet* pCPacket = Packet::Alloc();

  mpSSMonitorDataUpdate(pCPacket, byDataType, iDataValue);
  SendPacket(pCPacket);

  Packet::Free(pCPacket);
}

void MonitorLanClient::CSMonitorToolReqLogin(Packet* pCPacket)
{
  //------------------------------------------------------
  // Monitor -> Monitor Tool Protocol  (Client <-> Server 프로토콜)
  //------------------------------------------------------
  //------------------------------------------------------------
  // 모니터링 클라이언트(툴) 이 모니터링 서버로 로그인 요청
  //
  //	{
  //		WORD	Type
  //
  //		char	LoginSessionKey[32]		// 로그인 인증 키. (이는 모니터링 서버에 고정값으로 보유)
  //										// 각 모니터링 툴은 같은 키를 가지고 들어와야 함
  //	}
  //
  //------------------------------------------------------------
  // en_PACKET_CS_MONITOR_TOOL_REQ_LOGIN,
  char szLoginSessionKey[32];
  pCPacket->GetData(szLoginSessionKey, 32);

  if (memcmp(szLoginSessionKey, szLoginSessionKey, 32))
  {

  }
}

void MonitorLanClient::BatMasResServerOn(Packet* pCPacket)
{
  //------------------------------------------------------------
  //	배틀서버가 마스터 서버에게 서버 켜짐 응답
  //
  //	{
  //		WORD	Type
  //
  //		int		BattleServerNo			// 마스터 서버가 부여한 서버 번호
  //	}
  //
  //	배틀서버 On 에 대한 응답.
  //
  //	큰 의미는 없으며 내 배틀서버가 정상 등록 되었는지 확인하기 위함.
  //------------------------------------------------------------
  // en_PACKET_BAT_MAS_RES_SERVER_ON,
  int iBattleServerNo;
  *pCPacket << iBattleServerNo;

  _iServerNo = iBattleServerNo;
}

void MonitorLanClient::mpSSMonitorDataUpdate(Packet* pCPacket, const BYTE byDataType, const int iDataValue)
{
  //------------------------------------------------------------
  // 서버가 모니터링서버로 데이터 전송
  // 각 서버는 자신이 모니터링중인 수치를 1초마다 모니터링 서버로 전송.
  //
  // 서버의 다운 및 기타 이유로 모니터링 데이터가 전달되지 못할를 대비하여 TimeStamp 를 전달한다.
  // 이는 모니터링 클라이언트에서 계산,비교 사용한다.
  // 
  //	{
  //		WORD	Type
  //
  //		BYTE	DataType				// 모니터링 데이터 Type 하단 Define 됨.
  //		int		DataValue				// 해당 데이터 수치.
  //		int		TimeStamp				// 해당 데이터를 얻은 시간 TIMESTAMP  (time() 함수)
  //										// 본래 time 함수는 time_t 타입변수이나 64bit 로 낭비스러우니
  //										// int 로 캐스팅하여 전송. 그래서 2038년 까지만 사용가능
  //	}
  //
  //------------------------------------------------------------
  //en_PACKET_SS_MONITOR_DATA_UPDATE,

  *pCPacket << (WORD)en_PACKET_SS_MONITOR_DATA_UPDATE;
  *pCPacket << byDataType;
  *pCPacket << iDataValue;
  *pCPacket << (int)time(NULL);
}