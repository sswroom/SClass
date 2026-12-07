#include "Stdafx.h"
#include "Crypto/Hash/SHA1.h"
#include "Data/UUID.h"
#include "IO/MemoryStream.h"
#include "Net/HTTPClient.h"
#include "Net/ONVIFUtil.h"
#include "Text/TextBinEnc/Base64Enc.h"
#include "Text/XML.h"
#include "Text/XMLDOM.h"

Optional<Text::XMLNode> Net::ONVIFUtil::FindElementByLocalName(NN<Text::XMLNode> node, Text::CStringNN name)
{
	Optional<Text::String> nodeName = node->name;
	NN<Text::String> n;
	if (node->GetNodeType() == Text::XMLNode::NodeType::Element && nodeName.SetTo(n))
	{
		UIntOS colon = n->LastIndexOf(':');
		if (colon != INVALID_INDEX)
		{
			if (Text::CStringNN(&n->v[colon + 1], n->leng - colon - 1).Equals(name.v, name.leng))
				return node;
		}
		else if (n->Equals(name.v, name.leng))
		{
			return node;
		}
	}

	UIntOS i = 0;
	UIntOS cnt = node->GetChildCnt();
	while (i < cnt)
	{
		Optional<Text::XMLNode> child = node->GetChild(i++);
		NN<Text::XMLNode> childNode;
		if (child.SetTo(childNode))
		{
			Optional<Text::XMLNode> found = FindElementByLocalName(childNode, name);
			if (found.NotNull())
				return found;
		}
	}
	return nullptr;
}

Bool Net::ONVIFUtil::ReadNodeText(NN<Text::XMLNode> node, NN<Text::StringBuilderUTF8> sb)
{
	sb->ClearStr();
	node->GetInnerText(sb);
	sb->Trim();
	return sb->GetLength() > 0;
}

