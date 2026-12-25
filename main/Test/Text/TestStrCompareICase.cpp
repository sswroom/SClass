#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/Core.h"
#include "Text/MyString.h"
#include "Text/MyStringW.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	const UTF8Char raw1[] = {'a', '2', 'x'};
	const UTF8Char raw2[] = {'A', '1', '0'};
	if (Text::StrCompareICaseC(raw1, 2, raw2, 3) != -1 ||
		Text::StrCompareC(raw1, 1, raw2, 1) != 1 ||
		Text::StrCompareC(raw1, 0, raw2, 0) != 0 ||
		Text::StrCompareC(raw1, 0, raw2, 1) != -1 ||
		Text::StrCompareC(raw1, 1, raw2, 0) != 1 ||
		Text::StrCompareICaseC(raw1, 1, raw2, 1) != 0)
		return 1;
	const UTF8Char nul1[] = {'a', 0, 'b'};
	const UTF8Char nul2[] = {'a', 0, 'c'};
	if (Text::StrCompareC(nul1, sizeof(nul1), nul2, sizeof(nul2)) != -1 ||
		Text::StrCompareICaseC(nul1, sizeof(nul1), nul2, sizeof(nul2)) != -1 ||
		Text::StrCompareC(UTF8STRC("file002x"), UTF8STRC("file2x")) != 0 ||
		Text::StrCompareICaseC(UTF8STRC("FILE002X"), UTF8STRC("file2x")) != 0 ||
		Text::StrCompareC(UTF8STRC("file2"), UTF8STRC("file10")) != -1 ||
		Text::StrCompareC(UTF8STRC("abc"), UTF8STRC("abcd")) != -1 ||
		Text::StrCompareC(UTF8STRC("x000"), UTF8STRC("x0")) != 0 ||
		Text::StrCompareC(UTF8STRC("x999999999999999999999"), UTF8STRC("x1000000000000000000000")) != -1)
		return 1;
	const UTF8Char digits1[] = {'9', '9'};
	const UTF8Char digits2[] = {'1', '0', '0'};
	if (Text::StrCompareC(digits1, sizeof(digits1), digits2, sizeof(digits2)) != -1 ||
		Text::StrCompareC(digits2, sizeof(digits2), digits1, sizeof(digits1)) != 1 ||
		Text::StrCompareICaseC(digits1, sizeof(digits1), digits2, sizeof(digits2)) != -1 ||
		Text::StrCompareC(UTF8STRC("x120"), UTF8STRC("x119")) != 1 ||
		Text::StrCompareC(UTF8STRC("x119"), UTF8STRC("x120")) != -1 ||
		Text::StrCompareC(UTF8STRC("x000a"), UTF8STRC("x0b")) != -1 ||
		Text::StrCompareC(UTF8STRC("x0"), UTF8STRC("x000a")) != -1 ||
		Text::StrCompareICaseC(UTF8STRC("X0012A003"), UTF8STRC("x12a3")) != 0 ||
		Text::StrCompareC(UTF8STRC("x199999999999999999999999"), UTF8STRC("x200000000000000000000000")) != -1)
		return 1;
	if (Text::StrCompareICaseCh("aBcDe1FgHiJk", "AbCdE1fGhIjK") != 0)
	{
		return 1;
	}
	if (Text::StrCompareICase((const UTF8Char*)"aBcDe1FgHiJk", (const UTF8Char*)"AbCdE1fGhIjK") != 0)
	{
		return 1;
	}
	if (Text::StrCompareICase(L"aBcDe1FgHiJk", L"AbCdE1fGhIjK") != 0)
	{
		return 1;
	}
	return 0;
}
