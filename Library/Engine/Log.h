#pragma once

#include <Windows.h>
#include <string>

class LogSystem
{
public:
	enum eLogLevel
	{
		eLevelWaring
	,	eLevelFatal
	};

	enum eLogType
	{
		eTypeConsole
	,	eTypeFile
	};

public:
	LogSystem();
	void SysLog_Directory(std::string&& directoryName);
	void SysLog_Level(const eLogLevel logLevel);
	void Log_Set(const eLogType logType, const eLogLevel logLevel);
	void Log(const std::string& szType, const eLogLevel logLevel, const std::string& szStringFormat, ...);
	void LogHex(std::string& szType, eLogLevel logLevel, std::string& szLog, BYTE* pByte, int iByteLen);

private:
	void Console(const std::string& logContents);
	void File(const std::string& type, const std::string& logContents, const SYSTEMTIME nowTime);

private:
	eLogLevel	m_eLogLevel;
	eLogType	m_eLogType;
	std::string	m_directoryName;
	DWORD		m_count;
};