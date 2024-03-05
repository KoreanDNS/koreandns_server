#include "pch.h"
#include "Service.h"
#include "Session.h"
#include "Accepter.h"

/*-------------
	Service
--------------*/

Service::Service(ServiceType type, NetworkAddress address, IocpCoreRef core, SessionFactory factory, int32 maxSessionCount)
	:	_type(type),
		_networkAddress(address),
		_iocpCore(core),
		_sessionFactory(factory),
		_sessionCount(0),
		_maxSessionCount(maxSessionCount)
{
	UNREFERENCED_PARAMETER(CORE_GLOBAL); // 지우면 안됨, SocketUtils::Initialize() 초기화 사용
#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	_threadHandler.exitRequest = false;
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
}

Service::~Service()
{
#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	_threadHandler.exitRequest = true;
	::WaitForMultipleObjects(static_cast<DWORD>(_threadHandler.threads.size()), _threadHandler.threads.data(), TRUE, INFINITE);
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
}

void Service::CloseService()
{
}

void Service::Broadcast(SendBufferRef sendBuffer)
{
	std::lock_guard scoped(_lock);

	for (const SessionRef& session : _sessions)
		session->Send(sendBuffer);
}

SessionRef Service::CreateSession()
{
	SessionRef session = _sessionFactory();
	session->SetService(shared_from_this());

	if (false == _iocpCore->Register(session))
		return nullptr;

	return session;
}

void Service::AddSession(SessionRef session)
{
	std::lock_guard lock(_lock);

	++_sessionCount;
	_sessions.insert(session);
}

void Service::ReleaseSession(SessionRef session)
{
	std::lock_guard lock(_lock);

	ASSERT_CRASH(0 != _sessions.erase(session));
	--_sessionCount;
}

/*-----------------
	ClientService
------------------*/

ClientService::ClientService(NetworkAddress targetAddress, IocpCoreRef core, SessionFactory factory, int32 maxSessionCount)
	: Service(ServiceType::Client, targetAddress, core, factory, maxSessionCount)
{
}

bool ClientService::Start()
{
	if (false == CanStart())
		return false;

	int32 sessionCount = GetMaxSessionCount();
	for (int32 i = 0; i < sessionCount; ++i)
	{
		SessionRef session = CreateSession();
		if (false == session->Connect())
			return false;
	}

	return true;
}

/*-----------------
	ServerService
------------------*/

ServerService::ServerService(NetworkAddress address, IocpCoreRef core, SessionFactory factory, int32 maxSessionCount)
	: Service(ServiceType::Server, address, core, factory, maxSessionCount)
{
}

bool ServerService::Start()
{
	if (false == CanStart())
		return false;

	ServerServiceRef service = static_pointer_cast<ServerService>(shared_from_this());
#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	_accepter = std::make_shared<Accepter>(service);
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
	_accepter = std::make_shared<Accepter>();
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
	if (nullptr == _accepter)
		return false;

#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	if (false == _accepter->StartAccept())
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
	if (false == _accepter->StartAccept(service))
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
		return false;

	return true;
}

void ServerService::CloseService()
{
	Service::CloseService();
}
