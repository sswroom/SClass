#ifndef _SM_NET_ACMECLIENT
#define _SM_NET_ACMECLIENT
#include "Net/ACMEConn.h"

namespace Net
{
	class ACMEClient
	{
	private:
		NN<Net::ACMEConn> acme;
		Bool keyReady;
		Bool accReady;

	public:
		ACMEClient(NN<Net::TCPClientFactory> clif, Text::CStringNZ serverHost, UInt16 port, Text::CStringZ keyFile);
		~ACMEClient();

		Bool IsError();
		Optional<Text::String> GetTermOfService();
		Optional<Text::String> GetWebsite();
		Optional<Text::String> GetAccountId();
		NN<Net::ACMEConn> GetConn();
	};
}
#endif
