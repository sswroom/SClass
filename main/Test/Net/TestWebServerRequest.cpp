#include "Stdafx.h"
#include "Core/Core.h"
#include "Net/OSSocketFactory.h"
#include "Net/TCPClient.h"
#include "Net/WebServer/WebServerRequest.h"
#include "Text/MyString.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Net::OSSocketFactory sockf(false);
	Net::TCPClient cli(sockf, nullptr);
	Net::SocketUtil::AddressInfo addr = {};
	Net::WebServer::WebServerRequest req(CSTR("/"), Net::WebUtil::RequestMethod::HTTP_GET, Net::WebServer::WebRequest::RequestProtocol::HTTP1_1, cli, addr, 0, 0);
	Int32 blocks = MemCountBlks();
	req.AddHeader(CSTR("Content-Type"), CSTR("old"));
	if (blocks > 0 && MemCountBlks() - blocks != 2)
		return 14;
	req.AddHeader(CSTR("content-type"), CSTR("new"));

	NN<Text::String> s;
	if (req.GetHeaderCnt() != 1 || !req.GetSHeader(CSTR("CONTENT-TYPE")).SetTo(s) || !s->Equals(UTF8STRC("new")))
		return 1;
	if (!req.GetHeaderName(0).SetTo(s) || !s->Equals(UTF8STRC("Content-Type")))
		return 2;
	if (!req.GetHeaderValue(0).SetTo(s) || !s->Equals(UTF8STRC("new")))
		return 3;
	UTF8Char buff[16];
	if (req.GetHeader(buff, CSTR("content-TYPE"), sizeof(buff)).IsNull() || !Text::StrEqualsC(buff, 3, UTF8STRC("new")))
		return 4;
	Text::StringBuilderUTF8 value;
	if (!req.GetHeaderC(value, CSTR("CONTENT-type")) || !value.Equals(CSTR("new")))
		return 5;

	Text::StringBuilderUTF8 longName;
	UIntOS i = 0;
	while (i++ < 300)
		longName.AppendUTF8Char('X');
	req.AddHeader(longName.ToCString(), CSTR("long"));
	Text::StringBuilderUTF8 lowerName;
	lowerName.AppendToLower(longName.ToString(), longName.GetLength());
	if (!req.GetSHeader(lowerName.ToCString()).SetTo(s) || !s->Equals(UTF8STRC("long")))
		return 6;
	Data::ArrayListStringNN names;
	if (req.GetHeaderNames(names) != 2 || names.GetCount() != 2 || req.GetHeaderName(2).NotNull() || req.GetHeaderValue(2).NotNull())
		return 7;
	Bool foundOriginal = false;
	Bool foundLong = false;
	i = 0;
	while (i < req.GetHeaderCnt())
	{
		NN<Text::String> name;
		NN<Text::String> headerValue;
		if (!req.GetHeaderName(i).SetTo(name) || !req.GetHeaderValue(i).SetTo(headerValue))
			return 8;
		if (name->Equals(UTF8STRC("Content-Type")) && headerValue->Equals(UTF8STRC("new")))
			foundOriginal = true;
		if (name->Equals(longName.ToCString()) && headerValue->Equals(UTF8STRC("long")))
			foundLong = true;
		i++;
	}
	if (!foundOriginal || !foundLong || req.GetSHeader(CSTR("Missing")).NotNull())
		return 9;
	req.AddHeader(CSTR("header-57198"), CSTR("first"));
	req.AddHeader(CSTR("header-188854"), CSTR("second"));
	if (!req.GetSHeader(CSTR("HEADER-57198")).SetTo(s) || !s->Equals(UTF8STRC("first")) ||
		!req.GetSHeader(CSTR("HEADER-188854")).SetTo(s) || !s->Equals(UTF8STRC("second")))
		return 10;
	req.AddHeader(CSTR("HEADER-188854"), CSTR("updated"));
	if (req.GetHeaderCnt() != 4 || !req.GetSHeader(CSTR("header-188854")).SetTo(s) || !s->Equals(UTF8STRC("updated")))
		return 11;

	Data::FastICaseStringMapNN<Text::String> map;
	NN<Text::String> key = Text::String::New(UTF8STRC("Mixed-Key"));
	NN<Text::String> val = Text::String::New(UTF8STRC("value"));
	map.PutNN(key, val);
	Data::FastICaseStringMapNN<Text::String> copy(map);
	if (map.IndexOfC(CSTR("mixed-key")) < 0 || !map.GetC(CSTR("MIXED-KEY")).SetTo(s) || !s->Equals(UTF8STRC("value")) ||
		!copy.GetC(CSTR("mixed-key")).SetTo(s) || !s->Equals(UTF8STRC("value")) || map.RemoveC(CSTR("MIXED-key")).IsNull() ||
		copy.RemoveNN(key).IsNull())
		return 12;
	Data::FastStringMapNN<Text::String> sensitive;
	sensitive.PutNN(key, val);
	if (sensitive.GetC(CSTR("mixed-key")).NotNull() || sensitive.GetNN(key).IsNull() || sensitive.RemoveNN(key).IsNull())
		return 13;
	key->Release();
	val->Release();
	return 0;
}
