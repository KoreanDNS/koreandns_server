#include "CDBConnector.h"
#include <stdio.h>
#include <Strsafe.h>
#include <wchar.h>

#include "CommonProtocol.h"

#pragma comment(lib, "mysql/lib/libmysql.lib") // DLL 버전
#pragma comment(lib, "Winmm.lib")

CDBConnector::CDBConnector()
{
  _pMySQL = NULL;
}

CDBConnector::CDBConnector(WCHAR* szAreaName)
{
  //InitializeSRWLock(&_DBSRWLock);
  _pMySQL = NULL;
  
  /*int iRetry = 5;
  while (!Connect())
  {
    if (iRetry < 0)
      exit(-1);
    iRetry--;
  }
  Disconnect();*/
}

CDBConnector::CDBConnector(WCHAR *szDBIP, WCHAR *szUser, WCHAR *szPassword, WCHAR *szDBName, int iDBPort)
{
  _pMySQL = NULL;
  wcscpy_s(_szDBIP, szDBIP);
  wcscpy_s(_szDBUser, szUser);
  wcscpy_s(_szDBPassword, szPassword);
  wcscpy_s(_szDBName, szDBName);
  _iDBPort = iDBPort;

  //Connect();
}

CDBConnector::~CDBConnector()
{

}

void CDBConnector::LoadConfig(void* pLoadInfo)
{
  stLOAD_INFO* pLoad = (stLOAD_INFO*)pLoadInfo;
  wmemcpy_s(_szDBIP, 16, pLoad->_szDBIP, 16);
  _iDBPort = pLoad->_iDBPort;
  wmemcpy_s(_szDBUser, 64, pLoad->_szDBUser, 64);
  wmemcpy_s(_szDBPassword, 64, pLoad->_szDBPassword, 64);
  wmemcpy_s(_szDBName, 64, pLoad->_szDBName, 64);
}

bool CDBConnector::Connect(void)
{
  if (_pMySQL)
    return true;

  // 초기화
  mysql_init(&_MySQL);
  
  char szDBIP[16];
  char szDBUser[64];
  char szDBPassword[64];
  char szDBName[64];

  UTF16toMultiByte(_szDBIP, szDBIP, sizeof(szDBIP));
  UTF16toMultiByte(_szDBUser, szDBUser, sizeof(szDBUser));
  UTF16toMultiByte(_szDBPassword, szDBPassword, sizeof(szDBPassword));
  UTF16toMultiByte(_szDBName, szDBName, sizeof(szDBName));

  // DB연결
  while ( !(_pMySQL = mysql_real_connect(&_MySQL, szDBIP, szDBUser, szDBPassword, szDBName, _iDBPort, (char*)NULL, 0)) )
  {
    SaveLastError();
    return false;
  }

  //한글 사용을 위해 추가.
  mysql_set_character_set(_pMySQL, "utf8");

  return true;
}

bool CDBConnector::Disconnect(void)
{
  //DB 연결닫기
  if (NULL != _pMySQL)
    mysql_close(_pMySQL);

  _pMySQL = NULL;
  return true;
}

bool CDBConnector::Query(WCHAR *szStringFormat, ...)
{
  //MYSQL_ROW sql_row;
  int query_stat;

  //mysql_query(connection, "set session character_set_connection=euckr;");
  //mysql_query(connection, "set session character_set_results=euckr;");
  //mysql_query(connection, "set session character_set_client=euckr;");

  //Select 쿼리문
  va_list ArgList;
  
  va_start(ArgList, szStringFormat);
  WCHAR szFormat[1024];
  StringCchVPrintf(szFormat, 1024, szStringFormat, ArgList);

  va_end(ArgList);

  //유니코드16 -> 멀티바이트로 변경
  char szQuery[1024];
  UTF16toMultiByte(szFormat, szQuery, 1024);

  int iCount = 0;
  while ( query_stat = mysql_query(_pMySQL, szQuery) )
  {
    SaveLastError();
    if (_iLastError == CR_SOCKET_CREATE_ERROR ||
      _iLastError == CR_CONNECTION_ERROR ||
      _iLastError == CR_CONN_HOST_ERROR ||
      _iLastError == CR_SERVER_GONE_ERROR ||
      _iLastError == CR_TCP_CONNECTION ||
      _iLastError == CR_SERVER_HANDSHAKE_ERR ||
      _iLastError == CR_SERVER_LOST ||
      _iLastError == CR_INVALID_CONN_HANDLE)
    {
      if (5 < iCount)
        return false;

      Connect();
      iCount++;
    }
    else return false;
  }

  //InterlockedIncrement((unsigned long*)&_iDBSuccessCnt);

  //결과 출력
  _pSqlResult = mysql_use_result(_pMySQL);
  return true;
}

