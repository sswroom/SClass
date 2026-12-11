#ifndef _SM_NET_RAWIPV4INTERFACE
#define _SM_NET_RAWIPV4INTERFACE
#include "AnyType.h"
#include "Net/RAWIPv4Stack.h"
#include "Net/SocketFactory.h"

namespace Net
{
	// A single-threaded, explicitly polled static IPv4 endpoint. It is not a
	// SocketFactory: callers provide UDP port dispatch and retry PendingARP.
	// Neither the endpoint nor its callback may be used concurrently.
	class RAWIPv4Interface
	{
	public:
		enum class InitStatus
		{
			OK,
			InvalidArgument,
			SocketCreateFailed,
			InterfaceBindFailed
		};

		enum class Result
		{
			OK,
			Idle,
			PendingARP,
			NotReady,
			InvalidArgument,
			NoRoute,
			PacketTooLarge,
			IOError
		};

		typedef void (CALLBACKFUNC UDPHandler)(AnyType userObj, UInt32 sourceIP, UInt16 sourcePort, UInt32 destinationIP, UInt16 destinationPort, Data::ByteArrayR payload);

	private:
		struct ARPEntry
		{
			UInt32 ip;
			UInt8 mac[6];
			Int64 expires;
			Bool resolved;
		};
		NN<Net::SocketFactory> sockf;
		Optional<Socket> socket;
		Net::RAWIPv4Stack stack;
		UInt8 mac[6];
		UInt32 ip;
		UInt32 netmask;
		UInt32 gateway;
		UIntOS mtu;
		Int32 lastError;
		InitStatus initStatus;
		ARPEntry arp[32];
		UDPHandler udpHandler;
		AnyType userObj;

		void ClearARP();
		Bool ValidHost(UInt32 addr) const;
		Bool SendFrame(Data::ByteArrayR frame);
	public:
		// mtu is the IPv4 MTU of the selected Ethernet interface. The supplied
		// factory must outlive this object; initialization errors are observable.
		RAWIPv4Interface(NN<Net::SocketFactory> sockf, UIntOS ifIndex, UnsafeArray<const UInt8> mac, UIntOS mtu, UDPHandler udpHandler, AnyType userObj);
		~RAWIPv4Interface();
		RAWIPv4Interface(const RAWIPv4Interface &other) = delete;
		RAWIPv4Interface &operator=(const RAWIPv4Interface &other) = delete;

		Bool IsError() const;
		InitStatus GetInitStatus() const;
		Int32 GetLastError() const;
		// A zero gateway means no default route. Addresses have SocketUtil layout.
		// Accepts unicast /1 through /30 only; does not detect address conflicts.
		Bool SetStaticAddress(UInt32 ip, UInt32 netmask, UInt32 gateway);
		static Bool IsStaticAddressValid(UInt32 ip, UInt32 netmask, UInt32 gateway);
		// Process at most one frame, optionally waiting. Call regularly for ARP,
		// ICMP, and UDP; callback data is valid only for the callback duration.
		Result Poll(Data::Duration timeout);
		// PendingARP means the payload was not sent; poll and retry. ARP requests
		// are retried at most once per second while SendUDP is called.
		Result SendUDP(UInt32 destinationIP, UInt16 sourcePort, UInt16 destinationPort, Data::ByteArrayR payload);
	};
}
#endif
