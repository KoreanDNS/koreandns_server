#pragma once
#include "Protocol.pb.h"

using PacketHandlerFunc = std::function<bool(PacketSessionRef&, BYTE*, int32)>;
extern PacketHandlerFunc GPacketHandler[UINT16_MAX];

enum : uint16
{
{%- for packet in parser.total_packet %}
	kPacket{{packet.name}} = {{packet.id}},
{%- endfor %}
};

// Custom Handlers
bool Handle_INVALID(PacketSessionRef& session, BYTE* buffer, int32 len);

{%- for packet in parser.recv_packet %}
bool Handle_{{packet.name}}(PacketSessionRef& session, Protocol::{{packet.name}}& packet);
{%- endfor %}

class {{output}}
{
public:
	static void Initialize()
	{
		for (int32 i = 0; i < UINT16_MAX; i++)
			GPacketHandler[i] = Handle_INVALID;

{%- for packet in parser.recv_packet %}
		GPacketHandler[kPacket{{packet.name}}] = [](PacketSessionRef& session, BYTE* buffer, int32 len) { return HandlePacket<Protocol::{{packet.name}}>(Handle_{{packet.name}}, session, buffer, len); };
{%- endfor %}
	}

	static bool HandlePacket(PacketSessionRef& session, BYTE* buffer, int32 len)
	{
		PacketHeader* header = reinterpret_cast<PacketHeader*>(buffer);
		return GPacketHandler[header->id_](session, buffer, len);
	}

{%- for packet in parser.send_packet %}
	static SendBufferRef MakeSendBuffer(Protocol::{{packet.name}}& packet) { return MakeSendBuffer(packet, kPacket{{packet.name}}); }
{%- endfor %}

private:
	template<typename PacketType, typename ProcessFunc>
	static bool HandlePacket(ProcessFunc func, PacketSessionRef& session, BYTE* buffer, int32 len)
	{
		PacketType packet;
		if (packet.ParseFromArray(buffer + sizeof(PacketHeader), len - sizeof(PacketHeader)) == false)
			return false;

		return func(session, packet);
	}

	template<typename T>
	static SendBufferRef MakeSendBuffer(T& packet, uint16 packet_id)
	{
		const uint16 dataSize = static_cast<uint16>(packet.ByteSizeLong());
		const uint16 packetSize = dataSize + sizeof(PacketHeader);

		SendBufferRef sendBuffer	= g_send_buffer_manager_->Open(packetSize);
		PacketHeader* header		= reinterpret_cast<PacketHeader*>(sendBuffer->Buffer());
		header->size				= packetSize;
		header->id					= packet_id;
		ASSERT_CRASH(packet.SerializeToArray(&header[1], dataSize));
		sendBuffer->Close(packetSize);

		return sendBuffer;
	}
};
