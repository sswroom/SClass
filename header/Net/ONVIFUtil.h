#ifndef _SM_NET_ONVIFUTIL
#define _SM_NET_ONVIFUTIL
#include "Data/ArrayListStringNN.h"
#include "Data/Duration.h"
#include "Net/SSLEngine.h"
#include "Net/TCPClientFactory.h"
#include "Net/WSDiscoveryClient.h"
#include "Text/EncodingFactory.h"
#include "Text/StringBuilderUTF8.h"
#include "Text/XMLDOM.h"

namespace Net
{
	class ONVIFUtil
	{
	private:
		static Optional<Text::XMLNode> FindElementByLocalName(NN<Text::XMLNode> node, Text::CStringNN name);
		static Bool ReadNodeText(NN<Text::XMLNode> node, NN<Text::StringBuilderUTF8> sb);
		static Bool SendSOAPRequest(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Text::CStringNN endpoint, Text::CStringNN action, Text::CStringNN body, Text::CString username, Text::CString password, Data::Duration timeOffset, NN<Text::XMLDocument> response, NN<Text::EncodingFactory> encFact, NN<Text::StringBuilderUTF8> error);
		static Bool ReadNodeUInt(NN<Text::XMLNode> parent, Text::CStringNN name, OutParam<UInt32> value);
		static void ParseDiscoveryNodes(NN<Text::XMLNode> node, NN<Data::ArrayListStringNN> endpoints);

	public:
		static Bool Probe(NN<Net::WSDiscoveryClient> discovery);
		// Appends unique addresses; the caller owns the strings and synchronizes access.
		static void ParseDiscoveryResponse(Data::ByteArrayR data, NN<Data::ArrayListStringNN> endpoints);
		static Bool GetDeviceTimeOffset(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Text::CStringNN endpoint, NN<Text::EncodingFactory> encFact, OutParam<Data::Duration> offset, NN<Text::StringBuilderUTF8> error);
		static Bool GetStreamURL(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Text::CStringNN endpoint, Text::CString username, Text::CString password, Data::Duration timeOffset, NN<Text::EncodingFactory> encFact, NN<Text::StringBuilderUTF8> streamURL, NN<Text::StringBuilderUTF8> error);
	};
}
#endif
