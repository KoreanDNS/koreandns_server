#include "pch.h"

#include "NetworkEngine.h"
#include "../Common/System.h"
#include "TaskManager.h"
#include "Task.h" // ServiceObject 클래스 사용때문에 임시적으로..
#include "SessionManager.h"
#include "ws2tcpip.h"

#pragma comment(lib, "ws2_32.lib")

NetworkEngine* NetworkEngine::owner_network_engine_ = nullptr;

NetworkEngine::NetworkEngine()
{
	owner_network_engine_	= this;
	stream_socket_pool_		= new ObjectPool<StreamSocket>;
}

NetworkEngine::~NetworkEngine()
{
	delete stream_socket_pool_;
	owner_network_engine_ = nullptr;
}

bool NetworkEngine::Create(const NetworkEngineConfiguration& network_engine_configuration)
{
	ServiceObject* service_object = &ProactorIOCP::proactor_iocp_;
	if (false == RegisterTask(TaskID::kAcceptTask, service_object))
		return false;

	if (false == RegisterTask(TaskID::kNetworkIocpTask, service_object))
		return false;

	if (false == SYSTEM.GetTaskManager()->StartServiceObject(TaskID::kAcceptTask, 1, 0, THREAD_PRIORITY_NORMAL))
		return false;

	if (false == SYSTEM.GetTaskManager()->StartServiceObject(TaskID::kNetworkIocpTask, 4, 0, THREAD_PRIORITY_NORMAL))
		return false;

	return true;
}

bool NetworkEngine::StartServer(uint16_t port)
{
	if (false == accepter_socket_.Create())
		return false;

	SOCKADDR_IN listen_addr_info;
	::ZeroMemory(&listen_addr_info, sizeof(listen_addr_info));

	listen_addr_info.sin_family	= AF_INET;
	listen_addr_info.sin_port	= ::htons(port);
	listen_addr_info.sin_addr.s_addr = 0;

	if (false == accepter_socket_.Bind(listen_addr_info))
		return false;

	ServiceObject* accept_service_object = SYSTEM.GetTaskManager()->GetServiceObject(TaskID::kAcceptTask);
	if (nullptr == accept_service_object)
		return false;

	if (false == accepter_socket_.Listen(accept_service_object))
		return false;

	return true;
}

bool NetworkEngine::Connect(std::string& ip, uint16_t port)
{
	SOCKADDR_IN connection_info;
	::ZeroMemory(&connection_info, sizeof(connection_info));

	connection_info.sin_family	= AF_INET;
	connection_info.sin_port	= ::htons(port);
	InetPtonA(AF_INET, ip.c_str(), &connection_info.sin_addr);

	StreamSocket* stream_socket = AllocStreamSocket();
	if (false == stream_socket->Create(StreamSocket::kActive))
	{
		FreeStreamSocket(stream_socket);
		return false;
	}

	if (false == SYSTEM.GetSessionManager()->CreateSession(TaskID::kDefaultTask, stream_socket))
	{
		FreeStreamSocket(stream_socket);
		return false;
	}

	return true;
}

bool NetworkEngine::RegisterTask(uint32 task_id, ServiceObject* service_object)
{
	SYSTEM.GetTaskManager()->RegisterTask(task_id, service_object);

	return true;
}

StreamSocket* NetworkEngine::AllocStreamSocket()
{
	return stream_socket_pool_->Alloc();
}

void NetworkEngine::FreeStreamSocket(StreamSocket* socket)
{
	stream_socket_pool_->Free(socket);
}

bool NetworkEngine::SendPacket(uint64_t session_id, Packet* packet)
{
	Session* session = SYSTEM.GetSessionManager()->FindSession(session_id);
	if (nullptr == session)
		return false;

#ifdef TEST_PACKET_TEST
	session->SendPacket(session_id, packet);
#endif // TEST_PACKET_TEST
	return true;
}

NetworkEngine* NetworkEngine::GetNetworkEngine()
{
	return owner_network_engine_;
}