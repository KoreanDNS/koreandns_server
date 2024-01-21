#pragma once

#include <winsock2.h>
#include <mswsock.h>

#include "../Memory/StreamBuffer.h"

#include <concurrent_queue.h>
#include <vector>

class Packet;
class ServiceObject;

class Session;

class EventHandler
{
public:
	virtual void EventInvoke(void* overlapped, DWORD transferred) = 0;
};

class BaseSocket : public EventHandler
{
public:
	enum SocketType : BYTE
	{
		kActive,
		kPassive,
	};

	BaseSocket();

	bool	Create();
	void	Close();
	bool	RegisterHandle(ServiceObject* service_object, ULONG_PTR completion_key);
	SOCKET	GetSocket();

protected:
	SOCKET	socket_;
};

class IOContext
{
public:
	IOContext();
	~IOContext();

	void		SetBaseSocket(BaseSocket* socket);
	BaseSocket*	GetBaseSocket() const;
	OVERLAPPED*	GetOverlapped();

private:
	OVERLAPPED	overlapped_;
	BaseSocket* owner_;
};

class StreamSocket : public BaseSocket
{
	struct ReleaseInfo
	{
		LONG	io_count;
		ULONG	release_flag;
	};

public:
	StreamSocket();
	~StreamSocket();

	bool			Create(SocketType socket_type);

	char*			GetReadBuffer();
	OVERLAPPED*		GetRecvOverlapped();
	IOContext*		GetReadIOContext();

	virtual void	EventInvoke(void* overlapped, DWORD transferred) override;
	bool			RegisterHandle(HANDLE handle, ServiceObject* service_object);
	void			SetSession(Session* session);
	bool			Release();
	void			SendPacket(uint64_t session_verification_id, Packet* packet);
	LONG			DecrementIOCount();
	bool			IsLiveSession();

private:
	void			Initialize();
	void			RecvPost();
	void			SendPost();
	void			NetProcRecv(DWORD transferred);
	void			NetProcSend();

private:
	IOContext								recv_io_context_;
	IOContext								send_io_context_;
	IOContext								send_post_io_context_;

	Session*								session_;

	SocketType								socket_type_;
	ReleaseInfo								release_info_;
	concurrency::concurrent_queue<Packet*>	send_queue_;
	StreamBuffer							recv_queue_;
	std::vector<Packet*>					storage_of_sent_packets_;
	ULONG									send_flag_;
	ULONG									send_and_stop_flag_;
	bool									cancel_Io_ex_flag_;
	IN_ADDR									connection_address_;
};

class ServiceObject;

class AccepterSocket : public BaseSocket
{
public:
	AccepterSocket();
	~AccepterSocket();

	bool			Initialize();
	bool			Create();
	bool			Bind(SOCKADDR_IN& listen_addr_info);
	bool			Listen(ServiceObject* service_object);
	void			RegisterMaxAccept();
	void			Close();
	virtual	void	EventInvoke(void* overlapped, DWORD transferred) override;
	bool			RegisterHandle(HANDLE handle, ServiceObject* service_object);

private:
	bool			RegisterAccept(StreamSocket*& stream_socket);

private:
	static LPFN_ACCEPTEX			accept_ex_function_;
	LONG							max_concurrent_accept_count_;
	LONG							concurrent_accept_count_;
};
