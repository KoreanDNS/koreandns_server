#include "stdafx.h"

#include <windows.h>
#include "SystemLog.h"

#if 0
#pragma comment(lib, "ws2_32")
#pragma comment(lib, "Winmm.lib")

#include <iostream>
#include <Windows.h>
#include <process.h>
#include <map>
#include <time.h>

#include "Profiling.h"
//#include "CrashDump.h"
#include "ObjectPoolTLS.h"

using std::map;
using std::pair;

long g_order = 0;
int g_TEST_Count = 10000;

struct Test_Struct
{
	unsigned long long AA;
	unsigned long long BB;
};
SRWLOCK lock;
HANDLE hEvent;

KoreanDNS::ObjectPoolTLS<Test_Struct> TLSMemPool_Test;

unsigned _stdcall TLSMemPoolthread(void* pParam)
{
	int TestCount = g_TEST_Count;

	Test_Struct** Test = new Test_Struct * [TestCount];
	DWORD ThreadID = GetCurrentThreadId();

	DWORD retval = WaitForSingleObject(hEvent, INFINITE);

	for (int x = 0; x < TestCount; ++x)
	{
		for (int i = 0; i < TestCount; ++i)
		{
			Begin("TLSMempool_Alloc");
			//Begin("Alloc");
			Test[i] = TLSMemPool_Test.Alloc();
			//End("Alloc");
			End("TLSMempool_Alloc");
		}

		for (int i = 0; i < TestCount; ++i)
		{
			Begin("TLSMempool_Free");
			//Begin("Free");
			TLSMemPool_Test.Free(Test[i]);
			//End("Free");
			End("TLSMempool_Free");
		}
	}

	return 0;
}


int main()
{
	timeBeginPeriod(1);
	//   ProFileInit::ProFileInit();

	int Thread_Count = 4;

	int TestCase = 3;

	hEvent = CreateEvent(NULL, TRUE, FALSE, NULL);

	HANDLE* hThread = new HANDLE[Thread_Count];

	for (int i = 0; i < Thread_Count; ++i)
	{
		switch (TestCase)
		{
			//case 1:
			//  hThread[i] = (HANDLE)_beginthreadex(NULL, 0, thread, NULL, NULL, NULL);
			//  break;

			//case 2:
			//  hThread[i] = (HANDLE)_beginthreadex(NULL, 0, MemPoolthread, NULL, NULL, NULL);
			//  break;

		case 3:
			hThread[i] = (HANDLE)_beginthreadex(NULL, 0, TLSMemPoolthread, NULL, NULL, NULL);
			break;
		}
	}

	printf("Thread Count : %d \n", Thread_Count);
	printf("TEST Count : %d \n", g_TEST_Count);
	printf("TEST Case : %d \n", TestCase);
	printf("시작!\n");
	printf("하는중...\n");

	SetEvent(hEvent);

	DWORD retval = WaitForMultipleObjects(Thread_Count, hThread, TRUE, INFINITE);

	//Sleep(3600000);

	//SaveData("profile111");

	ProfileSave();

	printf("완료!\n");
	char g = getchar();

	timeEndPeriod(1);

	return 0;
}
#endif

















#include <stdio.h>
#include <process.h>
#include <Windows.h>
#include <conio.h>
#include <iostream>

#include "CrashDump.h"
#include "ObjectPool.h"
#include "ObjectPoolTLS.h"
#include "Profiling.h"
#include "ListStackLF.h"
#include "ppl.h"
#include "concurrent_queue.h"
#include "Packet.h"

struct stTEST
{
	stTEST()
	{
		lData = 0x0000000055555555;
		lCount = 0;
	}
	volatile LONG64	lData;
	volatile LONG64	lCount;
};

ListStackLF<stTEST*> g_CListQueue;

//void Init()
//{
//  for (int i = 0; i < 100000; i++)
//  {
//    stTEST* pTest = new stTEST;
//    g_CListQueue.push(pTest);
//  }
//}

ObjectPoolTLS<stTEST> g_MemoryPool;

