#pragma once

#include <string>
#include "../Common/Types.h"

#include "TCPSocket.h"

class NetworkEngineConfiguration
{
public:

};

class ServiceObject;

template <typename DATA>
class ObjectPool;

class NetworkEngine
{
public:
	NetworkEngine();
	~NetworkEngine();

	bool					Create(const NetworkEngineConfiguration& network_engine_configuration);
	bool					StartServer(uint16 port);
	bool					Connect(std::string& ip, uint16 port);
	bool					RegisterTask(uint32 task_id, ServiceObject* service_object);

	StreamSocket*			AllocStreamSocket();
	void					FreeStreamSocket(StreamSocket* socket);

	bool					SendPacket(uint64_t session_id, Packet* packet);

	static	NetworkEngine*	GetNetworkEngine();

private:
	static NetworkEngine*		owner_network_engine_;

	NetworkEngineConfiguration	network_engine_configuration_;
	AccepterSocket				accepter_socket_;
	ObjectPool<StreamSocket>*	stream_socket_pool_;
};