#include <stdio.h>
#include <WinSock2.h>
#include <WS2tcpip.h>
#include <Windows.h>
#include "SystemLog.h"

#pragma comment (lib, "ws2_32.lib")

#define dfSTATUS_OK            0
#define dfSTATUS_CONNECT_FAIL -1
#define dfSTATUS_SEND_FAIL    -2
#define dfSTATUS_RECV_FAIL    -3

int g_iRetryCount = 10;

void HTTPSetRetryCount(const int iRetryCount)
{
  g_iRetryCount = iRetryCount;
}


SOCKET Connect(const WCHAR* pchHost, const int iPort)
{
  //WSADATA WSAData;
  //if (0 != WSAStartup(MAKEWORD(2,2), &WSAData) )
  //{
  //  printf("wsastartup fail \n");
  //  //에러코드 정의..

  //  return -1;
  //}

  //소켓 생성
  SOCKET sock = socket(AF_INET, SOCK_STREAM, 0);
  if (INVALID_SOCKET == sock)
    goto CONNECT_ERROR;

  //소켓을 논블럭 소켓으로 변경
  u_long on = 1;
  if ( SOCKET_ERROR == ioctlsocket(sock, FIONBIO, &on) )
    goto CONNECT_ERROR;
  
  //주소 구조체에 정보 기입
  SOCKADDR_IN SockAddr;
  memset(&SockAddr, 0, sizeof(SockAddr));

  SockAddr.sin_family = AF_INET;
  InetPton(AF_INET, pchHost, &SockAddr.sin_addr);
  SockAddr.sin_port = htons(iPort);

  if (SOCKET_ERROR == connect(sock, (SOCKADDR*)&SockAddr, sizeof(SockAddr)) )
  {
    if (WSAEWOULDBLOCK != WSAGetLastError())
      goto CONNECT_ERROR;
  }

  //select 모델로 connect시 0.5초 ~ 1초사이에 반응이 있는지 확인한다.
  FD_SET WriteSet;
  timeval TimeVal;
  TimeVal.tv_sec = 1;
  TimeVal.tv_usec = 500000; //마이크로 세컨드 (백만이 1초) 0.5초

  FD_ZERO(&WriteSet);
  FD_SET(sock, &WriteSet);

  const int iRetval = select(0, NULL, &WriteSet, NULL, &TimeVal); //0.5초 사이에 반응이 있었는지 확인한다.
  if (0 == iRetval || SOCKET_ERROR == iRetval)
    goto CONNECT_ERROR;

  if ( !FD_ISSET(sock, &WriteSet) )
    goto CONNECT_ERROR;
  
  // 연결 성공되었으면 이제 데이터를 보낼 수 있게 되었다.
  // 소켓을 다시 블럭 소켓으로 변경(작업을 편하게 하기 위해서...)
  on = 0;
  if ( SOCKET_ERROR == ioctlsocket(sock, FIONBIO, &on) )
    goto CONNECT_ERROR;

  int nTimeOutValue = 10000;
  setsockopt(sock, SOL_SOCKET, SO_RCVTIMEO, (const char*)&nTimeOutValue, sizeof(nTimeOutValue));

  return sock;

CONNECT_ERROR:
  //WSACleanup();
  return dfSTATUS_CONNECT_FAIL;
}