void Init()
{
	stTEST* pTest[40000];
	for (int i = 0; i < 40000; i++)
		pTest[i] = g_MemoryPool.Alloc();

	for (int i = 0; i < 40000; i++)
		g_MemoryPool.Free(pTest[i]);
}

unsigned int WINAPI WorkThread(PVOID param)
{
	UNREFERENCED_PARAMETER(param);

	while (1)
	{
		if (_kbhit())
		{
			if ('q' == _getch())
				break;
		}

		stTEST* pTest[10000];
		for (int i = 0; i < 10000; i++)
		{
			// 0. Alloc (10000개)
			Begin("ALLOC");
			pTest[i] = g_MemoryPool.Alloc();
			End("ALLOC");
		}

		// 1. 0x0000000055555555 이 맞는지 확인.
		for (int i = 0; i < 10000; i++)
		{
			if (0x0000000055555555 != pTest[i]->lData)
			{
				int* p = nullptr;
				*p = 0;
			}
		}

		// 2. Interlocked + 1 (Data + 1 / Count + 1)
		for (int i = 0; i < 10000; i++)
			InterlockedIncrement((volatile unsigned long*)&pTest[i]->lData);

		for (int i = 0; i < 10000; i++)
			InterlockedIncrement((volatile unsigned long*)&pTest[i]->lCount);

		// 3. 약간대기
		std::this_thread::sleep_for(std::chrono::seconds(10));

		for (int i = 0; i < 10000; i++)
		{
			// 4. 여전히 0x0000000055555556 이 맞는지 (Count == 1) 확인.
			if (0x0000000055555556 != pTest[i]->lData || 1 != pTest[i]->lCount)
			{
				int* p = nullptr;
				*p = 0;
			}
		}

		// 5. Interlocked - 1 (Data - 1 / Count - 1)
		for (int i = 0; i < 10000; i++)
			InterlockedDecrement((volatile unsigned long*)&pTest[i]->lData);

		for (int i = 0; i < 10000; i++)
			InterlockedDecrement((volatile unsigned long*)&pTest[i]->lCount);

		// 6. 약간대기
		std::this_thread::sleep_for(std::chrono::seconds(10));

		// 7. 0x0000000055555555 이 맞는지 (Count == 0) 확인.
		for (int i = 0; i < 10000; i++)
		{
			if (0x0000000055555555 != pTest[i]->lData || 0 != pTest[i]->lCount)
			{
				int* p = nullptr;
				*p = 0;
			}
		}

		// 8. Free
		// 반복.
		for (int i = 0; i < 10000; i++)
		{
			Begin("FREE");
			g_MemoryPool.Free(pTest[i]);
			End("FREE");
		}

		// 테스트 목적
		//
		// - 할당된 메모리를 또 할당 하는가 ?
		// - 잘못된 메모리를 할당 하는가 ?

		printf("AllocCount : %d UseCount : %d \n", g_MemoryPool.GetAllocCount(), g_MemoryPool.GetUseCount());
	}

	ProfileSave();

	return 0;
}

//HANDLE g_module_iocp = nullptr;
#include "ListQueueLF.h"
int main(void)
{
	/*g_module_iocp = ::CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, 0);

	SYSTEM_LOG(SystemLog::kLogLevelFatal, "ab2안녕하세요1l abc");*/

	//DWORD trans_ferred = 0;
	//ULONGLONG ptrKey = 0;
	//LPOVERLAPPED overLapped = nullptr;
	//::GetQueuedCompletionStatus(g_module_iocp, &trans_ferred, &ptrKey, &overLapped, INFINITE);

	

	//Packet* packet = reinterpret_cast<Packet*>(overLapped);
	//packet->SetID(23);

	//char buf[1024] = {0, };
	//*packet << buf;

	//std::string str = *packet;
	//
	//std::cout << str;


	// 여러개의 스레드에서 일정수량의 Alloc 과 Free 를 반복적으로 함
	// 모든 데이터는 0x0000000055555555 으로 초기화 되어 있음.
	Init();
	// 사전에 100,000 개의 st_TEST_DATA  데이터를 메모리풀에 넣어둠. 
	//  모든 데이터는 Data - 0x0000000055555555 / Cound - 0 초기화.

	// 각각의 스레드는 아래의 행동을 루프 (스레드 10개)
	for (int i = 0; i < 6; i++)
		_beginthreadex(NULL, 0, WorkThread, NULL, 0, NULL);

	DWORD dwSleepTime = 0xffffffff;

	while (1)
		std::this_thread::sleep_for(std::chrono::seconds(dwSleepTime));

	return 0;
}

