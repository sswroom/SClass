#include "Stdafx.h"
#include "Core/Core.h"
#include "Net/WebServer/HTTPServerUtil.h"
#include "Text/MyString.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	UTF8Char buff[256];
	UnsafeArray<UTF8Char> sptr;

	sptr = Net::WebServer::HTTPServerUtil::EscapeHeader(buff, CSTR("a b\";%\xC3\xA9"));
	if (!Text::StrEqualsC(buff, (UIntOS)(sptr - buff), UTF8STRC("UTF-8''a%20b%22%3B%25%C3%A9")))
		return 1;

	sptr = Net::WebServer::HTTPServerUtil::EscapeHeader(buff, CSTR("!#$&+-._^`|~"));
	if (!Text::StrEqualsC(buff, (UIntOS)(sptr - buff), UTF8STRC("UTF-8''!#$&+-._^`|~")))
		return 2;

	sptr = Net::WebServer::HTTPServerUtil::EscapeHeader(buff, CSTR("*'()"));
	if (!Text::StrEqualsC(buff, (UIntOS)(sptr - buff), UTF8STRC("UTF-8''%2A%27%28%29")))
		return 3;

	sptr = Net::WebServer::HTTPServerUtil::EscapeHeaderQuote(buff, CSTR("a b;\"\\z\r\n"));
	if (!Text::StrEqualsC(buff, (UIntOS)(sptr - buff), UTF8STRC("a b;\\\"\\\\z%0D%0A")))
		return 4;

	sptr = Net::WebServer::HTTPServerUtil::EscapeHeaderQuote(buff, CSTR(""));
	if (!Text::StrEqualsC(buff, (UIntOS)(sptr - buff), UTF8STRC("")))
		return 5;

	return 0;
}
