#include "pch.h"
#include "Service.h"
#include "Session.h"
#include "Accepter.h"
#include "TaskManager.h"

/*-------------
	Service
--------------*/

Service::Service(ServiceType type, NetworkAddress address, SessionFactory factory, int32 maxSessionCount)
	:	_type(type),
		_networkAddress(address),
		_sessionFactory(factory),
		_sessionCount(0),
		_maxSessionCount(maxSessionCount)
{
	if (false == CreateDefaultTask())
		throw std::runtime_error("Failed to create default task");
}

Service::~Service()
{
}

bool Service::CreateDefaultTask()
{
	BaseIocpService* serviceObject = &IocpCore::_SIocpCore;
	if (false == RegisterTask(TaskID::NETWORK_IOCP_TASK, serviceObject))
		return false;

	if (false == StartTask(TaskID::NETWORK_IOCP_TASK, 5, 0, THREAD_PRIORITY_NORMAL))
		return false;

	serviceObject = &JobExecutor::_SJobExecutor;
	if (false == RegisterTask(TaskID::JOB_EXECUTOR_TASK, serviceObject))
		return false;

	if (false == StartTask(TaskID::JOB_EXECUTOR_TASK, 5, 0, THREAD_PRIORITY_ABOVE_NORMAL))
		return false;

	return true;
}

void Service::CloseService()
{
}

SessionRef Service::CreateSession()
{
	SessionRef session = _sessionFactory();
#pragma TODO("service는 weak_ptr로 해뒀는데, 왜 그렇게 해둔지 파악해야함..")
	session->SetService(shared_from_this());

	if (false == GTaskManager->GetIocpService(NETWORK_IOCP_TASK)->Register(session))
		return nullptr;

	return session;
}

void Service::AddSession(SessionRef session)
{
	std::lock_guard lock(_lock);

	++_sessionCount;
	_sessions.insert(session);
}

HANDLE GModuleIoHandle;

void Service::ReleaseSession(SessionRef session)
{
	std::lock_guard lock(_lock);

	ASSERT_CRASH(_sessions.erase(session) != 0);
	--_sessionCount;

#pragma TODO("여기 있지 말고 나중에 지우자. 테스트 용도로 만든 거라서")
	::PostQueuedCompletionStatus(GModuleIoHandle, 0, _sessionCount, nullptr);
}

bool Service::RegisterTask(uint32 taskId, BaseIocpService* iocpServiceObject)
{
	return GTaskManager->RegisterTask(taskId, iocpServiceObject);
}

bool Service::StartTask(uint32 taskId, uint32 threadCount, uint32 stackSize, int32 priority)
{
	return GTaskManager->StartIocpService(taskId, threadCount, stackSize, priority);
}

bool Service::AddIocpObjectToTask(IocpObjectRef iocpObject)
{
	return GTaskManager->GetIocpService(TaskID::NETWORK_IOCP_TASK)->Register(iocpObject);
}

/*-----------------
	ClientService
------------------*/

ClientService::ClientService(NetworkAddress targetAddress, SessionFactory factory, int32 maxSessionCount)
	: Service(ServiceType::Client, targetAddress, factory, maxSessionCount)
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

ServerService::ServerService(NetworkAddress address, SessionFactory factory, int32 maxSessionCount)
	: Service(ServiceType::Server, address, factory, maxSessionCount)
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