Bool Net::ONVIFUtil::SendSOAPRequest(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Text::CStringNN endpoint, Text::CStringNN action, Text::CStringNN body, Text::CString username, Text::CString password, Data::Duration timeOffset, NN<Text::XMLDocument> response, NN<Text::EncodingFactory> encFact, NN<Text::StringBuilderUTF8> error)
{
	error->ClearStr();
	// Avoid HTTPMyClient's write-side shutdown: some ONVIF devices close without replying.
	NN<Net::HTTPClient> cli = Net::HTTPClient::CreateClient(clif, ssl, nullptr, true, endpoint.StartsWithICase(UTF8STRC("https://")));
	cli->SetTimeout(Data::Duration(10000));
	if (!cli->Connect(endpoint, Net::WebUtil::RequestMethod::HTTP_POST, 0, 0, false))
	{
		error->AppendC(UTF8STRC("Could not connect to the ONVIF service."));
		cli.Delete();
		return false;
	}
	cli->AddHeaderC(CSTR("Accept"), CSTR("application/soap+xml, text/xml"));
	cli->AddHeaderC(CSTR("Connection"), CSTR("close"));

	Text::StringBuilderUTF8 request;
	Data::UUID messageID;
	messageID.GenerateV4();
	Text::StringBuilderUTF8 messageIDStr;
	messageID.ToString(messageIDStr);
	NN<Text::String> escapedAction = Text::XML::ToNewXMLTextLite(action.v);
	NN<Text::String> escapedEndpoint = Text::XML::ToNewXMLTextLite(endpoint.v);
	request.AppendC(UTF8STRC("<s:Envelope xmlns:s=\"http://www.w3.org/2003/05/soap-envelope\"><s:Header><wsa:Action s:mustUnderstand=\"1\" xmlns:wsa=\"http://www.w3.org/2005/08/addressing\">"));
	request.Append(escapedAction->ToCString());
	escapedAction->Release();
	request.AppendC(UTF8STRC("</wsa:Action><wsa:MessageID xmlns:wsa=\"http://www.w3.org/2005/08/addressing\">urn:uuid:"));
	request.Append(messageIDStr.ToCString());
	request.AppendC(UTF8STRC("</wsa:MessageID><wsa:To xmlns:wsa=\"http://www.w3.org/2005/08/addressing\">"));
	request.Append(escapedEndpoint->ToCString());
	escapedEndpoint->Release();
	request.AppendC(UTF8STRC("</wsa:To><wsa:ReplyTo xmlns:wsa=\"http://www.w3.org/2005/08/addressing\"><wsa:Address>http://www.w3.org/2005/08/addressing/anonymous</wsa:Address></wsa:ReplyTo>"));
	Text::CStringNN user;
	Text::CStringNN pass;
	if (username.SetTo(user) && user.leng > 0 && password.SetTo(pass))
	{
		Data::UUID uuid;
		uuid.GenerateV4();
		UTF8Char timeBuff[64];
		UnsafeArray<UTF8Char> timeEnd = (Data::Timestamp::UtcNow() + timeOffset).ToString(timeBuff, "yyyy-MM-ddTHH:mm:ssZ");
		UIntOS timeLen = (UIntOS)(timeEnd - timeBuff);

		Crypto::Hash::SHA1 sha1;
		sha1.Calc(uuid.GetBytes(), 16);
		sha1.Calc(timeBuff, timeLen);
		sha1.Calc(pass.v, pass.leng);
		UInt8 digest[20];
		sha1.GetValue(digest);

		Text::StringBuilderUTF8 nonce64;
		Text::StringBuilderUTF8 digest64;
		Text::TextBinEnc::Base64Enc b64;
		b64.EncodeBin(nonce64, uuid.GetBytes(), 16);
		b64.EncodeBin(digest64, digest, 20);
		NN<Text::String> escapedUser = Text::XML::ToNewXMLTextLite(user.v);

		request.AppendC(UTF8STRC("<wsse:Security s:mustUnderstand=\"true\" xmlns:wsse=\"http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-secext-1.0.xsd\" xmlns:wsu=\"http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-wssecurity-utility-1.0.xsd\"><wsse:UsernameToken><wsse:Username>"));
		request.Append(escapedUser->ToCString());
		escapedUser->Release();
		request.AppendC(UTF8STRC("</wsse:Username><wsse:Password Type=\"http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-username-token-profile-1.0#PasswordDigest\">"));
		request.Append(digest64.ToCString());
		request.AppendC(UTF8STRC("</wsse:Password><wsse:Nonce EncodingType=\"http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-soap-message-security-1.0#Base64Binary\">"));
		request.Append(nonce64.ToCString());
		request.AppendC(UTF8STRC("</wsse:Nonce><wsu:Created>"));
		request.AppendC(timeBuff, timeLen);
		request.AppendC(UTF8STRC("</wsu:Created></wsse:UsernameToken></wsse:Security></s:Header><s:Body>"));
	}
	else
	{
		request.AppendC(UTF8STRC("</s:Header><s:Body>"));
	}
	request.Append(body);
	request.AppendC(UTF8STRC("</s:Body></s:Envelope>"));

	Text::StringBuilderUTF8 contentType;
	contentType.AppendC(UTF8STRC("application/soap+xml; charset=utf-8; action=\""));
	contentType.Append(action);
	contentType.AppendUTF8Char('"');
	if (!cli->WriteContent(contentType.ToCString(), request.ToCString()))
	{
		error->AppendC(UTF8STRC("Could not write the ONVIF request."));
		cli.Delete();
		return false;
	}

	Bool succ = false;
	Int32 status = cli->GetRespStatus();
	if (status == 200)
	{
		IO::MemoryStream mstm;
		if (cli->ReadAllContent(mstm, 4096, 1048576))
		{
			UIntOS size;
			UnsafeArray<UInt8> buff = mstm.GetBuff(size);
			succ = response->ParseBuff(encFact, buff, size);
		}
		if (!succ)
			error->AppendC(UTF8STRC("Could not read or parse the ONVIF response."));
	}
	else
	{
		if (status == 0)
		{
			error->AppendC(UTF8STRC("The ONVIF service did not return an HTTP response."));
		}
		else
		{
			error->AppendC(UTF8STRC("ONVIF service returned HTTP "));
			error->AppendI32(status);
			IO::MemoryStream mstm;
			if (cli->ReadAllContent(mstm, 4096, 1048576))
			{
				UIntOS size;
				UnsafeArray<UInt8> buff = mstm.GetBuff(size);
				Text::XMLDocument faultDoc;
				NN<Text::XMLNode> fault;
				NN<Text::XMLNode> reason;
				NN<Text::XMLNode> textNode;
				Text::StringBuilderUTF8 text;
				if (faultDoc.ParseBuff(encFact, buff, size) &&
					FindElementByLocalName(faultDoc, CSTR("Fault")).SetTo(fault) &&
					FindElementByLocalName(fault, CSTR("Reason")).SetTo(reason) &&
					FindElementByLocalName(reason, CSTR("Text")).SetTo(textNode) &&
					ReadNodeText(textNode, text))
				{
					if (text.GetLength() > 512)
						text.TrimToLength(512);
					error->AppendC(UTF8STRC(": "));
					error->Append(text.ToCString());
				}
			}
		}
	}
	cli.Delete();
	return succ;
}

