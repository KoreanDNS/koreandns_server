#include "Pdh.h"
#include <stdio.h>
#include <strsafe.h>

#pragma comment(lib,"Pdh.lib")
Pdh::Pdh(WCHAR* ProcessName)
{
  _iNetworkEthernetCount = 0;

  PdhOpenQuery(NULL, NULL, &_cpuQuery);

  //PdhAddCounter(_cpuQuery, L"\\Processor(_Total)\\% Processor Time", NULL, &_aPdhHCounter[enCPU_TOTAL]);
  //PdhAddCounter(_cpuQuery, L"\\Processor(0)\\% Processor Time", NULL, &_aPdhHCounter[enCPU_CORE0]);
  //PdhAddCounter(_cpuQuery, L"\\Processor(1)\\% Processor Time", NULL, &_aPdhHCounter[enCPU_CORE1]);
  //PdhAddCounter(_cpuQuery, L"\\Processor(2)\\% Processor Time", NULL, &_aPdhHCounter[enCPU_CORE2]);
  //PdhAddCounter(_cpuQuery, L"\\Processor(3)\\% Processor Time", NULL, &_aPdhHCounter[enCPU_CORE3]);

  WCHAR szProcessName[256];

  wsprintf(szProcessName, L"\\Process(%s)\\%% User Time", ProcessName);
  PdhAddCounter(_cpuQuery, szProcessName, NULL, &_aPdhHCounter[enPROCESS_USERCPU]);

  wsprintf(szProcessName, L"\\Process(%s)\\%% Processor Time", ProcessName);
  PdhAddCounter(_cpuQuery, szProcessName, NULL, &_aPdhHCounter[enPROCESS_PROCESSORTIME]);

  wsprintf(szProcessName, L"\\Process(%s)\\Handle Count", ProcessName);
  PdhAddCounter(_cpuQuery, szProcessName, NULL, &_aPdhHCounter[enPROCESS_HANDLECOUNT]);

  wsprintf(szProcessName, L"\\Process(%s)\\Thread Count", ProcessName);
  PdhAddCounter(_cpuQuery, szProcessName, NULL, &_aPdhHCounter[enPROCESS_THREADCOUNT]);

  wsprintf(szProcessName, L"\\Process(%s)\\Virtual Bytes", ProcessName);
  PdhAddCounter(_cpuQuery, szProcessName, NULL, &_aPdhHCounter[enPROCESS_VIRTUALBYTES]);

  wsprintf(szProcessName, L"\\Process(%s)\\Private Bytes", ProcessName);
  PdhAddCounter(_cpuQuery, szProcessName, NULL, &_aPdhHCounter[enPROCESS_PRIVATEBYTES]);

  wsprintf(szProcessName, L"\\Process(%s)\\Working Set", ProcessName);
  PdhAddCounter(_cpuQuery, szProcessName, NULL, &_aPdhHCounter[enPROCESS_WORKINGSET]);

  wsprintf(szProcessName, L"\\Process(%s)\\Pool Nonpaged Bytes", ProcessName);
  PdhAddCounter(_cpuQuery, szProcessName, NULL, &_aPdhHCounter[enPROCESS_POOLNONPAGEDBYTES]);

  PdhAddCounter(_cpuQuery, L"\\Memory\\Available MBytes", NULL, &_aPdhHCounter[enMEMORY_AVAILABLEMBYTES]);
  PdhAddCounter(_cpuQuery, L"\\Memory\\Pool Nonpaged Bytes", NULL, &_aPdhHCounter[enMEMORY_POOLNONPAGEDBYTES]);
}

Pdh::~Pdh()
{
}

void Pdh::CollectQueryData()
{
  PdhCollectQueryData(_cpuQuery);
}

double Pdh::GetPdhFormattedCounterValue_double(enPDHHCOUNTER_TYPE pdhCounterType)
{
  PDH_FMT_COUNTERVALUE counterVal;
  PdhGetFormattedCounterValue(_aPdhHCounter[pdhCounterType], PDH_FMT_DOUBLE, NULL, &counterVal);
  return counterVal.doubleValue;
}

long Pdh::GetPdhFormattedCounterValue_long(enPDHHCOUNTER_TYPE pdhCounterType)
{
  PDH_FMT_COUNTERVALUE counterVal;
  PdhGetFormattedCounterValue(_aPdhHCounter[pdhCounterType], PDH_FMT_LONG, NULL, &counterVal);
  return counterVal.longValue;
}

