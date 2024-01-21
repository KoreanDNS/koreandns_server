#pragma once

#include <WinSock2.h>

#include "Packet.h"
#include "StreamSQ.h"
#include "ListStackLF.h"
#include "ArrayStack.h"
#include "ListQueueLF.h"
#include "MemoryPool_mail.h"

class LanClient
{
public:
  ////////////////////////////////////
  // 모니터용 변수
  ////////////////////////////////////
  LONG _lMonitor_ConnectTPS;
  LONG _lMonitor_ConnectTotal;
  LONG _lMonitor_ConnectNow;
  LONG _lMonitor_RecvPacketTPS;
  LONG _lMonitor_SendPacketTPS;

private:
  enum enSENDQ_FULL { FULL = 3000 };

  ///////////////////////////////////////
  // 세션 정보
  ///////////////////////////////////////
  struct stSESSION
  {
    LONG _lIOCount;
    SOCKET _Socket;
    ListQueueLF<Packet*> _CSendQ;
    CStreamSQ _CRecvQ;
    OVERLAPPED _SendOverLapped;
    OVERLAPPED _RecvOverLapped;
    OVERLAPPED _SendPostOverLapped;
    ArrayStack<Packet*> _CSendSaveStack;
    bool _bCancelIoExFlag;
    bool _bRecvZeroByte;
    ULONG _ulSendFlag;
  };

  //////////////////////////////////
  // 환경 파일 관련 변수
  //////////////////////////////////
  int _iClientVersion;
  int _iClientID;
  WCHAR _szConnectIP[16];
  int _iConnectPort;
  int _iWorkerThread;
  int _iNagle;
  int _iSendZeroBuf;

  //////////////////////////////////////
  // 클라이언트 구동에 필요한 변수
  //////////////////////////////////////
  HANDLE _hIOPort;
  HANDLE _hConnect;
  HANDLE _hThread[200];

  ///////////////////////////////////////
  // 세션
  ///////////////////////////////////////
  stSESSION _Session;

  ///////////////////////////////////////
  // 플래그 정보
  ///////////////////////////////////////
  bool _bConnectFlag;

public:
  LanClient();
  ~LanClient();

  ///////////////////////////////////////////////////
  // 서버 구동
  ///////////////////////////////////////////////////
  void Start(WCHAR* pConnectIP, int iConnectPort, int iWorkerThread, int iNagle, int iSendZeroBuf);
  void Stop();
  
  ////////////////////////////////
  // 패킷 보내기, 접속 끊기
  ////////////////////////////////
  void SendPacket(Packet* pCPacket);
  void Disconnect();

  ///////////////////////////////////////
  // 모니터 출력
  ///////////////////////////////////////
  void Monitor();

protected:
  ////////////////////////////////////
  // 가상 함수
  ////////////////////////////////////
  virtual void OnEnterJoinServer() = 0;  // Accept 접속 완료 후 호출
  virtual void OnLeaveServer() = 0; // Disconnect 후 호출

  virtual void OnRecv(Packet* pCPacket) = 0; // 패킷 수신 완료 후
  virtual void OnSend(const int iSendSize) = 0; // 패킷 송신 완료 후
    
  virtual void OnWokerThreadBegin() = 0; // 워커스레드 GQCS 바로 하단에서 호출
  virtual void OnWokerThreadEnd() = 0; // 워커스레드 1루프 종료 후

  virtual void OnError(const int iErrorCode, WCHAR* szMsg) = 0; // 에러 발생시

private:
  /////////////////////////////////////
  // 환경 파일 읽고, 초기 셋팅 관련
  /////////////////////////////////////
  void Init(WCHAR* pConnectIP, int iConnectPort, int iWorkerThread, int iNagle, int iSendZeroBuf);
  void InitThreadSetting();

  ////////////////////////////////////
  // 비동기 송*수신 관련 함수
  ////////////////////////////////////
  void SendPost(stSESSION* pSession);
  void RecvPost(stSESSION* pSession);
  void Release(stSESSION* pSession);

  /////////////////////////////////////
  // 스레드 관련
  /////////////////////////////////////
  static unsigned int WINAPI ConnectThread(PVOID param);
  void OnConnectThread();

  static unsigned int WINAPI WorkerThread(PVOID param);
  void OnWorkerThread();

  ///////////////////////////////////////
  // 서버에 Connect 시도 함수
  ///////////////////////////////////////
  stSESSION* CreateSession();

  //////////////////////////////////
  // 패킷 처리 하는 부분
  //////////////////////////////////
  void netProc_Recv(stSESSION* pSession, const DWORD dwTransFerred);
  void netProc_Send(stSESSION* pSession, const DWORD dwTransFerred);
};