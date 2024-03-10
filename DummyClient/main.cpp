#include "pch.h"

#include <thread>

char send_data[] = "Hello World";

class DummySession : public PacketSession
{
public:
	DummySession() = default;
	~DummySession()
	{
#ifdef ADD_LOGGING_SYSTEM_V1
		ReportLog::Register(ReportLogType::CONSOLE_INFO, "~ServerSession");
#endif // ADD_LOGGING_SYSTEM_V1
	}

	virtual void OnConnected() override
	{
		//Protocol::C_EnterGame enter;
		const uint16 dataSize = 0;
		const uint16 packetSize = dataSize + sizeof(PacketHeader);

		SendBufferRef sendBuffer = CORE_GLOBAL.GetSendBufferManager().Open(packetSize);

		PacketHeader* header		= reinterpret_cast<PacketHeader*>(sendBuffer->Buffer());
		header->size				= sizeof(PacketHeader);
		header->id					= 1004;
		//enter.SerializeToArray(&header[1], dataSize);
		sendBuffer->Close(packetSize);

		Send(sendBuffer);
	}

	virtual void OnRecvPacket(BYTE* buffer, int32 len) override
	{
		UNREFERENCED_PARAMETER(buffer);
		UNREFERENCED_PARAMETER(len);
		//PacketHeader header = *((PacketHeader*)buffer);
		//cout << "Packet ID : " << header.id << "Size : " << header.size << endl;

		//char recv_buffer[4096];
		//::memcpy(recv_buffer, &buffer[4], header.size - sizeof(PacketHeader));
		//std::cout << recv_buffer << std::endl;
	}

	virtual void OnSend(int32 len) override
	{
		//cout << "OnSend Len = " << len << endl;
	}

	virtual void OnDisconnected() override
	{
		//cout << "Disconnected" << endl;
	}
};

enum
{
	WORKER_TICK = 64
};

void DoWorkerJob(ClientServiceRef& service)
{
#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
	while (false == service->IsExitRequestedThread())
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
	while (true)
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
	{
		LEndTickCount = ::GetTickCount64() + WORKER_TICK;

		// 네트워크 입출력 처리 -> 인게임 로직까지 (패킷 핸들러에 의해)
		service->GetIocpCore()->Dispatch(10);

		// 예약된 일감 처리
		ThreadManager::DistributeReservedJobs();

		// 글로벌 큐
		ThreadManager::DoGlobalQueueWork();
	}
}

int main(void)
{
	ClientServiceRef service = std::make_shared<ClientService>(
		NetworkAddress("127.0.0.1", 7777),
		std::make_shared<IocpCore>(),
		MakeSharedFromObjectPool<DummySession>, // TODO : SessionManager 등
		1000);

	ASSERT_CRASH(service->Start());

		for (int32 i = 0; i < 5; i++)
	{
#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
		HANDLE handle = CORE_GLOBAL.GetThreadManager().Launch([&service]()->void
#else // BUGFIX_SERVICE_TERMINATION_HANDLING
		CORE_GLOBAL.GetThreadManager().Launch([&service]()->void
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
		{
			DoWorkerJob(service);
		});

#ifdef BUGFIX_SERVICE_TERMINATION_HANDLING
		service->SetThreadHandle(handle);
#endif // BUGFIX_SERVICE_TERMINATION_HANDLING
	}

	std::this_thread::sleep_for(std::chrono::milliseconds(INFINITE));

	return 0;
}