#include "stdafx.h"

#include "CLog.h"
#include <direct.h>
#include <string.h>
#include <io.h>
#include <strsafe.h>
#include <stdarg.h>

LogSystem::LogSystem()
	: m_count(0)
	, m_eLogType(eTypeFile)
	, m_eLogLevel(eLevelFatal)
{
}

void LogSystem::SysLog_Directory(std::string&& directoryName)
{
	m_directoryName = std::move(directoryName);


	if (0 != _access_s(m_directoryName.c_str(), 0)) //디렉터리가 존재하지 않다면 만들어주기
		_mkdir(m_directoryName.c_str());
}

void LogSystem::SysLog_Level(const eLogLevel logLevel)
{
	m_eLogLevel = logLevel;
}

void LogSystem::Log_Set(const eLogType logType, const eLogLevel logLevel)
{
	m_eLogType = logType;
	m_eLogLevel = logLevel;
}

void LogSystem::Log(const std::string& szType, const eLogLevel logLevel, const std::string& szStringFormat, ...)
{
	UNREFERENCED_PARAMETER(szType);
	UNREFERENCED_PARAMETER(logLevel);
	UNREFERENCED_PARAMETER(szStringFormat);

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
	char szString[1024];

	va_list ArgList;
	va_start(ArgList, szStringFormat.c_str());

	DWORD dwCount = InterlockedIncrement((unsigned long*)&m_count);

	StringCbPrintfA(szLogContents, sizeof(szLogContents), "[%s] [%d-%02d-%02d %02d:%02d:%02d / %s / %09d]",
		szType.c_str(), stNowTime.wYear, stNowTime.wMonth, stNowTime.wDay, stNowTime.wHour, stNowTime.wMinute, stNowTime.wSecond, m_eLogLevel, dwCount);

	StringCbVPrintfA(szString, sizeof(szString), szStringFormat.c_str(), ArgList);
	StringCbPrintfA(szLogContents, sizeof(szLogContents), "%s %s \n", szLogContents, szString);

	va_end(ArgList);

	//로그 출력 처리 방법
	switch (m_eLogType)
	{
	case eTypeConsole:
		Console(szLogContents);
		break;
	case eTypeFile:
		File(szType, szLogContents, stNowTime);
		break;
	}
}

void LogSystem::LogHex(std::string& szType, eLogLevel logLevel, std::string& szLog, BYTE* pByte, int iByteLen)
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

	DWORD dwCount = InterlockedIncrement((unsigned long*)&m_count);

	char szHex[1024];
	int iHexIndex = 0;
	for (int i = 0; i < iByteLen; i++)
	{
		sprintf_s(&szHex[iHexIndex], iByteLen - 1, "%02x ", pByte[i]);
		iHexIndex += 3;
	}
	szHex[iHexIndex - 1] = '\0';

	StringCbPrintfA(szLogContents, sizeof(szLogContents), "[%s] [%d-%02d-%02d %02d:%02d:%02d / %s / %09d] [Hex : %s] %s\n",
		szType.c_str(), stNowTime.wYear, stNowTime.wMonth, stNowTime.wDay, stNowTime.wHour, stNowTime.wMinute, stNowTime.wSecond, m_eLogLevel, dwCount, szHex, szLog.c_str());

	//로그 출력 처리 방법
	switch (m_eLogType)
	{
	case eTypeConsole:
		Console(szLogContents);
		break;
	case eTypeDB:
		break;
	case eTypeFile:
		File(szType, szLogContents, stNowTime);
		break;
	case eTypeWeb:
		break;
	}
}

void LogSystem::Console(const std::string& logContents)
{
	printf(logContents.c_str());
}

void LogSystem::File(const std::string& type, const std::string& logContents, const SYSTEMTIME nowTime)
{
	//파일 저장
	FILE* fp = NULL;

	char fileName[1024];
	StringCbPrintfA(fileName, sizeof(fileName), "%s\\%d%02d_%s.txt", m_directoryName.c_str(), nowTime.wYear, nowTime.wMonth, type.c_str());

	while (1)
	{
		if (0 == fopen_s(&fp, fileName, "a+"))
			break;
	}

	fprintf_s(fp, logContents.c_str());
	fclose(fp);
}