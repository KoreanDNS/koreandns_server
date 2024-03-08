#pragma once

////////////////////////////////////////////////////////////////////
//

#define REFACTORING_JOB_V1						// 일감을 만드는 주체는 메모리 풀이 하도록하고, JobQueue에서만 사용하도록 하였음.
#define REFACTORING_GLOBAL_QUEUE_PUSH_FUNCTION	// JobQueueRef를 매번 복사하는 비용을 좀 줄여보자.
#define REFACTORING_SEND_BUFFER_CHUNK_V1		// SendBufferChunk 내부에서 사용하는 array를 vector로 변경
#define BUGFIX_SERVICE_TERMINATION_HANDLING		// 서비스 종료 처리중에 다양한 문제들 수정
#define ADD_LOGGING_SYSTEM_V1					// spdlog를 사용하여 로그를 출력하되, MainLoopThread로 메시지를 전달하여 로그를 찍는다.