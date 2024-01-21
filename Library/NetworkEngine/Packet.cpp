#include "pch.h"

#include "Packet.h"
#include "Parser.h"

ObjectPoolTLS<Packet>* Packet::m_packetMemoryPool = nullptr;
//DWORD KoreanDNS::ObjectPoolTLS<Packet>::_dwTlsIndex;

BYTE Packet::m_packetCode;
BYTE Packet::m_packetKey1;
BYTE Packet::m_packetKey2;

LONG _lPacketUseCount;

Packet::Packet()
{
	read_pos_		= 0;
	m_writePos		= 0; //GetHeaderLen();
	buffer_size_	= ePacketMaxSize;
	m_bErrorState	= false;
	m_bEncodeFlag	= false;
	m_refCount		= 0; // 메모리 풀 관련
}

Packet::Packet(const Packet& packet)
{
	buffer_size_	= packet.buffer_size_;
	read_pos_		= packet.read_pos_;
	m_writePos		= packet.m_writePos;
	m_bErrorState	= packet.m_bErrorState;
	strncpy_s(buffer_, buffer_size_, packet.buffer_, buffer_size_);
}

Packet::~Packet()
{
}

void Packet::Clear()
{
	m_encryptCount		= 0;
	read_pos_			= 0;
	m_writePos			= 0; //GetHeaderLen();
	m_bEncodeFlag		= false;
	m_bErrorState		= false;
	m_bDisconnectFlag	= false;
}

void Packet::LoadConfig(const BYTE packetCode, const BYTE packetKey1, const BYTE packetKey2)
{
	m_packetCode = packetCode;
	m_packetKey1 = packetKey1;
	m_packetKey2 = packetKey2;
}

WORD Packet::GetHeaderLen()
{
	return sizeof(PacketHeader);
}

void Packet::SetDisconnectFlag(const bool bDisconnectFlag)
{
	m_bDisconnectFlag = bDisconnectFlag;
}

bool Packet::GetDisconnectFlag() const
{
	return m_bDisconnectFlag;
}

int Packet::GetBufferSize(void) const
{
	return buffer_size_;
}

int Packet::GetPacketSize(void) const
{
	return m_writePos - read_pos_;
}

WORD Packet::GetPacketPayloadSize(void) const
{
	return static_cast<WORD>(m_writePos - GetHeaderLen());
}

int Packet::GetPacketFreeSize(void) const
{
	return buffer_size_ - m_writePos;
}

char* Packet::GetBufferPtr(void)
{
	return &buffer_[0];
}

char* Packet::GetPayloadBufferPtr(void)
{
	return buffer_ + GetHeaderLen();
}

char* Packet::GetRearBufferPtr(void)
{
	return buffer_ + m_writePos;
}

char* Packet::GetFrontBufferPtr(void)
{
	return buffer_ + read_pos_;
}

WORD Packet::MoveReadPos(const WORD size)
{
	read_pos_ += size;
	return size;
}

WORD Packet::MoveWritePos(const WORD size)
{
	m_writePos += size;
	return size;
}

Packet& Packet::operator = (const Packet& packet)
{
	buffer_size_	= packet.buffer_size_;
	read_pos_		= packet.read_pos_;
	m_writePos		= packet.m_writePos;
	m_refCount		= packet.m_refCount;
	m_bErrorState	= packet.m_bErrorState;

	memcpy(buffer_, packet.buffer_, buffer_size_);

	return *this;
}

Packet& Packet::operator << (const char* str)
{
	WORD strLen = ((nullptr == str) ? 0 : static_cast<WORD>(strlen(str)));
	if (ePacketMaxSize < strLen)
	{
		throw;
	}

	// 앞 2바이트는 길이 정보를 넣어줍니다.
	PutData(&strLen, 2);

	// 내용물을 넣어줍니다.
	if (strLen)
		PutData(str, strLen);

	return *this;
}

Packet& Packet::operator << (std::string str)
{
	return operator << (str.data());
}

