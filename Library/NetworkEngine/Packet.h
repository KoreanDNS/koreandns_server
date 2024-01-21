#pragma once

#include "../Memory/ObjectPoolTLS.h"
#include <string>

#define TEST_PACKET

extern LONG _lPacketUseCount;

class Packet
{
#pragma pack(push, 1)
	struct PacketHeader
	{
		WORD	len;
		BYTE	code;
		BYTE	randXORCode;
		BYTE	CheckSum;
	};
#pragma pack(pop)

	enum ePacketInfo
	{
		ePacketMaxSize	= 4096	// 패킷의 최대 사이즈
	};

public:
	Packet();
	explicit Packet(const Packet& packet);
	virtual ~Packet();

	///////////////////////////////////////////////////////////////////////
	// 환경 설정 읽어오기.
	///////////////////////////////////////////////////////////////////////
	static void LoadConfig(const BYTE packetCode = 0, const BYTE packetKey1 = 0, const BYTE packetKey2 = 0);
	static WORD GetHeaderLen();

	void SetDisconnectFlag(const bool bDisconnectFlag);
	bool GetDisconnectFlag() const;

	///////////////////////////////////////////////////////////////////////
	// 버퍼 사이즈 얻기.
	///////////////////////////////////////////////////////////////////////
	int GetBufferSize(void) const;

	///////////////////////////////////////////////////////////////////////
	// 패킷 실제 총 사이즈
	///////////////////////////////////////////////////////////////////////
	int GetPacketSize(void) const;

	///////////////////////////////////////////////////////////////////////
	// 패킷 실제 Payload 사이즈
	///////////////////////////////////////////////////////////////////////
	WORD GetPacketPayloadSize(void) const;

	///////////////////////////////////////////////////////////////////////
	// 패킷 현재 사용 가능한 총 사이즈
	///////////////////////////////////////////////////////////////////////
	int GetPacketFreeSize(void) const;

	///////////////////////////////////////////////////////////////////////
	// 버퍼 포인터 얻기.
	// 패킷의 가장 앞에는 헤더 영역이 존재하며, 이는 일반 버퍼로 사용불가.
	///////////////////////////////////////////////////////////////////////
	char* GetBufferPtr(void);

	///////////////////////////////////////////////////////////////////////
	// 버퍼 Payload 포인터 얻기.
	// 패킷의 가장 앞에는 헤더 영역이 존재하며, 이는 일반 버퍼로 사용불가.
	///////////////////////////////////////////////////////////////////////
	char* GetPayloadBufferPtr(void);

	///////////////////////////////////////////////////////////////////////
	// 버퍼 포인터 얻기.
	// 현재 Rear 버퍼 위치의 영역 포인터 얻기.
	///////////////////////////////////////////////////////////////////////
	char* GetRearBufferPtr(void);

	///////////////////////////////////////////////////////////////////////
	// 버퍼 포인터 얻기.
	// 현재 Front 버퍼 위치의 영역 포인터 얻기.
	///////////////////////////////////////////////////////////////////////
	char* GetFrontBufferPtr(void);

	///////////////////////////////////////////////////////////////////////
	// 버퍼 Pos 이동. (음수이동은 안됨)
	// GetBufferPtr 함수를 이용하여 외부에서 강제로 버퍼 내용을 수정할 경우 사용.
	///////////////////////////////////////////////////////////////////////
	WORD MoveReadPos(const WORD size);
	WORD MoveWritePos(const WORD size);

	Packet& operator = (const Packet& packet);
	Packet& operator << (const char* str);
	Packet& operator << (std::string str);

	template<std::size_t N>
	Packet& operator << (const char(&p)[N])
	{
		*this << static_cast<const char*>(p);
		return *this;
	}

	template<typename DATA>
	Packet& operator << (const DATA& data)
	{
		WORD re = PutData(&data, sizeof(data));
		if (re != sizeof(data))
			m_bErrorState = true;

		return *this;
	}

	Packet& operator >> (std::string& str);

	template<typename DATA>
	Packet& operator >> (DATA& data)
	{
		int re = GetData(&data, sizeof(data));
		if (re != sizeof(data))
		{
			m_bErrorState = true;
		}

		return *this;
	}

	template<typename T>
	operator T()
	{
		T value;
		*this >> value;
		return value;
	}

	///////////////////////////////////////////////////////////////////////
	// 데이터 얻기.
	///////////////////////////////////////////////////////////////////////
	WORD GetData(void* dest, const WORD size);

	///////////////////////////////////////////////////////////////////////
	// 데이터 삽입.
	///////////////////////////////////////////////////////////////////////
	WORD PutData(const void* src, const WORD size);

	bool GetDisconnectFlag() { return m_bDisconnectFlag; }
	BOOL GetLastError() const;

	//메모리 풀 함수
	static void		ObjectPool();
	static Packet*	Alloc();
	static bool		Free(Packet* packet);
	static DWORD	GetUsageCount();
	static DWORD	GetCapacityCount();
	void			AddRef();

	//헤더 추가 함수
	void		SetHeader_CustomHeader(char* header, const WORD customHeaderSize);
	void		SetHeader_CustomShort(WORD header);

	void		SetID(WORD id);
	WORD		GetID();

	void		SetSessionID(uint64_t session_id);
	uint64_t	GetSessionID();

	//암호화 관련
#ifdef TEST_PACKET
#else // TEST_PACKET
	bool Encode();
	bool Decode();
#endif // TEST_PACKET

	int Peek(char* dest, const int size, const int offSet = 0);

private:
	///////////////////////////////////////////////////////////////////////
	// 패킷 청소.
	///////////////////////////////////////////////////////////////////////
	void Clear(void);

	///////////////////////////////////////////////////////////////////////
	// 패킷 파괴.
	///////////////////////////////////////////////////////////////////////
	void Release(void);

	BYTE CheckSum(BYTE* payload, const int size);
	void ByteXOR(BYTE* left, const BYTE right						);
	void ByteXOR(BYTE* left, const BYTE right, const int payloadSize);

private:
	//암호화 변수
	static BYTE		m_packetCode;
	static BYTE		m_packetKey1;
	static BYTE		m_packetKey2;

	PVOID			m_param;
	bool			m_bDisconnectFlag;

	char			buffer_[ePacketMaxSize];
	WORD			read_pos_;
	WORD			m_writePos;
	WORD			buffer_size_;
	bool			m_bErrorState;
	bool			m_bEncodeFlag;
	WORD			m_encryptCount;
	PacketHeader	m_header;

	uint64_t		session_id_;

	//메모리 풀 변수
	static ObjectPoolTLS<Packet>*	m_packetMemoryPool;
	LONG							m_refCount;
};