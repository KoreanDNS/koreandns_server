#pragma once
#include <Windows.h>
#include <mysql.h>
#include "mysql/include/errmsg.h"
#include "CDBConnector.h"
#include "MemoryPool_mail.h"
#include "ListStackLF.h"
#include "Parser.h"

class CDBConnectorTLS
{
private:
  ////////////////////////////
  // 환경설정 파일
  ////////////////////////////
  struct stLOAD_INFO
  {
    WCHAR		_szDBIP[16];
    WCHAR		_szDBUser[64];
    WCHAR		_szDBPassword[64];
    WCHAR		_szDBName[64];
    int			_iDBPort;
  };

  //DBConnect TLS
  DWORD _dwTlsIndex;
  ListStackLF<CDBConnector*> _CDBStackList;
  CMemoryPool<CDBConnector> _CDBConnecterMemoryPool;

  static stLOAD_INFO _LoadInfo;

  static CDBConnectorTLS* _pSingletonCDBConnectorTLS;

public:
  CDBConnectorTLS();
  CDBConnectorTLS(WCHAR* szAreaName);
  virtual		~CDBConnectorTLS();

  static CDBConnectorTLS* GetSingleton();
  void Release();

  static void LoadConfig(WCHAR* szDBIP, int iDBPort, WCHAR* szDBUser, WCHAR* szDBPassword, WCHAR* szDBName);

  //////////////////////////////////////////////////////////////////////
  // MySQL DB 연결
  //////////////////////////////////////////////////////////////////////
  bool		Connect(void);

  //////////////////////////////////////////////////////////////////////
  // MySQL DB 끊기
  //////////////////////////////////////////////////////////////////////
  bool		Disconnect(void);

  //////////////////////////////////////////////////////////////////////
  // 쿼리 날리기
  //////////////////////////////////////////////////////////////////////
  int ReadDB(const WORD wType, VOID* pIn, VOID* pOut);

  WCHAR* GetLastErrorMsg();
  int GetLastError();
};