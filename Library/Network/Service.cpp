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
	UNREFERENCED_PARAMETER(CORE_GLOBAL);
}

Service::~Service()
{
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
#pragma TODO("service는 weak_ptr로 해뒀는데, 왜 그렇게 해둔지 파악해야함..")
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

#pragma TODO("여기 있지 말고 나중에 지우자. 테스트 용도로 만든 거라서")
HANDLE GModuleIoHandle;

void Service::ReleaseSession(SessionRef session)
{
	std::lock_guard lock(_lock);

	ASSERT_CRASH(0 != _sessions.erase(session));
	--_sessionCount;

#pragma TODO("여기 있지 말고 나중에 지우자. 테스트 용도로 만든 거라서")
	::PostQueuedCompletionStatus(GModuleIoHandle, 0, _sessionCount, nullptr);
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

	_accepter = MakeSharedFromObjectPool<Accepter>();
	if (nullptr == _accepter)
		return false;

	ServerServiceRef service = static_pointer_cast<ServerService>(shared_from_this());
	if (false == _accepter->StartAccept(service))
		return false;

	return true;
}

void ServerService::CloseService()
{
	Service::CloseService();
}
