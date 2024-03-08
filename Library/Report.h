#pragma once

class Report : public IocpObject
{
	enum class ReportType : uint8
	{
		INFO,
		WARNING,
		CRITICAL,
		DEBUG
	};

public:
	virtual HANDLE	GetHandle()													override { return nullptr; }
	virtual void	Dispatch(class IocpEvent* iocpEvent, int32 numOfBytes = 0)	override;

private:
	ReportType		_type;
	std::string		_message;
	IocpObjectRef	_iocpObject;
};

