#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/Core.h"
#include "Text/MyString.h"
#include "Text/MyStringW.h"
#include "Text/TextBinEnc/Punycode.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	UTF8Char refbuff[256];
	UnsafeArray<UTF8Char> refPtr;
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;

	sptr = Text::TextBinEnc::Punycode::Encode(sbuff, CSTR("bücher"));
	if (!Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("xn--bcher-kva")))
		return 1;

	sptr = Text::TextBinEnc::Punycode::Encode(sbuff, CSTR("www.bücher.example"));
	if (!Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("www.xn--bcher-kva.example")))
		return 1;

	sptr = Text::TextBinEnc::Punycode::Encode(sbuff, CSTR("example.com"));
	if (!Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("example.com")))
		return 1;

	refPtr = Text::StrWChar_UTF8(refbuff, L"そのスピードで");

	sptr = Text::TextBinEnc::Punycode::Decode(sbuff, UTF8STRC("xn--d9juau41awczczp"));
	if (!Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), refbuff, (UIntOS)(refPtr - refbuff)))
		return 1;

	sptr = Text::TextBinEnc::Punycode::Decode(sbuff, (const UTF8Char*)"xn--d9juau41awczczpabcdef", 19);
	if (!Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), refbuff, (UIntOS)(refPtr - refbuff)))
		return 1;
	return 0;
}
