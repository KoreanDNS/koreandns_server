#pragma once

////////////////////////////////////////////////////////////////////
// 현재 개발중인 리스트
#define REFACTORING_JOB_V1										// 일감을 생성하는 주체를 메모리 풀로 설정하고, JobQueue에서만 사용하도록 함
#define REFACTORING_GLOBAL_QUEUE_PUSH_FUNCTION					// JobQueueRef를 매번 복사하는 비용을 좀 줄여보자.
#define REFACTORING_SEND_BUFFER_CHUNK_V1						// SendBufferChunk 내부에서 사용하는 array를 vector로 변경
#define BUGFIX_SERVICE_TERMINATION_HANDLING						// 서비스 종료 처리중에 다양한 문제들 수정
#define ADD_LOGGING_SYSTEM_V1									// spdlog를 사용하여 로그를 출력하되, MainLoopThread로 메시지를 전달하여 로그를 찍는다.
#define ADD_EXECUTION_TIMER										// 작업 실행 시간을 측정해보자.

#define BOOST_LOCKFREE_REFACTOR_OBJECT_POOL

////////////////////////////////////////////////////////////////////
// 추후, 개발할 예정 (패킷 압축을 제외한 나머지 작업들이 어느정도 완료되었을 때 컨텐츠 추가 작업을 하자!)
// 개발하고 싶은 리스트들은 많이 있지만.. 금전적 시간 여유가 없네...
// #define ADD_ENDLESS_LOOP_CHECKER									// 작업 중에 무한 루프와 같이 시간이 오래 걸리는 부분을 탐지하자!, 현 IocpCore 구조뿐만 아니라 많은 부분이 변경될지도..?
// #define ADD_MONITORING_SYSTEM									// 시간 측정한 거를 바탕으로 모니터링 해보자.
// #define IMPROVE_OBJECT_POOL_CONSTRUCTOR_DESTRUCTOR_OPTIMIZATION	// 오브젝트 풀 사용할 때마다 생성자 / 소멸자 호출이 일어난다. 이거 비효율적으로 보인다. 개선이 필요함
// #define 미정														// 만약 큰 사이즈의 패킷을 압축했을 때 압축 효율이 좋다면, 압축해서 전달하는 것이 유리한 경우 압축하자!
// #define 미정														// 더미 작업도 아직 안 되었다.. 언제하지?
// #define 미정														// DB 작업