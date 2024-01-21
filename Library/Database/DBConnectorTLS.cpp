#include "CDBConnectorTLS.h"
#include <stdio.h>
#include <Strsafe.h>
#include <wchar.h>

#include "CommonProtocol.h"

#pragma comment(lib, "mysql/lib/libmysql.lib") // DLL 버전
#pragma comment(lib, "Winmm.lib")

CDBConnectorTLS* CDBConnectorTLS::_pSingletonCDBConnectorTLS;
CDBConnectorTLS::stLOAD_INFO CDBConnectorTLS::_LoadInfo;

CDBConnectorTLS::CDBConnectorTLS()
{
  _dwTlsIndex = TlsAlloc();
}

CDBConnectorTLS::CDBConnectorTLS(WCHAR* szAreaName)
{
  _dwTlsIndex = TlsAlloc();  
  CDBConnector* pCDBConnecter;
  pCDBConnecter = _CDBConnecterMemoryPool.Alloc();
  _CDBStackList.push(pCDBConnecter);
  TlsSetValue(_dwTlsIndex, (LPVOID)pCDBConnecter);
}

CDBConnectorTLS::~CDBConnectorTLS()
{
  CDBConnector* pCDBConnecter;
  while (_CDBStackList.pop(&pCDBConnecter))
  {
    pCDBConnecter->Disconnect();
    _CDBConnecterMemoryPool.Free(pCDBConnecter);
  }
}

CDBConnectorTLS* CDBConnectorTLS::GetSingleton()
{
  // 아직 생성이 되어 있지 않으면 생성한다.
  if (NULL == _pSingletonCDBConnectorTLS)
    _pSingletonCDBConnectorTLS = new CDBConnectorTLS;

  return _pSingletonCDBConnectorTLS;
}

void CDBConnectorTLS::Release()
{
  if (_pSingletonCDBConnectorTLS)
    delete _pSingletonCDBConnectorTLS;

  _pSingletonCDBConnectorTLS = NULL;
}

bool CDBConnectorTLS::Connect(void)
{
  CDBConnector* pCDBConnecter = (CDBConnector*)TlsGetValue(_dwTlsIndex);
  if (!pCDBConnecter)
  {
    pCDBConnecter = _CDBConnecterMemoryPool.Alloc();
    pCDBConnecter->LoadConfig(&_LoadInfo);
    _CDBStackList.push(pCDBConnecter);
    TlsSetValue(_dwTlsIndex, (LPVOID)pCDBConnecter);
  }

  int iRetry = 5;
  while (!pCDBConnecter->Connect())
  {
    if (iRetry < 0)
      exit(-1);
    iRetry--;
  }

  return true;
}

bool CDBConnectorTLS::Disconnect(void)
{
  //DB 연결닫기
  CDBConnector* pCDBConnecter = (CDBConnector*)TlsGetValue(_dwTlsIndex);
  if (!pCDBConnecter)
    exit(-1);

  TlsSetValue(_dwTlsIndex, NULL);

  pCDBConnecter->Disconnect();
  _CDBConnecterMemoryPool.Free(pCDBConnecter);

  return true;
}

int CDBConnectorTLS::ReadDB(const WORD wType, VOID* pIn, VOID* pOut)
{
  CDBConnector* pCDBConnecter = (CDBConnector*)TlsGetValue(_dwTlsIndex);
  if (!pCDBConnecter)
  {
    pCDBConnecter = _CDBConnecterMemoryPool.Alloc();
    _CDBStackList.push(pCDBConnecter);
    pCDBConnecter->LoadConfig(&_LoadInfo);
    pCDBConnecter->Connect();
    TlsSetValue(_dwTlsIndex, (LPVOID)pCDBConnecter);
  }
  return pCDBConnecter->ReadDB(wType, pIn, pOut);
}

void CDBConnectorTLS::LoadConfig(WCHAR* szDBIP, int iDBPort, WCHAR* szDBUser, WCHAR* szDBPassword, WCHAR* szDBName)
{
  wmemcpy(_LoadInfo._szDBIP, szDBIP, sizeof(_LoadInfo._szDBIP)/sizeof(WCHAR));
  wcscpy_s(_LoadInfo._szDBUser, sizeof(_LoadInfo._szDBUser)/sizeof(WCHAR), szDBUser);
  wcscpy_s(_LoadInfo._szDBPassword, sizeof(_LoadInfo._szDBPassword) / sizeof(WCHAR), szDBPassword);
  wcscpy_s(_LoadInfo._szDBName, sizeof(_LoadInfo._szDBName) / sizeof(WCHAR), szDBName);
  _LoadInfo._iDBPort = iDBPort;
}

int CDBConnectorTLS::GetLastError()
{
  CDBConnector* pCDBConnecter = (CDBConnector*)TlsGetValue(_dwTlsIndex);
  return pCDBConnecter->GetLastError();
}

WCHAR* CDBConnectorTLS::GetLastErrorMsg()
{
  CDBConnector* pCDBConnecter = (CDBConnector*)TlsGetValue(_dwTlsIndex);
  return pCDBConnecter->GetLastErrorMsg();
}