#pragma once
#include "LanClient.h"

class MonitorLanClient : public LanClient
{
private:
  //환경 파일 관련 변수
  int _iClientVersion;
  int _iClientID;
  WCHAR _szConnectIP[16];
  int _iConnectPort;
  int _iWorkerThread;
  int _iNagle;
  int _iSendZeroBuf;

  int _iServerNo;

public:
  MonitorLanClient();
  ~MonitorLanClient();

  void Start();
  void Stop();

  void SendCSMonitorToolDataUpdate(const BYTE byDataType, const int iDataValue);

private:
  virtual void OnEnterJoinServer();
  virtual void OnLeaveServer();

  virtual void OnRecv(Packet* pCPacket);
  virtual void OnSend(int iSendSize);

  virtual void OnWokerThreadBegin();
  virtual void OnWokerThreadEnd();

  virtual void OnError(int iErrorCode, WCHAR* szMsg);

  void LoadConfig();
  void NetworkInit();


  void CSMonitorToolReqLogin(Packet* pCPacket);

  void BatMasResServerOn(Packet* pCPacket);
  void mpSSMonitorDataUpdate(Packet* pCPacket, const BYTE byDataType, const int iDataValue);
};