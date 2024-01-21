#pragma once

#include <unordered_map>
#include "../Memory/ObjectPool.h"
#include "Session.h"

#include "concurrent_unordered_map.h"
#include "concurrent_queue.h"

#if 0
class StreamSocket;

#define CREATE_SESSION_ID(SESSION_COUNT, INDEX) (((SESSION_COUNT) << 16) | (INDEX))

class SessionManager
{
public:
	SessionManager();
	~SessionManager();

	bool		CreateSession(uint32 task_id, StreamSocket* stream_socket);
	Session*	FindSession(uint64 session_id);
	void		ClearSession(Session* session);

private:
	using concurrent_session_map			= concurrency::concurrent_unordered_map<uint32/*session_index*/, Session*>;
	using concurrent_session_index_queue	= concurrency::concurrent_queue<ULONG>;

	concurrent_session_map			sessions_;
	concurrent_session_index_queue	session_indexes_;
	ULONG							session_last_index_;
	ULONG							session_count_;
	ObjectPool<Session>				session_pool_;
};
#endif // 0