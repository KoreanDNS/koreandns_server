#include "pch.h"
#include "SessionManager.h"

#include "Session.h"
#include "NetworkEngine.h"

#if 0
SessionManager::SessionManager()
{
	session_last_index_	= 0;
	session_count_		= 0;
}

SessionManager::~SessionManager()
{

}

bool SessionManager::CreateSession(uint32 task_id, StreamSocket* stream_socket)
{
	ULONG session_index = 0;
	if (false == session_indexes_.try_pop(session_index))
		session_index = InterlockedIncrement(&session_last_index_);

	Session* session			= session_pool_.Alloc();
	sessions_[session_index]	= session;

	ULONG new_session_count	= InterlockedIncrement(&session_count_);
	uint64_t new_session_id	= CREATE_SESSION_ID(new_session_count, session_index);
#ifdef TEST_PACKET_TEST
	if (false == session->Create(new_session_id, task_id, stream_socket))
	{
		if (0 == session->GetStreamSocket()->DecrementIOCount())
			ClearSession(session);

		return false;
	}
#endif // TEST_PACKET_TEST

	return true;
}

Session* SessionManager::FindSession(uint64_t session_id)
{
	uint16_t session_index = static_cast<uint16_t>(session_id);
	auto iter = sessions_.find(session_index);
	if (iter == sessions_.end())
		return nullptr;

	return iter->second;
}

void SessionManager::ClearSession(Session* session)
{
	if (nullptr == session)
		return;

#ifdef TEST_PACKET_TEST
	StreamSocket* stream_socket = session->GetStreamSocket();
	if (false == stream_socket->Release())
		return;
#endif // TEST_PACKET_TEST

#ifdef TEST_PACKET_TEST
	uint16_t session_index		= static_cast<uint16_t>(session->GetOwnerID());
	sessions_[session_index]	= nullptr;
	session_indexes_.push(session_index);
	session_pool_.Free(session);
	NetworkEngine::GetNetworkEngine()->FreeStreamSocket(stream_socket);
#endif // TEST_PACKET_TEST
}
#endif // 0