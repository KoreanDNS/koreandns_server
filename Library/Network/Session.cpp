#include "pch.h"
#include "Session.h"
#include "SocketUtils.h"
#include "../Memory/SendBuffer.h"

/*--------------
	Session
---------------*/
Session::Session()
	: _recvBuffer(BUFFER_SIZE)
{
	_socket = SocketUtils::CreateSocket();
}

Session::~Session()
{
	SocketUtils::Close(_socket);
}

void Session::Send(SendBufferRef sendBuffer)
{
	_sendQueue.push(sendBuffer);
	RegisterSend();
}

void Session::Disconnect(const char* cause)
{
	if (false == _connected.exchange(false))
		return;

#ifdef ADD_LOGGING_SYSTEM_V1
	if (cause)
		ReportLog::Register(ReportLogType::CONSOLE_INFO, "Disconnect : {}", cause);
#endif // ADD_LOGGING_SYSTEM_V1

#pragma TODO("여기 있으면 버그를 유발하는데 왜 그런지 확인을 해보자.")
	//OnDisconnected();
	//GetService()->ReleaseSession(GetSessionRef());

	RegisterDisconnect();
}

void Session::Dispatch(IocpEvent* iocpEvent, int32 numOfBytes)
{
	switch (iocpEvent->_eventType)
	{
	case EventType::CONNECT: // ServiceType::Client만 사용됨
		ProcessConnect();
		break;
	case EventType::DISCONNECT:
		ProcessDisconnect();
		break;
	case EventType::RECV:
		ProcessRecv(numOfBytes);
		break;
	case EventType::SEND:
		ProcessSend(numOfBytes);
		break;
	default:
		break;
	}
}

bool Session::RegisterConnect()
{
	// Client에서만 사용

	if (IsConnected())
		return false;

	if (ServiceType::Client != GetService()->GetServiceType())
		return false;

	if (false == SocketUtils::SetReuseAddress(_socket, true))
		return false;

	if (false == SocketUtils::BindAnyAddress(_socket, 0/*남는거*/))
		return false;

	_connectEvent.Initialize();
	_connectEvent._owner = shared_from_this(); // ADD_REF

	DWORD numOfBytes = 0;
	SOCKADDR_IN sockAddr = GetService()->GetNetworkAddress().GetSocketAddress();
	if (false == SocketUtils::ConnectEx(_socket, reinterpret_cast<SOCKADDR*>(&sockAddr), sizeof(sockAddr), nullptr, 0, &numOfBytes, &_connectEvent))
	{
		int32 errorCode = ::WSAGetLastError();
		if (errorCode != WSA_IO_PENDING)
		{
			_connectEvent._owner = nullptr; // RELEASE_REF
			return false;
		}
	}

	return true;
}

bool Session::RegisterDisconnect()
{
	_disconnectEvent.Initialize();
	_disconnectEvent._owner = shared_from_this(); // ADD_REF

	if (false == SocketUtils::DisconnectEx(_socket, &_disconnectEvent, TF_REUSE_SOCKET, 0))
	{
		int32 errorCode = ::WSAGetLastError();
		if (errorCode != WSA_IO_PENDING)
		{
			_disconnectEvent._owner = nullptr; // RELEASE_REF
			return false;
		}
	}

	return true;
}

void Session::RegisterRecv()
{
	if (false == IsConnected())
		return;

	_recvEvent.Initialize();
	_recvEvent._owner = shared_from_this(); // ADD_REF

	WSABUF wsaBuf;
	wsaBuf.buf = reinterpret_cast<char*>(_recvBuffer.WritePos());
	wsaBuf.len = _recvBuffer.FreeSize();

	DWORD numOfBytes = 0;
	DWORD flags = 0;
	if (SOCKET_ERROR == ::WSARecv(_socket, &wsaBuf, 1, OUT &numOfBytes, OUT &flags, &_recvEvent, nullptr))
	{
		int32 errorCode = ::WSAGetLastError();
		if (errorCode != WSA_IO_PENDING)
		{
			HandleError(errorCode);
			_recvEvent._owner = nullptr; // RELEASE_REF
		}
	}
}