#if 0
unsigned int WINAPI WorkThread(PVOID param)
{
	stTEST* pTest[10000];
	while (1)
	{
		if (_kbhit())
		{
			if ('q' == _getch())
				break;
		}

		int iSize = 10000;

		// 0. Alloc (10000개)
		for (int i = 0; i < 10000; i++)
			g_CListQueue.pop(&pTest[i]);


		// 1. 0x0000000055555555 이 맞는지 확인.
		for (int i = 0; i < iSize; i++)
		{
			if (0x0000000055555555 != pTest[i]->lData)
			{
				int* p = nullptr;
				*p = 0;
			}
		}

		// 2. Interlocked + 1 (Data + 1 / Count + 1)
		for (int i = 0; i < iSize; i++)
			InterlockedIncrement((volatile unsigned long*)&pTest[i]->lData);

		for (int i = 0; i < iSize; i++)
			InterlockedIncrement((volatile unsigned long*)&pTest[i]->lCount);

		// 3. 약간대기
		std::this_thread::sleep_for(std::chrono::seconds(10));

		for (int i = 0; i < iSize; i++)
		{
			// 4. 여전히 0x0000000055555556 이 맞는지 (Count == 1) 확인.
			if (0x0000000055555556 != pTest[i]->lData || 1 != pTest[i]->lCount)
			{
				int* p = nullptr;
				*p = 0;
			}
		}

		// 5. Interlocked - 1 (Data - 1 / Count - 1)
		for (int i = 0; i < iSize; i++)
			InterlockedDecrement((volatile unsigned long*)&pTest[i]->lData);

		for (int i = 0; i < iSize; i++)
			InterlockedDecrement((volatile unsigned long*)&pTest[i]->lCount);

		// 6. 약간대기
		std::this_thread::sleep_for(std::chrono::seconds(10));

		// 7. 0x0000000055555555 이 맞는지 (Count == 0) 확인.
		for (int i = 0; i < iSize; i++)
		{
			if (0x0000000055555555 != pTest[i]->lData || 0 != pTest[i]->lCount)
			{
				int* p = nullptr;
				*p = 0;
			}
		}

		// 8. Free
		// 반복.
		for (int i = 0; i < iSize; i++)
		{
			g_CListQueue.push(pTest[i]);
		}
		// 테스트 목적
		//
		// - 할당된 메모리를 또 할당 하는가 ?
		// - 잘못된 메모리를 할당 하는가 ?
	}

	return 0;
}
#endif

//int main(void)
//{
//  // 여러개의 스레드에서 일정수량의 Alloc 과 Free 를 반복적으로 함
//  // 모든 데이터는 0x0000000055555555 으로 초기화 되어 있음.
//  Init();
//  // 사전에 100,000 개의 st_TEST_DATA  데이터를 메모리풀에 넣어둠. 
//  //  모든 데이터는 Data - 0x0000000055555555 / Cound - 0 초기화.
//
//  // 각각의 스레드는 아래의 행동을 루프 (스레드 10개)
//  for (int i = 0; i<10; i++)
//    _beginthreadex(NULL, 0, WorkThread, NULL, 0, NULL);
//
//  DWORD dwSleepTime = 0xffffffff;
//  while (1)
//  {
//    Sleep(dwSleepTime);
//    //Sleep(0);
//    //printf("%d %d \n", g_CListQueue._objectPool.GetAllocCount(), g_CListQueue._objectPool.GetUseCount());
//  }
//  return 0;
//}