int Recv(SOCKET sock, char* pRecvData, char* pRequestMsg)
{
  char recvBuf[10000];
  char* pRecvBuf = recvBuf;

  int iRecvTotal = 10000;
  int iRecvLen = 0;

  char* pTemp = NULL;
  char* pBody = NULL;

  int iCode = 0;
  int iContentLength = 0;

  //서버쪽 결과 메시지 받기
  while (iRecvLen = recv(sock, pRecvBuf, iRecvTotal, 0))
  {
    if (SOCKET_ERROR == iRecvLen)
    {
      if (WSAETIMEDOUT == WSAGetLastError())
        SYSTEM_LOG(L"HTTP_TIMEOUT", SystemLog::LEVEL_ERROR, L"TIME_OUT");
      return dfSTATUS_RECV_FAIL;
    }

    iRecvTotal -= iRecvLen;
    //파일을 다 받을때 까지 무한 루프를 돌아야 한다.
    //1. 스테이스 코드 찾고
    char* pCode = strchr(pRecvBuf, ' ');
    if (NULL != pCode)
    {
      pCode++;
      pTemp = pCode;
      pCode = strchr(pCode, ' ');
      *pCode = '\0';
      if (0 == iCode)
        iCode = atoi(pTemp);
      *pCode = ' ';
    }

    //2. 컨텐츠 길이 찾고
    pCode = strstr(pCode, "Content-Length: ");
    if (NULL != pCode)
    {
      pCode += 16;
      pTemp = strchr(pCode, '\r');
      *pTemp = '\0';
      iContentLength = atoi(pCode);
      *pTemp = '\r';
    }

    //3. 바디 부분을 찾아야 한다.
    //컨텐츠 길이 보고 0이면 굳이 찾을 필요가 없다.
    if (iContentLength)
    {
      if (NULL == pBody)
      {
        pCode = strstr(pCode, "\r\n\r\n");
        pCode += 4;
        pBody = pCode;
      }
    }

    pRecvBuf += iRecvLen;
  }
  
  if (NULL != pBody)
    memcpy(pRecvData, pBody, iContentLength);

  pRecvData[iContentLength] = '\0';

  if (NULL == strstr(pRecvData, "\"result\":1"))
  {
    if (strstr(pRecvData, "\"result\":-110") || 0 == iContentLength)
      return dfSTATUS_RECV_FAIL;

    WCHAR szHTTPMsg[1024];
    int iLen = MultiByteToWideChar(CP_UTF8, 0, pRecvData, (int)strlen(pRecvData), szHTTPMsg, 1024);
    szHTTPMsg[iLen] = '\0';

    WCHAR szRequestMsg[1024];
    int iRequestLen = MultiByteToWideChar(CP_UTF8, 0, pRequestMsg, (int)strlen(pRequestMsg), szRequestMsg, 1024);
    szRequestMsg[iRequestLen] = '\0';

    SYSTEM_LOG(L"HTTP_ERROR", SystemLog::LEVEL_ERROR, L"SendMsg: %s HTTP : %s", szRequestMsg, szHTTPMsg);
  }

  return dfSTATUS_OK;
}

int HttpRequest(const WCHAR* pszHost, const int iPort, const WCHAR* pszPath, const char* pszPostData, char* pszRecvData)
{
  int iStatus = dfSTATUS_OK;
  //유니코드 [호스트, 경로]를 UTF8로 변환
  char szHost[1024];
  int iLen = WideCharToMultiByte(CP_UTF8, 0, pszHost, (int)wcslen(pszHost), szHost, 1024, NULL, NULL);
  szHost[iLen] = '\0';

  char szPath[1024];
  iLen = WideCharToMultiByte(CP_UTF8, 0, pszPath, (int)wcslen(pszPath), szPath, 1024, NULL, NULL);
  szPath[iLen] = '\0';

  //gethostname(chHost, strlen(chHost));
  ////////////////////////////////////////////////////////////
  //
  //  HTTP 리퀘스트 메시지 만들기
  //
  ////////////////////////////////////////////////////////////
  /*
  $out = "$type ".$parts['path']." HTTP/1.1\r\n";
  $out. = "Host: ".$parts['host']."\r\n";
  $out. = "Content-Type: application/x-WWW-form-urlencoded\r\n";
  $out. = "Content-Length:".$ContensLength."\r\n";
  $out. = "Connection: Close\r\n\r\n";
  */

  char chRequestMsg[10000];
  const int iContentLength = (int)strlen(pszPostData);
  sprintf_s(chRequestMsg, "POST %s HTTP/1.1\r\nHost: %s:%d\r\nContent-Type: application/x-WWW-form-urlencoded\r\nContent-Length:%d\r\nConnection: Close\r\n\r\n%s",
    szPath, szHost, iPort, iContentLength, pszPostData);

  int iReTry = g_iRetryCount;
  while (iReTry--)
  {
    //connect 시도
    SOCKET sock = Connect(pszHost, iPort);
    if (dfSTATUS_CONNECT_FAIL == sock)
    {
      iStatus = dfSTATUS_CONNECT_FAIL;
    }
    else
    {
      int iSendLen = send(sock, chRequestMsg, (int)strlen(chRequestMsg), 0);
      if (SOCKET_ERROR == iSendLen)
      {
        iStatus = dfSTATUS_SEND_FAIL;
      }
      else
      {
        iStatus = Recv(sock, pszRecvData, chRequestMsg);
      }
      //WSACleanup();
    }
    closesocket(sock);

    if (0 == iStatus)
      break;
  }

  return iStatus;
}