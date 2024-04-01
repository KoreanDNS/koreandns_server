#pragma once
#include "NetworkAddress.h"
#include "IocpCore.h"
#include "Accepter.h"
#include <functional>
#include <memory>
#include <mutex>
#include <set>

enum class ServiceType : uint8
{
	Server,
	Client
};

/*-------------
	Service
--------------*/
using SessionFactory = std::function<SessionRef()>;

class Service : public std::enable_shared_from_this<Service>
{
#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	struct ThreadHandler
	{
		bool				exitRequest;
		std::vector<HANDLE>	threads;
	};
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING

public:
	Service(ServiceType type, NetworkAddress address, IocpCoreRef core, SessionFactory factory, int32 maxSessionCount = 1);
	virtual ~Service();

	virtual bool		Start()									= 0;
	bool				CanStart()								{ return _sessionFactory != nullptr; }

	virtual void		CloseService();
	void				SetSessionFactory(SessionFactory func)	{ _sessionFactory = func; }

	void				Broadcast(SendBufferRef sendBuffer);
	SessionRef			CreateSession();
	void				AddSession(SessionRef session);
	void				ReleaseSession(SessionRef session);
	int32				GetCurrentSessionCount()				{ return _sessionCount; }
	int32				GetMaxSessionCount()					{ return _maxSessionCount; }

	ServiceType			GetServiceType()						{ return _type; }
	NetworkAddress		GetNetworkAddress()						{ return _networkAddress; }
	IocpCoreRef&		GetIocpCore()							{ return _iocpCore; }

#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	void				SetThreadHandle(HANDLE thread)			{ std::lock_guard scoped_lock(_lock); _threadHandler.threads.emplace_back(thread); }
	bool				IsExitRequestedThread()					{ return _threadHandler.exitRequest; }
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING

protected:
	std::mutex				_lock;
	ServiceType				_type;
	NetworkAddress			_networkAddress;
	IocpCoreRef				_iocpCore;

	std::set<SessionRef>	_sessions;
	int32					_sessionCount = 0;
	int32					_maxSessionCount;
	SessionFactory			_sessionFactory;

#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	ThreadHandler			_threadHandler;
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
};

/*-----------------
	ClientService
------------------*/
class ClientService : public Service
{
public:
	ClientService(NetworkAddress targetAddress, IocpCoreRef core, SessionFactory factory, int32 maxSessionCount = 1);
	virtual ~ClientService() {}

	virtual bool	Start() override;
};


/*-----------------
	ServerService
------------------*/
class ServerService : public Service
{
public:
	ServerService(NetworkAddress targetAddress, IocpCoreRef core, SessionFactory factory, int32 maxSessionCount = 1);
	virtual ~ServerService() {}

	virtual bool	Start()			override;
	virtual void	CloseService()	override;

private:
	AccepterRef		_accepter{nullptr};
};

extern HANDLE GModuleIoHandle;