void Session::RegisterSend()
{
	// 보낼 수 없는 상황이라면 바로 종료해버리자.
	if (false == IsConnected())
		return;

	if (_sendQueue.empty())
		return;

	// 이미 작업 중이면, 다음 번에 보내도록 합니다.
	if (TRUE == InterlockedCompareExchange(&_sendRegistered, TRUE, FALSE))
		return;

	_sendEvent.Initialize();
	_sendEvent._owner = shared_from_this(); // ADD_REF

	// 보낼 데이터를 send_event에 등록
	while (false == _sendQueue.empty())
	{
		SendBufferRef send_buffer;
		_sendQueue.try_pop(send_buffer);

		// 보낼 데이터를 sendEvent에 등록하는 이유는, 패킷을 보낸 후 제거하기 위해서 보관을 해둔다.
		_sendEvent._sendBuffers.emplace_back(send_buffer);
	}

	// Scatter-Gather (흩어져 있는 데이터들을 모아서 한 방에 보낸다)
	std::vector<WSABUF> wsaBufs;
	wsaBufs.reserve(_sendEvent._sendBuffers.size());
	for (SendBufferRef sendBuffer : _sendEvent._sendBuffers)
	{
		WSABUF wsaBuf;
		wsaBuf.buf = reinterpret_cast<char*>(sendBuffer->Buffer());
		wsaBuf.len = static_cast<LONG>(sendBuffer->WriteSize());
		wsaBufs.emplace_back(wsaBuf);
	}

	DWORD numOfBytes = 0;
	if (SOCKET_ERROR == ::WSASend(_socket, wsaBufs.data(), static_cast<DWORD>(wsaBufs.size()), OUT &numOfBytes, 0, &_sendEvent, nullptr))
	{
		int32 errorCode = ::WSAGetLastError();
		if (errorCode != WSA_IO_PENDING)
		{
			HandleError(errorCode);
			_sendEvent._owner	= nullptr;		// RELEASE_REF
			_sendEvent._sendBuffers.clear();	// RELEASE_REF
			InterlockedExchange(&_sendRegistered, FALSE);
		}
	}
}

void Session::ProcessConnect()
{
	_connectEvent._owner = nullptr; // RELEASE_REF, 클라에서만 사용

	_connected.store(true);

	// 세션 등록
	GetService()->AddSession(GetSessionRef());

	// 컨텐츠 코드에서 재정의
	OnConnected();

	// 수신 등록
	RegisterRecv();
}

void Session::ProcessDisconnect()
{
	_disconnectEvent._owner = nullptr; // RELEASE_REF

	OnDisconnected();
	GetService()->ReleaseSession(GetSessionRef());
}

void Session::ProcessRecv(int32 numOfBytes)
{
	_recvEvent._owner = nullptr; // RELEASE_REF

	if (0 == numOfBytes)
	{
		// 상대방이 연결을 끊어버리면 들어옴
		Disconnect(nullptr);
		return;
	}

	if (false == _recvBuffer.OnWrite(numOfBytes))
	{
		Disconnect("Write Overflow");
		return;
	}

	int32 dataSize		= _recvBuffer.DataSize();
	int32 processLen	= OnRecv(_recvBuffer.ReadPos(), dataSize); // 컨텐츠 코드에서 재정의
	if (processLen < 0 || dataSize < processLen || false == _recvBuffer.OnRead(processLen))
	{
		Disconnect("OnRead Overflow");
		return;
	}

	// 커서 정리
	_recvBuffer.Clean();

	// 수신 등록
	RegisterRecv();
}

void Session::ProcessSend(int32 numOfBytes)
{
	_sendEvent._owner = nullptr; // RELEASE_REF
	_sendEvent._sendBuffers.clear(); // RELEASE_REF
	InterlockedExchange(&_sendRegistered, FALSE);

	if (0 == numOfBytes)
	{
		Disconnect("Send 0");
		return;
	}

	// 컨텐츠 코드에서 재정의
	OnSend(numOfBytes);

	RegisterSend();
}

void Session::HandleError(int32 errorCode)
{
	switch (errorCode)
	{
	case WSAECONNRESET:
	case WSAECONNABORTED:
		Disconnect(nullptr);
		break;
	default:
#ifdef ADD_LOGGING_SYSTEM_V1
		ReportLog::Register(ReportLogType::CONSOLE_INFO, "Handle Error : {}", errorCode);
#endif // ADD_LOGGING_SYSTEM_V1
		break;
	}
}

/*-----------------
	PacketSession
------------------*/

PacketSession::PacketSession()
{
}

PacketSession::~PacketSession()
{
}

// [size(2)][id(2)][data....][size(2)][id(2)][data....]
int32 PacketSession::OnRecv(BYTE* buffer, int32 len)
{
	int32 processLen = 0;

	while (true)
	{
		int32 dataSize = len - processLen;
		// 최소한 헤더는 파싱할 수 있어야 한다
		if (dataSize < sizeof(PacketHeader))
			break;

		PacketHeader header = *(reinterpret_cast<PacketHeader*>(&buffer[processLen]));
		// 헤더에 기록된 패킷 크기를 파싱할 수 있어야 한다
		if (dataSize < header.size)
			break;

		// 패킷 조립 성공
		OnRecvPacket(&buffer[processLen], header.size);
		processLen += header.size;
	}

	return processLen;
}