Bool Net::ONVIFUtil::ReadNodeUInt(NN<Text::XMLNode> parent, Text::CStringNN name, OutParam<UInt32> value)
{
	NN<Text::XMLNode> node;
	Text::StringBuilderUTF8 text;
	return FindElementByLocalName(parent, name).SetTo(node) && ReadNodeText(node, text) && text.ToUInt32(value);
}

Bool Net::ONVIFUtil::GetDeviceTimeOffset(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Text::CStringNN endpoint, NN<Text::EncodingFactory> encFact, OutParam<Data::Duration> offset, NN<Text::StringBuilderUTF8> error)
{
	Text::XMLDocument response;
	if (!SendSOAPRequest(clif, ssl, endpoint, CSTR("http://www.onvif.org/ver10/device/wsdl/GetSystemDateAndTime"), CSTR("<tds:GetSystemDateAndTime xmlns:tds=\"http://www.onvif.org/ver10/device/wsdl\"/>"), nullptr, nullptr, Data::Duration(0), response, encFact, error))
		return false;

	NN<Text::XMLNode> utc;
	NN<Text::XMLNode> date;
	NN<Text::XMLNode> time;
	UInt32 year;
	UInt32 month;
	UInt32 day;
	UInt32 hour;
	UInt32 minute;
	UInt32 second;
	if (!FindElementByLocalName(response, CSTR("UTCDateTime")).SetTo(utc) ||
		!FindElementByLocalName(utc, CSTR("Date")).SetTo(date) ||
		!FindElementByLocalName(utc, CSTR("Time")).SetTo(time) ||
		!ReadNodeUInt(date, CSTR("Year"), year) ||
		!ReadNodeUInt(date, CSTR("Month"), month) ||
		!ReadNodeUInt(date, CSTR("Day"), day) ||
		!ReadNodeUInt(time, CSTR("Hour"), hour) ||
		!ReadNodeUInt(time, CSTR("Minute"), minute) ||
		!ReadNodeUInt(time, CSTR("Second"), second) ||
		year < 1 || year > 9999 || month < 1 || month > 12 ||
		day < 1 || day > Data::DateTimeUtil::DayInMonth((Int32)year, (UInt8)month) ||
		hour > 23 || minute > 59 || second > 59)
	{
		error->AppendC(UTF8STRC("The device returned an invalid UTC date or time."));
		return false;
	}
	Data::Timestamp deviceTime = Data::Timestamp::FromTimeValue((Int32)year, (UInt8)month, (UInt8)day, (UInt8)hour, (UInt8)minute, (UInt8)second, 0, 0);
	offset.Set(deviceTime - Data::Timestamp::UtcNow());
	return true;
}