bool CDBConnector::Query_Save(WCHAR *szStringFormat, ...)
{
  int query_stat;

  //mysql_query(connection, "set session character_set_connection=euckr;");
  //mysql_query(connection, "set session character_set_results=euckr;");
  //mysql_query(connection, "set session character_set_client=euckr;");

  //Select 쿼리문
  va_list ArgList;

  va_start(ArgList, szStringFormat);
  WCHAR szFormat[1024];
  StringCchVPrintf(szFormat, 1024, szStringFormat, ArgList);

  va_end(ArgList);

  //유니코드16 -> 멀티바이트로 변경
  char szQuery[1024];
  UTF16toMultiByte(szFormat, szQuery, 1024);

  query_stat = mysql_query(_pMySQL, szQuery);
  if (query_stat)
  {
    SaveLastError();
    return false;
  }


  //InterlockedIncrement((unsigned long*)&_iDBSuccessCnt);

  //결과 출력
  if (FetchRow())
    FreeResult();

  return true;
}

MYSQL_ROW	CDBConnector::FetchRow(void)
{
  return mysql_fetch_row(_pSqlResult);
}

void CDBConnector::FreeResult(void)
{
  mysql_free_result(_pSqlResult);
}

void CDBConnector::SaveLastError(void)
{
  _iLastError = mysql_errno(&_MySQL);
  MultiBytetoUTF16(mysql_error(&_MySQL), _szLastErrorMsg, 128);
  //printf("Mysql query error : %s ErrorNo [%d] \n", mysql_error(&_MySQL), _iLastError);
}

void CDBConnector::UTF16toMultiByte(const WCHAR* szText, char* szBuff, int iBuffLen)
{
  int iRe = WideCharToMultiByte(CP_UTF8, 0, szText, (int)wcslen(szText), szBuff, iBuffLen, NULL, NULL);
  if (iRe < iBuffLen)
    szBuff[iRe] = '\0';
}

void CDBConnector::MultiBytetoUTF16(const char* szText, WCHAR* szBuff, int iBuffLen)
{
  int iRe = MultiByteToWideChar(CP_UTF8, 0, szText, (int)strlen(szText), szBuff, iBuffLen);
  if (iRe < iBuffLen)
    szBuff[iRe] = '\0';
}

int CDBConnector::ReadDB(WORD wType, VOID* pIn, VOID* pOut)
{
  DBINFO* DBInfo = ((DBINFO*)pIn);
  switch (wType)
  {
  case READ_LOGIN:
    if (Query(L"select * from v_account where accountno = %I64d", DBInfo->_i64AccountNo))
    {
      MYSQL_ROW sql_row = FetchRow();
      if (NULL == sql_row)
        return dfLOGIN_STATUS_ACCOUNT_MISS;

      INT64 i64AccountNo = _atoi64(sql_row[0]);
      //더미가 아니라면 1 ~999, 999
      if (1000000 < i64AccountNo)
      {
        //세션키 비교
        if (memcmp(sql_row[3], DBInfo->_szSessionKey, 64))
          return dfLOGIN_STATUS_NONE;
      }

      MultiBytetoUTF16(sql_row[1], ((DBINFO*)pOut)->_szID, 20);
      MultiBytetoUTF16(sql_row[2], ((DBINFO*)pOut)->_szNickname, 20);
      FreeResult();
    }
    break;
  case MATCH_REFRESH:
    if (!Query(L"update server set connectuser = %d, heartbeat=now() where serverno=%d", DBInfo->_i64ConnectUser, DBInfo->_iServerNo))
      return dfLOGIN_STATUS_NOSERVER;
    break;
  case MATCH_INIT:
    if (!Query(L"insert into server(serverno, ip, port, connectuser) values(%d, '%s', %d, %d) on duplicate key update ip='%s', port=%d, connectuser=%d, heartbeat=now()", DBInfo->_iServerNo, DBInfo->_pServerIP, DBInfo->_iServerPort, DBInfo->_i64ConnectUser, DBInfo->_pServerIP, DBInfo->_iServerPort, DBInfo->_i64ConnectUser))
      return dfLOGIN_STATUS_NOSERVER;
    break;
  default:
    break;
  }

  return dfLOGIN_STATUS_OK;
}