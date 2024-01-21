#pragma once
#include <Pdh.h>

#define dfPDH_COUNTMAX 15
#define dfPDH_ETHERNET_MAX 5

class Pdh
{
public:
	enum enPDHHCOUNTER_TYPE
	{
		enCPU_TOTAL,
		enCPU_CORE0,
		enCPU_CORE1,
		enCPU_CORE2,
		enCPU_CORE3,
		enPROCESS_USERCPU,
		enPROCESS_PROCESSORTIME,
		enPROCESS_HANDLECOUNT,
		enPROCESS_THREADCOUNT,
		enPROCESS_VIRTUALBYTES,
		enPROCESS_PRIVATEBYTES,
		enPROCESS_WORKINGSET,
		enPROCESS_POOLNONPAGEDBYTES,
		enMEMORY_AVAILABLEMBYTES,
		enMEMORY_POOLNONPAGEDBYTES
	};

private:
	PDH_HQUERY _cpuQuery;
	PDH_HCOUNTER _aPdhHCounter[dfPDH_COUNTMAX];

	//---------------------------------------------------------
	// 이더넷 하나에 대한 Send, Recv PDH 쿼리 정보.
	//---------------------------------------------------------
	struct stETHERNET
	{
		bool _bUse;
		WCHAR _szName[128];

		PDH_HCOUNTER _pdh_Counter_Network_RecvBytes;
		PDH_HCOUNTER _pdh_Counter_Network_SendBytes;
	};

	stETHERNET _EthernetStruct[dfPDH_ETHERNET_MAX]; //랜카드 별 PDH 정보
	int _iNetworkEthernetCount;

public:
	Pdh(char* ProcessName);
	~Pdh();

	void CollectQueryData();
	double GetPdhFormattedCounterValue_double(enPDHHCOUNTER_TYPE pdhCounterType);
	long GetPdhFormattedCounterValue_long(enPDHHCOUNTER_TYPE pdhCounterType);
	void NetworkEthernetInit();
	void GetNetworkBytes_double(double* pdNetworkRecvBytes, double* pdNetworkSendBytes);
	void GetNetworkBytes_long(long* plNetworkRecvBytes, long* plNetworkSendBytes);
};