Bool Net::ONVIFUtil::Probe(NN<Net::WSDiscoveryClient> discovery)
{
	return discovery->Probe(CSTR("NetworkVideoTransmitter"), CSTR("http://www.onvif.org/ver10/network/wsdl"), CSTR("dn"));
}

void Net::ONVIFUtil::ParseDiscoveryNodes(NN<Text::XMLNode> node, NN<Data::ArrayListStringNN> endpoints)
{
	NN<Text::String> name;
	if (node->GetNodeType() == Text::XMLNode::NodeType::Element && node->name.SetTo(name))
	{
		UIntOS colon = name->LastIndexOf(':');
		UIntOS startName = colon == INVALID_INDEX ? 0 : colon + 1;
		if (Text::CStringNN(&name->v[startName], name->leng - startName).Equals(UTF8STRC("XAddrs")))
		{
			Text::StringBuilderUTF8 text;
			if (ReadNodeText(node, text))
			{
				UnsafeArray<UTF8Char> ptr = text.v;
				UIntOS pos = 0;
				while (pos < text.GetLength())
				{
					while (pos < text.GetLength() && (ptr[pos] == ' ' || ptr[pos] == '\t' || ptr[pos] == '\r' || ptr[pos] == '\n'))
						pos++;
					UIntOS start = pos;
					while (pos < text.GetLength() && ptr[pos] != ' ' && ptr[pos] != '\t' && ptr[pos] != '\r' && ptr[pos] != '\n')
						pos++;
					if (pos > start)
					{
						Text::CStringNN endpoint(&ptr[start], pos - start);
						if (endpoints->IndexOfC(endpoint) == INVALID_INDEX)
							endpoints->Add(Text::String::New(endpoint));
					}
				}
			}
		}
	}
	UIntOS i = 0;
	while (i < node->GetChildCnt())
	{
		NN<Text::XMLNode> child;
		if (node->GetChild(i++).SetTo(child))
			ParseDiscoveryNodes(child, endpoints);
	}
}

void Net::ONVIFUtil::ParseDiscoveryResponse(Data::ByteArrayR data, NN<Data::ArrayListStringNN> endpoints)
{
	Text::EncodingFactory encFact;
	Text::XMLDocument doc;
	if (doc.ParseBuff(encFact, data.Arr(), data.GetSize()))
		ParseDiscoveryNodes(doc, endpoints);
}

