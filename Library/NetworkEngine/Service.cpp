#include "pch.h"
#include "Service.h"
#include "Session.h"
#include "Accepter.h"
#include "TaskManager.h"

/*-------------
	Service
--------------*/

Service::Service(ServiceType type, NetworkAddress address, SessionFactory factory, int32 max_session_count)
	:	type_(type),
		network_address_(address),
		session_factory_(factory),
		session_count_(0),
		max_session_count_(max_session_count)
{
	if (false == CreateDefaultTask())
		throw std::runtime_error("Failed to create default task");
}

Service::~Service()
{
}

bool Service::CreateDefaultTask()
{
	BaseIocpService* service_object = &IocpCore::s_iocp_core_;
	if (false == RegisterTask(TaskID::kNetworkIocpTask, service_object))
		return false;

	if (false == StartTask(TaskID::kNetworkIocpTask, 5, 0, THREAD_PRIORITY_NORMAL))
		return false;

	return true;
}

void Service::CloseService()
{
}

SessionRef Service::CreateSession()
{
	SessionRef session = session_factory_();
#pragma TODO("service는 weak_ptr로 해뒀는데, 왜 그렇게 해둔지 파악해야함..")
	session->SetService(shared_from_this());

	if (false == g_task_manager_->GetIocpService(kNetworkIocpTask)->Register(session))
		return nullptr;

	return session;
}

void Service::AddSession(SessionRef session)
{
	std::lock_guard lock(lock_);

	++session_count_;
	sessions_.insert(session);
}

HANDLE g_hModuleIOHandle;

void Service::ReleaseSession(SessionRef session)
{
	std::lock_guard lock(lock_);

	ASSERT_CRASH(sessions_.erase(session) != 0);
	--session_count_;

#pragma TODO("여기 있지 말고 나중에 지우자. 테스트 용도로 만든 거라서")
	::PostQueuedCompletionStatus(g_hModuleIOHandle, 0, session_count_, nullptr);
}

bool Service::RegisterTask(uint32 task_id, BaseIocpService* iocp_service_object)
{
	return g_task_manager_->RegisterTask(task_id, iocp_service_object);
}

bool Service::StartTask(uint32 task_id, uint32 thread_count, uint32 stack_size, int32 priority)
{
	return g_task_manager_->StartIocpService(task_id, thread_count, stack_size, priority);
}

bool Service::AddIocpObjectToTask(IocpObjectRef iocp_object)
{
	return g_task_manager_->GetIocpService(TaskID::kNetworkIocpTask)->Register(iocp_object);
}

/*-----------------
	ClientService
------------------*/

ClientService::ClientService(NetworkAddress target_address, SessionFactory factory, int32 max_session_count)
	: Service(ServiceType::Client, target_address, factory, max_session_count)
{
}

bool ClientService::Start()
{
	if (false == CanStart())
		return false;

	int32 session_count = GetMaxSessionCount();
	for (int32 i = 0; i < session_count; ++i)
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

ServerService::ServerService(NetworkAddress address, SessionFactory factory, int32 max_session_count)
	: Service(ServiceType::Server, address, factory, max_session_count)
{
}

bool ServerService::Start()
{
	if (false == CanStart())
		return false;

	accepter_ = MakeSharedFromObjectPool<Accepter>();
	if (nullptr == accepter_)
		return false;

	ServerServiceRef service = static_pointer_cast<ServerService>(shared_from_this());
	if (false == accepter_->StartAccept(service))
		return false;

	return true;
}

void ServerService::CloseService()
{
	Service::CloseService();
}
