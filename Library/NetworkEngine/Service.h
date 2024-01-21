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
	Service(ServiceType type, NetworkAddress address, SessionFactory factory, int32 max_session_count = 1);
	virtual ~Service();

	bool				CreateDefaultTask();
	virtual bool		Start()	= 0;
	bool				CanStart() { return session_factory_ != nullptr; }

	virtual void		CloseService();
	void				SetSessionFactory(SessionFactory func) { session_factory_ = func; }

	SessionRef			CreateSession();
	void				AddSession(SessionRef session);
	void				ReleaseSession(SessionRef session);
	int32				GetCurrentSessionCount() { return session_count_; }
	int32				GetMaxSessionCount() { return max_session_count_; }

	ServiceType			GetServiceType() { return type_; }
	NetworkAddress		GetNetworkAddress() { return network_address_; }

	bool				RegisterTask(uint32 task_id, BaseIocpService* iocp_service_object);
	bool				StartTask(uint32 task_id, uint32 thread_count, uint32 stack_size, int32 priority);
	bool				AddIocpObjectToTask(IocpObjectRef iocp_object);

protected:
	std::mutex				lock_;
	ServiceType				type_;
	NetworkAddress			network_address_;

	std::set<SessionRef>	sessions_;
	int32					session_count_;
	int32					max_session_count_;
	SessionFactory			session_factory_;
};

/*-----------------
	ClientService
------------------*/

class ClientService : public Service
{
public:
	ClientService(NetworkAddress target_address, SessionFactory factory, int32 max_session_count = 1);
	virtual ~ClientService() {}

	virtual bool	Start() override;
};


/*-----------------
	ServerService
------------------*/

class ServerService : public Service
{
public:
	ServerService(NetworkAddress target_address, SessionFactory factory, int32 max_session_count = 1);
	virtual ~ServerService() {}

	virtual bool	Start() override;
	virtual void	CloseService() override;

private:
	AccepterRef		accepter_ = nullptr;
};

extern HANDLE g_hModuleIOHandle;