#pragma once

#include <format>
#include <iostream>
#include <string_view>

#ifdef ADD_LOGGING_SYSTEM_V1
enum class ReportLogType : uint8
{
	CONSOLE_INFO,
	CONSOLE_WARNING,
	CONSOLE_CRITICAL,
	CONSOLE_DEBUG,
	FILE_INFO,
	FILE_WARNING,
	FILE_CRITICAL,
	FILE_DEBUG,
};

///////////////////////////////////////
// ReportLog
class ReportLog : public IocpObject
{
	friend ObjectPool<ReportLog>; // 오브젝트 풀을 통해서만 할당을 허용하겠음

private:
	ReportLog() : _iocpEvent(EventType::SEND) {}
	void Create(ReportLogType type, std::string&& message);

public:
	virtual HANDLE	GetHandle()													override { return nullptr; }
	virtual void	Dispatch(class IocpEvent* iocpEvent, int32 numOfBytes = 0)	override;

	template<typename... Args>
	static void Register(ReportLogType type, std::string_view fmt, Args&&... args)
	{
		std::string message					= std::vformat(fmt, std::make_format_args(std::forward<Args>(args)...));
		std::shared_ptr<ReportLog> report	= MakeSharedFromObjectPool<ReportLog>();
		report->Create(type, std::move(message));
	}

private:
	IocpEvent		_iocpEvent;
	ReportLogType	_type;
	std::string		_message;
};
#endif // ADD_LOGGING_SYSTEM_V1