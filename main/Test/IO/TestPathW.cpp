#include "Stdafx.h"
#include "Core/Core.h"
#include "IO/Path.h"
#include "Text/MyString.h"
#include "Text/MyStringW.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	UTF8Char path[4096];
	WChar wpath[4096];
	UnsafeArray<UTF8Char> pathEnd;
	UnsafeArray<WChar> wpathEnd;
	if (!IO::Path::PathExists(U8STR("."), 1) || !IO::Path::PathExistsW(L"."))
		return 1;
	if (!IO::Path::GetProcessFileName(path).SetTo(pathEnd) ||
		!IO::Path::GetProcessFileNameW(wpath).SetTo(wpathEnd))
		return 2;
	if (!IO::Path::PathExists(path, (UIntOS)(pathEnd - path)) || !IO::Path::PathExistsW(wpath))
		return 3;
	*pathEnd++ = IO::Path::PATH_SEPERATOR;
	*wpathEnd++ = (WChar)IO::Path::PATH_SEPERATOR;
	pathEnd = Text::StrConcatC(pathEnd, UTF8STRC("missing"));
	Text::StrConcat(wpathEnd, L"missing");
	if (IO::Path::PathExists(path, (UIntOS)(pathEnd - path)) || IO::Path::PathExistsW(wpath))
		return 4;
#if defined(_WIN32) && !defined(_WIN32_WCE)
	WChar fullPath[4096];
	WChar currDir[4096];
	UnsafeArray<WChar> currDirEnd;
	if (!IO::Path::GetCurrDirectoryW(currDir).SetTo(currDirEnd))
		return 5;
	if (IO::Path::GetFullPathW(fullPath, L".") != &fullPath[currDirEnd - currDir] ||
		!Text::StrEquals(fullPath, currDir))
		return 6;
	if (currDirEnd[-1] != '\\')
		*currDirEnd++ = '\\';
	currDirEnd = Text::StrConcat(currDirEnd, L"path-test-nonexistent");
	if (IO::Path::GetFullPathW(fullPath, L".\\missing\\..\\path-test-nonexistent") != &fullPath[currDirEnd - currDir] ||
		!Text::StrEquals(fullPath, currDir))
		return 7;
	fullPath[0] = 'x';
	if (IO::Path::GetFullPathW(fullPath, L"") != fullPath || fullPath[0] != 0)
		return 8;
#endif
	return 0;
}
