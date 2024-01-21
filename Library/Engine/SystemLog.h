#pragma once

#include <string>
#include <Windows.h>

#define SYSTEM_LOG(logLevel, stringFormat, ...)		SystemLog::GetSingleton().Log(logLevel, stringFormat, ##__VA_ARGS__)
#define SYSTEM_LOGHEX(logLevel, log, byte, byteLen)	SystemLog::GetSingleton().LogHex(logLevel, log, byte, byteLen)

class SystemLog : public Singleton<SystemLog>
{
public:
	enum eLogLevel
	{
		kLogLevelWaring
	,	kLogLevelFatal
	,	kLogLevelCount
	};

	enum eLogType
	{
		kLogTypeConsole
	,	kLogTypeFile
	,	kLogTypeCount
	};

public:
	SystemLog();

	void	SysLog_Directory(const std::string& Directory = "SystemLog");
	void	SysLog_Level(const eLogLevel LogLevel);
	void	Log_Set(const eLogType LogType, const eLogLevel LogLevel);
	void	Log(const eLogLevel logLevel, const char* stringFormat, ...);
	void	LogHex(eLogLevel logLevel, char* log, BYTE* byte, int iByteLen);

private:
	void	Console(const char* str);
	void	File(const char* str, const SYSTEMTIME nowTime);

private:
	eLogLevel	m_eLogLevel;
	eLogType	m_eLogType;
	std::string	m_directoryName;
	std::string	m_logLevel[kLogLevelCount];
};