Packet& Packet::operator >> (std::string& str)
{
	WORD dataLen = 0;
	GetData(&dataLen, sizeof(WORD));

	if (dataLen)
	{
		str.resize(dataLen);
//#pragma TODO("WORD re = GetData((void*)(str.data()), dataLen);여기 부분 많이 이상하네;;;;")
		WORD re = GetData((void*)(str.data()), dataLen);
		if (re != dataLen)
			m_bErrorState = true;
	}

	return *this;
}

WORD Packet::GetData(void* dest, const WORD size)
{
	memcpy(dest, buffer_ + read_pos_, size);
	return MoveReadPos(size);
}

WORD Packet::PutData(const void* src, const WORD size)
{
	memcpy_s(GetRearBufferPtr(), GetPacketFreeSize(), src, size);
	return MoveWritePos(size);
}

BOOL Packet::GetLastError() const
{
	return m_bErrorState;
}

void Packet::ObjectPool()
{
	if (m_packetMemoryPool)
		delete m_packetMemoryPool;

	m_packetMemoryPool = new ObjectPoolTLS<Packet>;
}

Packet* Packet::Alloc()
{
	if (nullptr == m_packetMemoryPool)
		m_packetMemoryPool = new ObjectPoolTLS<Packet>;

	Packet* packet = m_packetMemoryPool->Allocate();
	packet->Clear();

	InterlockedIncrement(&packet->m_refCount);
	InterlockedIncrement(&_lPacketUseCount);

	return packet;
}

bool Packet::Free(Packet* packet)
{
	if (0 == InterlockedDecrement(&packet->m_refCount))
	{
		m_packetMemoryPool->Free(packet);
		InterlockedDecrement(&_lPacketUseCount);
		return true;
	}

	return false;
}

DWORD Packet::GetUsageCount()
{
	return m_packetMemoryPool->GetUsageCount();
}

DWORD Packet::GetCapacityCount()
{
	return m_packetMemoryPool->GetCapacityCount();
}

void Packet::AddRef()
{
	InterlockedIncrement(&m_refCount);
}

void Packet::SetHeader_CustomHeader(char* header, const WORD custom_HeaderSize)
{
	const WORD iHeaderLocation = static_cast<WORD>(GetHeaderLen()) - custom_HeaderSize;
	memcpy(buffer_ + iHeaderLocation, header, custom_HeaderSize);
	read_pos_ = iHeaderLocation;
}

void Packet::SetHeader_CustomShort(WORD header)
{
	const WORD headerLocation = GetHeaderLen() - sizeof(WORD);
	memcpy(buffer_ + headerLocation, &header, sizeof(WORD));
	read_pos_ = headerLocation;
}

WORD Packet::GetID()
{
	return *reinterpret_cast<WORD*>(&buffer_[2]);
}

void Packet::SetSessionID(uint64_t session_id)
{
	session_id_ = session_id;
}

uint64_t Packet::GetSessionID()
{
	return session_id_;
}


void Packet::SetID(WORD id)
{
	PutData(&id, sizeof(id));
}

BYTE Packet::CheckSum(BYTE* Payload, const int size)
{
	UINT checksum = 0;
	for (int i = 0; i < size; i++)
		checksum += Payload[i];

	return checksum % 256;
}

