#ifndef _SM_NET_WSDISCOVERYCLIENT
#define _SM_NET_WSDISCOVERYCLIENT
#include "Data/CallbackStorage.h"
#include "Net/UDPServer.h"
#include "Sync/Mutex.h"

namespace Net
{
	class WSDiscoveryClient
	{
	private:
		NN<Net::UDPServer> svr;
		NN<Net::SocketFactory> sockf;
		IO::LogTool log;
		Sync::Mutex packetMut;
		Data::CallbackStorage<Net::UDPServer::UDPPacketHdlr> packetHdlr;

		static void __stdcall PacketHdlr(NN<const Net::SocketUtil::AddressInfo> addr, UInt16 port, Data::ByteArrayR data, AnyType userData);
	public:
		WSDiscoveryClient(NN<Net::SocketFactory> sockf);
		~WSDiscoveryClient();

		Bool IsError() const;
		// Invoked on the UDP worker; userData must remain valid until destruction.
		void SetPacketHandler(Net::UDPServer::UDPPacketHdlr hdlr, AnyType userData);
		Bool Probe(Text::CStringNN type, Text::CStringNN ns, Text::CStringNN nsName) const;
	};
}
#endif
