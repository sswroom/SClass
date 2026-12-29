#ifndef _SM_NET_IAMSMARTCLIENT
#define _SM_NET_IAMSMARTCLIENT
#include "Net/IAMSmartAPI.h"

namespace Net
{
	class IAMSmartClient
	{
	private:
		IAMSmartAPI api;
		IAMSmartAPI::CEKInfo cek;
		Optional<Crypto::Cert::X509PrivKey> key;

		Bool PrepareCEK();
	public:
		IAMSmartClient(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Text::CStringNZ domain, Text::CStringNZ clientID, Text::CStringNZ clientSecret, Text::CStringNZ keyFile);
		~IAMSmartClient();

		Bool IsError() const;
		Bool GetToken(Text::CStringNZ code, Bool directLogin, NN<IAMSmartAPI::TokenInfo> token);
		Bool GetProfiles(NN<IAMSmartAPI::TokenInfo> token, Text::CStringNZ eMEFields, Text::CStringNZ profileFields, NN<IAMSmartAPI::ProfileInfo> profiles);
	};
}
#endif
