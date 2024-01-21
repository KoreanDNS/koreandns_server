#include "stdafx.h"

#include <cstdio>
#include <Windows.h>
#include <ctime>

#include "Profiling.h"

#define df_NAME_LEN 256
#define df_PROFILING_SIZE_MAX 30

typedef struct _PROFILING
{
	_PROFILING()
	{
		_TotalTime = 0;
		_call = 0;
		_Min[0] = 0x7fffffffffffffff; //가장 작은 값을 찾기 위해서 가장 높은 값으로 셋팅
		_Max[0] = 0;
		_Name[0] = '\0';
		_StartTime = { 0 };
	}
	__int64 _TotalTime;
	__int64 _call; //호출 카운트
	__int64 _Min[2];
	__int64 _Max[2];
	char _Name[df_NAME_LEN];
	LARGE_INTEGER _StartTime;
} PROFILING;

LARGE_INTEGER g_Freq;
DWORD g_dwIndex;

class CInit
{
public:
	CInit()
	{
		QueryPerformanceFrequency(&g_Freq); //진동수(진동 폭) 컴퓨터 부팅 시 정해짐
		g_dwIndex = TlsAlloc();
	}
	~CInit() { TlsFree(g_dwIndex); }
};

CInit g_CInit;
LONG g_ProfilingIndex = -1;
PROFILING Profiling[30][df_PROFILING_SIZE_MAX];
DWORD g_dwThreadID[30];

void ProfileInit()
{
	LONG lIndex = InterlockedIncrement(&g_ProfilingIndex);
	g_dwThreadID[lIndex] = GetCurrentThreadId();
	TlsSetValue(g_dwIndex, (LPVOID)&Profiling[lIndex]);
}

void Begin(const char* Name)
{
	PROFILING* pProfiling = (PROFILING*)TlsGetValue(g_dwIndex);
	if (!pProfiling)
	{
		ProfileInit();
		pProfiling = (PROFILING*)TlsGetValue(g_dwIndex);
	}

	//현재 내가 사용하고 있는 방이 있는지 확인
	int i;
	for (i = 0; i < df_PROFILING_SIZE_MAX; i++)
	{
		if ('\0' == pProfiling[i]._Name[0])         break; //빈방 찾기
		if (0 == strcmp(pProfiling[i]._Name, Name)) break; //End가 돌고 나서 다시 그 방을 만났을 경우
	}

	//가득 찼으면
	if (df_PROFILING_SIZE_MAX == i)
		throw;

	//에러 처리 [ Begin 2번 이상 호출 되었을 시 ]
	if (pProfiling[i]._StartTime.QuadPart)
		throw;

	//할당이 안되었으면 할당
	if ('\0' == pProfiling[i]._Name[0])
		strncpy_s(pProfiling[i]._Name, Name, strlen(Name));

	(pProfiling[i]._call)++;

	QueryPerformanceCounter(&pProfiling[i]._StartTime);
}

void End(const char* Name)
{
	PROFILING* pProfiling = (PROFILING*)TlsGetValue(g_dwIndex);
	if (!pProfiling)
		return;

	LARGE_INTEGER iEndTime;
	QueryPerformanceCounter(&iEndTime);

	int i;
	for (i = 0; i < df_PROFILING_SIZE_MAX; i++)
	{
		if (0 == strcmp(Name, pProfiling[i]._Name))
			break;
	}

	//찾지 못한 경우
	if (df_PROFILING_SIZE_MAX == i)
		throw;

	//End가 두번 호출되었을 경우 또는 Begin() 함수를 호출 안한 경우
	if (0 == pProfiling[i]._StartTime.QuadPart)
		throw;

	__int64 iDelta = iEndTime.QuadPart - pProfiling[i]._StartTime.QuadPart;


	if (pProfiling[i]._Max[0] < iDelta)
	{
		pProfiling[i]._Max[1] = pProfiling[i]._Max[0];
		pProfiling[i]._Max[0] = iDelta;
	}
	if (iDelta < pProfiling[i]._Min[0])
	{
		pProfiling[i]._Min[1] = pProfiling[i]._Min[0];
		pProfiling[i]._Min[0] = iDelta;
	}

	pProfiling[i]._TotalTime += iDelta;
	pProfiling[i]._StartTime.QuadPart = 0;
}

void ProfileSave(void)
{
	FILE* fpFile = NULL;
	while (1)
	{
		fopen_s(&fpFile, "ProFileing.txt", "a");
		if (fpFile)
			break;
	}

	fprintf(fpFile, "    ThreadID  |           Name  |       Average  |           Min  |           Max  |      Call | \n");

	int iProfilingIndex = g_ProfilingIndex + 1;
	for (int iIndex = 0; iIndex < iProfilingIndex; iIndex++)
	{
		PROFILING* pProfiling = Profiling[iIndex];
		if (!pProfiling)
			goto PROFILESAVE_END;

		fprintf(fpFile, "------------------------------------------------------------------------------------------------ \n");
		for (int i = 0; i < df_PROFILING_SIZE_MAX; i++)
		{
			if ('\0' == pProfiling[i]._Name[0])
				break;

			/*if (0 != pProfiling[i]._StartTime.QuadPart)
			continue;*/

			if (0x7fffffffffffffff == pProfiling[i]._Min[1]) pProfiling[i]._Min[1] = pProfiling[i]._Min[0];
			if (0 == pProfiling[i]._Max[1])                  pProfiling[i]._Max[1] = pProfiling[i]._Max[0];

			if (2 < pProfiling[i]._call)
			{
				pProfiling[i]._TotalTime -= pProfiling[i]._Min[0];
				pProfiling[i]._TotalTime -= pProfiling[i]._Max[0];

				pProfiling[i]._call -= 2;
			}

			//평균이라던지 시간 계산
			double dAverage = ((pProfiling[i]._TotalTime / (double)pProfiling[i]._call) / (double)g_Freq.QuadPart) * (double)1000000;
			double dMin = (pProfiling[i]._Min[1] / (double)g_Freq.QuadPart) * (double)1000000;
			double dMax = (pProfiling[i]._Max[1] / (double)g_Freq.QuadPart) * (double)1000000;

			fprintf(fpFile, "%13u | %15s | %12.4lf㎲ | %12.4lf㎲ | %12.4lf㎲ | %9lld \n", g_dwThreadID[iIndex], pProfiling[i]._Name, dAverage, dMin, dMax, pProfiling[i]._call);
		}
	}
	fprintf(fpFile, "\n");
PROFILESAVE_END:
	fclose(fpFile);
}