void Pdh::NetworkEthernetInit()
{
  // PDH enum Object를 사용하는 방법.
  // 모든 이더넷 이름이 나오지만 실제 사용중인 이더넷, 가상이더넷 등등을 확인불가 함.
  //------------------------------------------------------------------------
  DWORD dwCounterSize = 0, dwInterfaceSize = 0;
  WCHAR* szCounters = NULL;
  WCHAR* szInterfaces = NULL;
  WCHAR* szCur = NULL;

  PdhEnumObjectItems(NULL, NULL, L"Network Interface", szCounters, &dwCounterSize, szInterfaces, &dwInterfaceSize, PERF_DETAIL_WIZARD, 0);

  szCounters = new WCHAR[dwCounterSize];
  szInterfaces = new WCHAR[dwInterfaceSize];

  //--------------------------------------------------------------------
  // 버퍼의 동적할당 후 다시 호출!
  //
  // szConters 와 szInterfaces 버퍼에는 여러개의 문자열이 쭉쭉쭉 들어온다. 2차원 배열도 아니고,
  // 그냥 NULL 포인터로 끝나는 문자열들이 dwCounterSize, dwInterfaceSize 길이만큼 줄줄이 들어있음.
  // 이를 문자열 단위로 끊어서 개수를 확인 해야 함. aaa\0bbb\0ccc\0ddd 이딴 식
  //-----------------------------------------------------------------------

  if (PdhEnumObjectItems(NULL, NULL, L"Network Interface", szCounters, &dwCounterSize, szInterfaces, &dwInterfaceSize, PERF_DETAIL_WIZARD, 0) != ERROR_SUCCESS)
  {
    delete[] szCounters;
    delete[] szInterfaces;
    return;
  }

  int iCnt = 0;
  szCur = szInterfaces;
  WCHAR szQuery[1024] = { 0, };

  //-----------------------------------------------------------
  // szInterfaces에서 문자열 단위로 끊으면서, 이름을 복사받는다.
  //-----------------------------------------------------------
  for (; *szCur != L'\0' && iCnt < dfPDH_ETHERNET_MAX; szCur += wcslen(szCur) + 1, iCnt++)
  {
    _EthernetStruct[iCnt]._bUse = true;
    _EthernetStruct[iCnt]._szName[0] = L'\0';

    wcscpy_s(_EthernetStruct[iCnt]._szName, szCur);

    szQuery[0] = L'\0';
    StringCbPrintf(szQuery, sizeof(WCHAR) * 1024, L"\\Network Interface(%s)\\Bytes Received/sec", szCur);
    PdhAddCounter(_cpuQuery, szQuery, NULL, &_EthernetStruct[iCnt]._pdh_Counter_Network_RecvBytes);

    szQuery[0] = L'\0';
    StringCbPrintf(szQuery, sizeof(WCHAR) * 1024, L"\\Network Interface(%s)\\Bytes Sent/Sec", szCur);
    PdhAddCounter(_cpuQuery, szQuery, NULL, &_EthernetStruct[iCnt]._pdh_Counter_Network_SendBytes);
    _iNetworkEthernetCount++;
  }
}

void Pdh::GetNetworkBytes_double(double* pdNetworkRecvBytes, double* pdNetworkSendBytes)
{
  //////////////////////////////////////////////////
  // 위에서 만들어진

  //PDH 카운터를 다른 PDH 카운터와 같은 방법으로 사용 해주면 됨.
  //---------------------------------------------------------------
  // 이더넷 개수만큼 돌면서 총 합을 뽑음.
  //---------------------------------------------------------------
  double pdh_value_Network_RecvBytes = 0; // 총 Recv Bytes 모든 이더넷의 Recv 수치 합산
  double pdh_value_Network_SendBytes = 0; // 총 Send Bytes 모든 이더넷의 Send 수치 합산

  PDH_FMT_COUNTERVALUE counterVal;
  for (int iCnt = 0; iCnt<_iNetworkEthernetCount; iCnt++)
  {
    if (_EthernetStruct[iCnt]._bUse)
    {
      PDH_STATUS Status = PdhGetFormattedCounterValue(_EthernetStruct[iCnt]._pdh_Counter_Network_RecvBytes, PDH_FMT_DOUBLE, NULL, &counterVal);
      if (0 == Status) pdh_value_Network_RecvBytes += counterVal.doubleValue;
      Status = PdhGetFormattedCounterValue(_EthernetStruct[iCnt]._pdh_Counter_Network_SendBytes, PDH_FMT_DOUBLE, NULL, &counterVal);
      if (0 == Status) pdh_value_Network_SendBytes += counterVal.doubleValue;
    }
  }

  *pdNetworkRecvBytes = pdh_value_Network_RecvBytes;
  *pdNetworkSendBytes = pdh_value_Network_SendBytes;
}

void Pdh::GetNetworkBytes_long(long* plNetworkRecvBytes, long* plNetworkSendBytes)
{
  //////////////////////////////////////////////////
  // 위에서 만들어진

  //PDH 카운터를 다른 PDH 카운터와 같은 방법으로 사용 해주면 됨.
  //---------------------------------------------------------------
  // 이더넷 개수만큼 돌면서 총 합을 뽑음.
  //---------------------------------------------------------------
  long pdh_value_Network_RecvBytes = 0; // 총 Recv Bytes 모든 이더넷의 Recv 수치 합산
  long pdh_value_Network_SendBytes = 0; // 총 Send Bytes 모든 이더넷의 Send 수치 합산

  PDH_FMT_COUNTERVALUE counterVal;
  for (int iCnt = 0; iCnt<_iNetworkEthernetCount; iCnt++)
  {
    if (_EthernetStruct[iCnt]._bUse)
    {
      PDH_STATUS Status = PdhGetFormattedCounterValue(_EthernetStruct[iCnt]._pdh_Counter_Network_RecvBytes, PDH_FMT_LONG, NULL, &counterVal);
      if (0 == Status) pdh_value_Network_RecvBytes += counterVal.longValue;
      Status = PdhGetFormattedCounterValue(_EthernetStruct[iCnt]._pdh_Counter_Network_SendBytes, PDH_FMT_LONG, NULL, &counterVal);
      if (0 == Status) pdh_value_Network_SendBytes += counterVal.longValue;
    }
  }

  *plNetworkRecvBytes = pdh_value_Network_RecvBytes;
  *plNetworkSendBytes = pdh_value_Network_SendBytes;
}
