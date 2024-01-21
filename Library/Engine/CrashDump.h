#pragma once

#ifndef __PROCADEMY_LIB_CRASH_DUMP__
#define __PROCADEMY_LIB_CRASH_DUMP__

#include <stdio.h>
#include <signal.h>
#include <Windows.h>
#include <dbghelp.h>
#include <crtdbg.h>
#include <Psapi.h>

#pragma comment(lib, "DbgHelp.Lib")

#include "APIHook.h"

class CrashDump
{
public:
	CrashDump()
	{
		_DumpCount = 0;

		_invalid_parameter_handler oldHandler, newHandler;
		newHandler = myInvalidParameterHandler;

		oldHandler = _set_invalid_parameter_handler(newHandler); // CRT 함수에 null 포인터 등을 넣었을 때..
		_CrtSetReportMode(_CRT_WARN, 0);                         // CRT 오류 메시지 표시 중단. 바로 덤프로 남도록
		_CrtSetReportMode(_CRT_ASSERT, 0);                       // CRT 오류 메시지 표시 중단. 바로 덤프로 남도록
		_CrtSetReportMode(_CRT_ERROR, 0);                        // CRT 오류 메시지 표시 중단. 바로 덤프로 남도록

		_CrtSetReportHook(_custom_Report_hook);

		//--------------------------------------------------------------------------
		// pure virtual function called 에러 핸들러를 사용자 정의 함수로 우회시킨다.
		//--------------------------------------------------------------------------
		_set_purecall_handler(myPurecallHandler);

		_set_abort_behavior(0, _WRITE_ABORT_MSG | _CALL_REPORTFAULT);
		signal(SIGABRT, singnalHandler);
		signal(SIGINT, singnalHandler);
		signal(SIGILL, singnalHandler);
		signal(SIGFPE, singnalHandler);
		signal(SIGSEGV, singnalHandler);
		signal(SIGTERM, singnalHandler);

		SetHandlerDump();
	}

	static void Crash(void)
	{
		int* p = nullptr;
		*p = 0;
	}

	static LONG WINAPI MyExceptionFilter(__in PEXCEPTION_POINTERS pExceptionPointer)
	{
		int iWorkingMemory = 0;
		SYSTEMTIME stNowTime;

		long DumpCount = InterlockedIncrement(&_DumpCount);

		//--------------------------------------------------------------
		// 현재 프로세스의 메모리 사용량을 얻어온다.
		//--------------------------------------------------------------
		HANDLE hProcess = 0;
		PROCESS_MEMORY_COUNTERS pmc;

		hProcess = GetCurrentProcess();

		if (NULL == hProcess)
			return 0;

		if (GetProcessMemoryInfo(hProcess, &pmc, sizeof(pmc)))
		{
			iWorkingMemory = (int)(pmc.WorkingSetSize / 1024 / 1024);
		}
		CloseHandle(hProcess);

		//---------------------------------------------------------------
		// 현재 날짜와 시간을 알아온다.
		//---------------------------------------------------------------
		WCHAR filename[MAX_PATH];

		GetLocalTime(&stNowTime);
		wsprintf(filename, L"Dump_%d%02d%02d_%02d.%02d.%02d_%d_%dMB.dmp", stNowTime.wYear, stNowTime.wMonth, stNowTime.wDay,
			stNowTime.wHour, stNowTime.wMinute, stNowTime.wSecond, DumpCount, iWorkingMemory);

		wprintf(L"\n\n\n!!! Crash Error !!! %d.%d.%d / %d:%d:%d \n", stNowTime.wYear, stNowTime.wMonth, stNowTime.wDay,
			stNowTime.wHour, stNowTime.wMinute, stNowTime.wSecond);

		wprintf(L"Now Save dump file...\n");

		HANDLE hDumpFile = ::CreateFile(filename,
			GENERIC_WRITE,
			FILE_SHARE_WRITE,
			NULL,
			CREATE_ALWAYS,
			FILE_ATTRIBUTE_NORMAL, NULL);

		if (hDumpFile != INVALID_HANDLE_VALUE)
		{
			_MINIDUMP_EXCEPTION_INFORMATION MinidumpExceptionInformation;

			MinidumpExceptionInformation.ThreadId = ::GetCurrentThreadId();
			MinidumpExceptionInformation.ExceptionPointers = pExceptionPointer;
			MinidumpExceptionInformation.ClientPointers = TRUE;

			MiniDumpWriteDump(GetCurrentProcess(),
				GetCurrentProcessId(),
				hDumpFile,
				MiniDumpWithFullMemory,
				&MinidumpExceptionInformation,
				NULL,
				NULL);

			CloseHandle(hDumpFile);

			wprintf(L"CrashDump Save Finish !");
		}

		return EXCEPTION_EXECUTE_HANDLER;
	}

	static LONG WINAPI RedirectedSetUnhandledExceptionFilter(EXCEPTION_POINTERS* exceptionInfo)
	{
		MyExceptionFilter(exceptionInfo);
		return EXCEPTION_EXECUTE_HANDLER;
	}

	static void SetHandlerDump()
	{
		SetUnhandledExceptionFilter(MyExceptionFilter);

		// C 런타임 라이브러리 내부의 예외핸들러 등록을 막기 위해서 API 후킹.
		static CAPIHook apiHook(PSTR("kernel32.dll"), PSTR("SetUnhandledExceptionFilter"), (PROC)RedirectedSetUnhandledExceptionFilter, true);
	}

	// Invalid Parameter handler,
	static void myInvalidParameterHandler(const wchar_t* expression, const wchar_t* function, const wchar_t* filfile, unsigned int line, uintptr_t pReserved)
	{
		UNREFERENCED_PARAMETER(expression);
		UNREFERENCED_PARAMETER(function);
		UNREFERENCED_PARAMETER(filfile);
		UNREFERENCED_PARAMETER(line);
		UNREFERENCED_PARAMETER(pReserved);

		Crash();
	}

	static int _custom_Report_hook(int ireposttype, char* message, int* returnvalue)
	{
		UNREFERENCED_PARAMETER(ireposttype);
		UNREFERENCED_PARAMETER(message);
		UNREFERENCED_PARAMETER(returnvalue);

		Crash();
		return true;
	}

	static void myPurecallHandler(void)
	{
		Crash();
	}

	static void singnalHandler(int Error)
	{
		UNREFERENCED_PARAMETER(Error);

		Crash();
	}
	static long _DumpCount;
};
#endif

long CrashDump::_DumpCount;

CrashDump g_CCrash;