#ifdef TEST_PACKET
#else // TEST_PACKET
bool Packet::Encode()
{
	// 보내기 암호화 과정
	// 1. Rand XOR Code 생성
	// 2. Payload 의 checksum 계산
	// 3. Rand XOR Code 로[CheckSum, Payload] 바이트 단위 xor
	// 4. 고정 XOR Code 1 로[Rand XOR Code, CheckSum, Payload] 를 XOR
	// 5. 고정 XOR Code 2 로[Rand XOR Code, CheckSum, Payload] 를 XOR
	// Code(1byte) - Len(2byte) - Rand XOR Code(1byte) - CheckSum(1byte) - Payload(Len byte)

	if (m_bEncodeFlag)
		return false;

	m_bEncodeFlag = true;
	++m_encryptCount;

	//1.
	BYTE byRandXORCode		= rand() % 0xff;
	const int payloadSize	= GetPacketPayloadSize();
	BYTE* pPayloadPtr		= reinterpret_cast<BYTE*>(GetPayloadBufferPtr());

	//2.
	BYTE byChecksum			= CheckSum(pPayloadPtr, payloadSize);

	//3.
	ByteXOR(&byChecksum, byRandXORCode				);
	ByteXOR(pPayloadPtr, byRandXORCode, payloadSize);

	//4.
	const BYTE byXOR_Code1	= m_packetKey1;
	ByteXOR(&byRandXORCode,	byXOR_Code1					);
	ByteXOR(&byChecksum,	byXOR_Code1					);
	ByteXOR(pPayloadPtr,	byXOR_Code1, payloadSize);

	//5.
	const BYTE byXOR_Code2	= m_packetKey2;
	ByteXOR(&byRandXORCode, byXOR_Code2					);
	ByteXOR(&byChecksum,	byXOR_Code2					);
	ByteXOR(pPayloadPtr,	byXOR_Code2, payloadSize);

	m_header.code			= m_packetCode;
	m_header.len			= static_cast<SHORT>(payloadSize);
	m_header.randXORCode	= byRandXORCode;
	m_header.CheckSum		= byChecksum;

	memcpy_s(buffer_, ePacketMaxSize, &m_header, sizeof(m_header));

	return true;
}

bool Packet::Decode()
{
	// 받기 복호화 과정
	// 1. 고정 XOR Code 2 로[Rand XOR Code, CheckSum, Payload] 를 XOR
	// 2. 고정 XOR Code 1 로[Rand XOR Code, CheckSum, Payload] 를 XOR
	// 3. Rand XOR Code 를 파악.
	// 4. Rand XOR Code 로[CheckSum, Payload] 바이트 단위 xor
	// 5. Payload 를 checksum 공식으로 계산 후 패킷의 checksum 과 비교
	// Code(1byte) - Len(2byte) - Rand XOR Code(1byte) - CheckSum(1byte) - Payload(Len byte)

	BYTE byCode;
	WORD wLen;
	BYTE byRandXORCode;
	BYTE byCheckSum;
	BYTE szPayload[1024];

	*this >> byCode;
	*this >> wLen;
	*this >> byRandXORCode;
	*this >> byCheckSum;

	if (byCode != m_packetCode)
		return false;

	GetData((char*)szPayload, wLen);

	//1.
	const BYTE byXOR_Code1 = m_packetKey1;
	const BYTE byXOR_Code2 = m_packetKey2;

	ByteXOR(&byRandXORCode, byXOR_Code2			);
	ByteXOR(&byCheckSum,	byXOR_Code2			);
	ByteXOR(szPayload,		byXOR_Code2, wLen	);

	//2.
	ByteXOR(&byRandXORCode, byXOR_Code1			);
	ByteXOR(&byCheckSum,	byXOR_Code1			);
	ByteXOR(szPayload,		byXOR_Code1, wLen	);

	//4.
	ByteXOR(&byCheckSum,	byRandXORCode		);
	ByteXOR(szPayload,		byRandXORCode, wLen	);

	read_pos_ = static_cast<WORD>(GetHeaderLen());

	//5.
	if (byCheckSum != CheckSum(szPayload, wLen))
		return false;

	memcpy(buffer_ + read_pos_, szPayload, wLen);
	return true;
}
#endif // TEST_PACKET

void Packet::ByteXOR(BYTE* left, const BYTE right)
{
	*left ^= right;
}

void Packet::ByteXOR(BYTE* left, const BYTE right, const int payloadSize)
{
	for (int i = 0; i < payloadSize; i++)
		left[i] ^= right;
}

int Packet::Peek(char* dest, const int size, const int offSet)
{
	const int originalFront	= read_pos_;
	const int originalRear	= m_writePos;
	const int bufferSize	= buffer_size_;
	const int useSize		= bufferSize - (originalRear + offSet);

	if (useSize <= 0)
		return useSize;

	int peekSize = useSize;
	if (size < peekSize)
		peekSize = size;

	memcpy(dest, buffer_ + (originalFront + offSet), peekSize);

	return peekSize;
}