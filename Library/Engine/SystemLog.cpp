#include "stdafx.h"

#include <direct.h>
#include <string.h>
#include <io.h>
#include <strsafe.h>
#include <stdarg.h>
#include "SystemLog.h"
#include "Packet.h"

extern HANDLE g_module_iocp;

SystemLog::SystemLog()
	: m_logLevel{ "Waring", "Fatal" }
	, m_eLogType(eLogTypeFile)
	, m_eLogLevel(kLogLevelFatal)
{
}

void SystemLog::SysLog_Directory(const std::string& Directory)
{
	m_directoryName += Directory;
	if (_access_s(m_directoryName.c_str(), 0)) //디렉터리가 존재하지 않다면 만들어주기
		_mkdir(m_directoryName.c_str());
}

void SystemLog::SysLog_Level(const eLogLevel LogLevel)
{
	m_eLogLevel = LogLevel;
}

void SystemLog::Log_Set(const eLogType LogType, const eLogLevel LogLevel)
{
	m_eLogType	= LogType;
	m_eLogLevel	= LogLevel;
}

void SystemLog::Log(const eLogLevel logLevel, const char* stringFormat, ...)
{
	//레벨보다 크다면 로그를 남길 수가 없다.
	if (m_eLogLevel < logLevel)
		return;

	if (nullptr == g_module_iocp)
		return;

	va_list argList;
	va_start(argList, stringFormat);

	char logBuffer[1024];
	if (S_OK != StringCchVPrintfA(logBuffer, _countof(logBuffer), stringFormat, argList))
	{
#pragma TODO("덤프 남겨야 하지 않을까?")
		return;
	}
	va_end(argList);
	
	Packet* packet = Packet::Alloc();
	//packet->SetID(23);
	*packet << logBuffer;

	::PostQueuedCompletionStatus(g_module_iocp, 1, 1, reinterpret_cast<LPOVERLAPPED>(packet));

	////---------------------------------------------------------------
	//// 현재 날짜와 시간을 알아온다.
	////---------------------------------------------------------------
	//SYSTEMTIME stNowTime;
	//GetLocalTime(&stNowTime);

	////가변 인자 처리
	//char LogContents[1024];
	//char String[1024];

	//va_list ArgList;
	//va_start(ArgList, StringFormat);

	//StringCbPrintfA(LogContents, sizeof(LogContents), "[%s : %d] [%d-%02d-%02d %02d:%02d:%02d / %s]",
	//	fileName, line, stNowTime.wYear, stNowTime.wMonth, stNowTime.wDay, stNowTime.wHour, stNowTime.wMinute, stNowTime.wSecond);

	//StringCbVPrintfA(String, sizeof(String), StringFormat, ArgList);
	//StringCbPrintfA(LogContents, sizeof(LogContents), "%s %s \n", LogContents, String);

	//va_end(ArgList);

	//로그 출력 처리 방법
	/*switch (m_eLogType)
	{
	case eLogTypeConsole:
		Console(LogContents);
		break;
	case eLogTypeFile:
		File(LogContents, stNowTime);
		break;
	}*/
}

void SystemLog::LogHex(eLogLevel logLevel, char* log, BYTE* byte, int iByteLen)
{
	//레벨보다 크다면 로그를 남길 수가 없다.
	if (m_eLogLevel < logLevel)
		return;

	//---------------------------------------------------------------
	// 현재 날짜와 시간을 알아온다.
	//---------------------------------------------------------------
	SYSTEMTIME stNowTime;
	GetLocalTime(&stNowTime);

	//가변 인자 처리
	char szLogContents[1024];

	char szHex[1024];
	int iHexIndex = 0;
	for (int i = 0; i < iByteLen; i++)
	{
		sprintf_s(&szHex[iHexIndex], iByteLen - 1, "%02x ", byte[i]);
		iHexIndex += 3;
	}
	szHex[iHexIndex - 1] = '\0';

	StringCbPrintfA(szLogContents, sizeof(szLogContents), "[%d-%02d-%02d %02d:%02d:%02d / %s] [Hex : %s] %s\n",
		stNowTime.wYear, stNowTime.wMonth, stNowTime.wDay, stNowTime.wHour, stNowTime.wMinute, stNowTime.wSecond, m_logLevel[logLevel].c_str(), szHex, log);

	//로그 출력 처리 방법
	switch (m_eLogType)
	{
	case eLogTypeConsole:
		Console(szLogContents);
		break;
	case eLogTypeFile:
		File(szLogContents, stNowTime);
		break;
	}
}

void SystemLog::Console(const char* str)
{
	printf("%s", str);
}

void SystemLog::File(const char* str, const SYSTEMTIME stNowTime)
{
	//파일 저장
	FILE* fp = nullptr;

	char szFileName[1024];
	StringCbPrintfA(szFileName, sizeof(szFileName), "%s\\%d%02d_%s.txt", m_directoryName.c_str(), stNowTime.wYear, stNowTime.wMonth);

	while (1)
	{
		if (0 == fopen_s(&fp, szFileName, "a+"))
			break;
	}

	fprintf_s(fp, str);
	fclose(fp);
}