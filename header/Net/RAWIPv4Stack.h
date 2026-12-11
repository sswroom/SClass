#ifndef _SM_NET_RAWIPV4STACK
#define _SM_NET_RAWIPV4STACK
#include "Data/ByteArray.h"

namespace Net
{
	// Stateless Ethernet/IPv4 packet processing, not a SocketFactory.
	// Callers provide transport, routing, ARP caching and socket management.
	// IPv4 addresses use SocketUtil's network-byte layout. Fragmented packets
	// and VLAN frames are not supported. Callers must enforce the interface MTU.
	class RAWIPv4Stack
	{
	public:
		enum class FrameType
		{
			Ignore,
			ARP,
			ICMP,
			UDP
		};

		struct FrameInfo
		{
			FrameType type;
			UInt8 sourceMAC[6];
			UInt32 sourceIP;
			UInt32 destinationIP;
			UInt16 sourcePort;
			UInt16 destinationPort;
			UIntOS payloadOffset;
			UIntOS payloadSize;
			UIntOS replySize;
		};

	private:
		UInt8 mac[6];
		UInt32 ip;
		UInt32 netmask;

	public:
		RAWIPv4Stack(UnsafeArray<const UInt8> mac, UInt32 ip, UInt32 netmask);
		void SetAddress(UInt32 ip, UInt32 netmask);
		// Input and output buffers must not overlap. A nonzero replySize contains
		// an ARP or ICMP response; UDP payload offsets refer to the input frame.
		FrameType ProcessFrame(Data::ByteArrayR frame, Data::ByteArray reply, NN<FrameInfo> info) const;
		UIntOS BuildARPRequest(UInt32 targetIP, Data::ByteArray output) const;
		// Payload and output buffers must not overlap.
		UIntOS BuildUDP(UnsafeArray<const UInt8> destinationMAC, UInt32 destinationIP, UInt16 sourcePort, UInt16 destinationPort, Data::ByteArrayR payload, Data::ByteArray output) const;
	};
}
#endif
