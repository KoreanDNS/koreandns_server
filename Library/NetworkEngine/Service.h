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

using SessionFactory = std::function<SessionRef(void)>;

class Service : public std::enable_shared_from_this<Service>
{
public:
	Service(ServiceType type, NetworkAddress address, SessionFactory factory, int32 maxSessionCount = 1);
	virtual ~Service();

	bool				CreateDefaultTask();
	virtual bool		Start()	= 0;
	bool				CanStart() { return _sessionFactory != nullptr; }

	virtual void		CloseService();
	void				SetSessionFactory(SessionFactory func) { _sessionFactory = func; }

	SessionRef			CreateSession();
	void				AddSession(SessionRef session);
	void				ReleaseSession(SessionRef session);
	int32				GetCurrentSessionCount() { return _sessionCount; }
	int32				GetMaxSessionCount() { return _maxSessionCount; }

	ServiceType			GetServiceType() { return _type; }
	NetworkAddress		GetNetworkAddress() { return _networkAddress; }

	bool				RegisterTask(uint32 taskId, BaseIocpService* iocpServiceObject);
	bool				StartTask(uint32 taskId, uint32 threadCount, uint32 stackSize, int32 priority);
	bool				AddIocpObjectToTask(IocpObjectRef iocpObject);

protected:
	std::mutex				_lock;
	ServiceType				_type;
	NetworkAddress			_networkAddress;

	std::set<SessionRef>	_sessions;
	int32					_sessionCount;
	int32					_maxSessionCount;
	SessionFactory			_sessionFactory;
};

/*-----------------
	ClientService
------------------*/

class ClientService : public Service
{
public:
	ClientService(NetworkAddress targetAddress, SessionFactory factory, int32 maxSessionCount = 1);
	virtual ~ClientService() {}

	virtual bool	Start() override;
};


/*-----------------
	ServerService
------------------*/

class ServerService : public Service
{
public:
	ServerService(NetworkAddress targetAddress, SessionFactory factory, int32 maxSessionCount = 1);
	virtual ~ServerService() {}

	virtual bool	Start() override;
	virtual void	CloseService() override;

private:
	AccepterRef		_accepter = nullptr;
};

extern HANDLE GModuleIoHandle;