Bool Net::ONVIFUtil::GetStreamURL(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Text::CStringNN endpoint, Text::CString username, Text::CString password, Data::Duration timeOffset, NN<Text::EncodingFactory> encFact, NN<Text::StringBuilderUTF8> streamURL, NN<Text::StringBuilderUTF8> error)
{
	streamURL->ClearStr();
	error->ClearStr();
	Text::StringBuilderUTF8 request;
	NN<Text::XMLDocument> response;
	NN<Text::XMLNode> valueNode;

	NEW_CLASSNN(response, Text::XMLDocument());
	request.AppendC(UTF8STRC("<tds:GetCapabilities xmlns:tds=\"http://www.onvif.org/ver10/device/wsdl\"><tds:Category>Media</tds:Category></tds:GetCapabilities>"));
	if (!SendSOAPRequest(clif, ssl, endpoint, CSTR("http://www.onvif.org/ver10/device/wsdl/GetCapabilities"), request.ToCString(), username, password, timeOffset, response, encFact, error))
	{
		Text::StringBuilderUTF8 detail;
		detail.Append(error->ToCString());
		error->ClearStr();
		error->AppendC(UTF8STRC("GetCapabilities: "));
		error->Append(detail.ToCString());
		response.Delete();
		return false;
	}

	Optional<Text::XMLNode> mediaNode = FindElementByLocalName(response, CSTR("Media"));
	Optional<Text::XMLNode> mediaXAddr = nullptr;
	NN<Text::XMLNode> mediaNodeNN;
	if (mediaNode.SetTo(mediaNodeNN))
		mediaXAddr = FindElementByLocalName(mediaNodeNN, CSTR("XAddr"));
	Text::StringBuilderUTF8 mediaEndpoint;
	if (mediaXAddr.SetTo(valueNode))
		ReadNodeText(valueNode, mediaEndpoint);
	response.Delete();
	if (mediaEndpoint.GetLength() == 0)
	{
		error->ClearStr();
		error->AppendC(UTF8STRC("The ONVIF device did not return a media service address"));
		return false;
	}

	request.ClearStr();
	request.AppendC(UTF8STRC("<trt:GetProfiles xmlns:trt=\"http://www.onvif.org/ver10/media/wsdl\"/>"));
	NEW_CLASSNN(response, Text::XMLDocument());
	if (!SendSOAPRequest(clif, ssl, mediaEndpoint.ToCString(), CSTR("http://www.onvif.org/ver10/media/wsdl/GetProfiles"), request.ToCString(), username, password, timeOffset, response, encFact, error))
	{
		Text::StringBuilderUTF8 detail;
		detail.Append(error->ToCString());
		error->ClearStr();
		error->AppendC(UTF8STRC("GetProfiles: "));
		error->Append(detail.ToCString());
		response.Delete();
		return false;
	}
	Optional<Text::XMLNode> profiles = FindElementByLocalName(response, CSTR("Profiles"));
	NN<Text::XMLNode> profileNode;
	NN<Text::XMLAttrib> tokenAttr;
	if (!profiles.SetTo(profileNode) || !profileNode->GetFirstAttrib(CSTR("token")).SetTo(tokenAttr) || tokenAttr->value.IsNull())
	{
		response.Delete();
		error->ClearStr();
		error->AppendC(UTF8STRC("The ONVIF device did not return a media profile"));
		return false;
	}
	Text::StringBuilderUTF8 token;
	NN<Text::String> tokenValue;
	if (!tokenAttr->value.SetTo(tokenValue))
	{
		response.Delete();
		error->ClearStr();
		error->AppendC(UTF8STRC("The ONVIF device returned a media profile without a token"));
		return false;
	}
	token.Append(tokenValue->ToCString());
	response.Delete();

	Text::StringBuilderUTF8 escapedToken;
	NN<Text::String> tokenXML = Text::XML::ToNewXMLTextLite(token.v.Ptr());
	escapedToken.Append(tokenXML->ToCString());
	tokenXML->Release();
	request.ClearStr();
	request.AppendC(UTF8STRC("<trt:GetStreamUri xmlns:trt=\"http://www.onvif.org/ver10/media/wsdl\" xmlns:tt=\"http://www.onvif.org/ver10/schema\"><trt:StreamSetup><tt:Stream>RTP-Unicast</tt:Stream><tt:Transport><tt:Protocol>RTSP</tt:Protocol></tt:Transport></trt:StreamSetup><trt:ProfileToken>"));
	request.Append(escapedToken.ToCString());
	request.AppendC(UTF8STRC("</trt:ProfileToken></trt:GetStreamUri>"));
	NEW_CLASSNN(response, Text::XMLDocument());
	if (!SendSOAPRequest(clif, ssl, mediaEndpoint.ToCString(), CSTR("http://www.onvif.org/ver10/media/wsdl/GetStreamUri"), request.ToCString(), username, password, timeOffset, response, encFact, error))
	{
		Text::StringBuilderUTF8 detail;
		detail.Append(error->ToCString());
		error->ClearStr();
		error->AppendC(UTF8STRC("GetStreamUri: "));
		error->Append(detail.ToCString());
		response.Delete();
		return false;
	}
	Optional<Text::XMLNode> uriNode = FindElementByLocalName(response, CSTR("Uri"));
	streamURL->ClearStr();
	Bool hasURI = uriNode.SetTo(valueNode) && ReadNodeText(valueNode, streamURL);
	response.Delete();
	if (!hasURI || !streamURL->ToCString().StartsWithICase(UTF8STRC("rtsp://")))
	{
		streamURL->ClearStr();
		error->ClearStr();
		error->AppendC(UTF8STRC("The ONVIF device returned an invalid RTSP stream URI"));
		return false;
	}

	return true;
}
