#include "Stdafx.h"
#include "Core/Core.h"
#include "Text/CString.h"
#include "Text/MyString.h"
#include <type_traits>

static_assert(std::is_base_of<Text::StringBase<const UTF8Char>, Text::CStringNZ>::value, "CStringNZ must be a string base");
static_assert(std::is_base_of<Text::CStringNZ, Text::CStringZ>::value, "CStringZ must be a CStringNZ");
static_assert(!std::is_convertible<Text::CStringNZ, Text::CStringZ>::value, "A bounded string is not necessarily terminated");
static_assert(std::is_same<decltype(CSTR("x")), Text::CStringZ>::value, "String literals are terminated");
static_assert(std::is_same<decltype(CSTR("x").Substring(0)), Text::CStringZ>::value, "A suffix remains terminated");
static_assert(std::is_same<decltype(CSTR("x").SubstringNoZ(0, 1)), Text::CStringNZ>::value, "A bounded substring is not necessarily terminated");

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	const UTF8Char raw[] = {' ', 'a', 'b', ' '};
	Text::CStringNZ bounded(raw, sizeof(raw));
	Text::CStringNZ trimmed = bounded.TrimNZ();
	if (trimmed.leng != 2 || trimmed.v[0] != 'a' || trimmed.v[1] != 'b')
		return 1;
	Text::CStringNZ tail = bounded.SubstringNoZ(1, (UIntOS)-1);
	if (tail.leng != 3 || tail.v[0] != 'a' || tail.v[2] != ' ')
		return 1;

	Text::CStringZ terminated = CSTR("  abc");
	Text::CStringZ suffix = terminated.LTrim().Substring(1);
	if (suffix.leng != 2 || suffix.v[0] != 'b' || suffix.v[1] != 'c' || suffix.v[2] != 0)
		return 1;
	Text::CStringZ empty = terminated.Substring((UIntOS)-1);
	if (empty.leng != 0 || empty.v[0] != 0)
		return 1;
	Text::CStringZ fromPtr = Text::CStringZ::FromPtr(terminated.v);
	if (fromPtr.leng != terminated.leng)
		return 1;

//	UTF8Char sbuff[64];
//	UnsafeArray<UTF8Char> sptr;
	UIntOS i;
	i = Text::StrCharCnt((const UTF8Char*)"aBcDeFgHiJklmnopqrstuvwxyz");
	if (i != 26)
	{
		return 1;
	}

	i = Text::StrIndexOfChar((const UTF8Char*)"aBcDeFgHiJklmnopqrstuvwxyz", 'z');
	if (i != 25)
	{
		return 1;
	}

	i = Text::StrIndexOfChar((const UTF8Char*)"aBcDeFgHiJklmnopqrstuvwxyz", 'Z');
	if (i != INVALID_INDEX)
	{
		return 1;
	}

	i = Text::StrIndexOfCharC(UTF8STRC("aBcDeFgHiJklmnopqrstuvwxyz"), 'z');
	if (i != 25)
	{
		return 1;
	}

	i = Text::StrIndexOfCharC(UTF8STRC("aBcDeFgHiJklmnopqrstuvwxyz"), 'Z');
	if (i != INVALID_INDEX)
	{
		return 1;
	}


	return 0;
}
