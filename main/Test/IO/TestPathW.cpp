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
	UTF8Char pattern[] = {'a', '*', '?'};
	if (IO::Path::IsSearchPattern(Text::CStringNZ(pattern, 1)) ||
		!IO::Path::IsSearchPattern(Text::CStringNZ(pattern, 2)) ||
		!IO::Path::IsSearchPattern(Text::CStringNZ(pattern + 2, 1)))
		return 9;
	UTF8Char terminatedPattern[] = {'a', 0, '*'};
	if (IO::Path::IsSearchPattern(Text::CStringNZ(terminatedPattern, 3)))
		return 11;
	UTF8Char ext[] = {'p', 'n', 'g', 'x'};
	Text::StrConcatC(path, UTF8STRC("file.old"));
	pathEnd = IO::Path::ReplaceExt(path, Text::CStringNZ(ext, 3));
	if (pathEnd != path + 8 || !Text::StrEqualsC(path, 8, UTF8STRC("file.png")))
		return 12;
	UTF8Char pathSlice[] = {'f', 'i', 'l', 'e', '.', 't', 'x', 't', 'x'};
	pathEnd = IO::Path::GetFileExt(path, Text::CStringNZ(pathSlice, 8));
	if (pathEnd != path + 3 || !Text::StrEqualsC(path, 3, UTF8STRC("txt")))
		return 13;
	if (!IO::Path::FilePathMatch(CSTR("abc.txt"), CSTR("a?c.txt")) ||
		!IO::Path::FilePathMatch(CSTR("abc.txt"), CSTR("*.txt")) ||
		IO::Path::FilePathMatch(CSTR("abc.txt"), CSTR("*.jpg")))
		return 14;
	path[0] = IO::Path::PATH_SEPERATOR;
	pathEnd = Text::StrConcatC(&path[1], UTF8STRC("abc.txt"));
	if (!IO::Path::FilePathMatch(CSTRZP(path, pathEnd), CSTR("abc.txt")))
		return 16;
	Text::StringBuilderUTF8 appended;
#if defined(_WIN32)
	UTF8Char absolutePath[] = {'C', ':', '\\', 'a', 'b', 'x'};
	if (!IO::Path::AppendPath(appended, Text::CStringNZ(absolutePath, 5)) ||
		!appended.Equals(UTF8STRC("C:\\ab")))
		return 15;
#else
	UTF8Char absolutePath[] = {'/', 'a', 'b', 'x'};
	if (!IO::Path::AppendPath(appended, Text::CStringNZ(absolutePath, 3)) ||
		!appended.Equals(UTF8STRC("/ab")))
		return 15;
#endif
	UTF8Char relativePath[] = {'a', '/', 'b', '/', '.', '.', '/', 'c', 'x'};
	pathEnd = IO::Path::GetRealPath(path, Text::CStringNZ(relativePath, 8));
	if (pathEnd != path + 3 || path[0] != 'a' || path[1] != IO::Path::PATH_SEPERATOR || path[2] != 'c' || path[3] != 0)
		return 10;
	if (!IO::Path::PathExists(CSTR(".")) || !IO::Path::PathExistsW(L"."))
		return 1;
	if (!IO::Path::GetProcessFileName(path).SetTo(pathEnd) ||
		!IO::Path::GetProcessFileNameW(wpath).SetTo(wpathEnd))
		return 2;
	if (!IO::Path::PathExists(CSTRZP(path, pathEnd)) || !IO::Path::PathExistsW(wpath))
		return 3;
	*pathEnd++ = IO::Path::PATH_SEPERATOR;
	*wpathEnd++ = (WChar)IO::Path::PATH_SEPERATOR;
	pathEnd = Text::StrConcatC(pathEnd, UTF8STRC("missing"));
	Text::StrConcat(wpathEnd, L"missing");
	if (IO::Path::PathExists(CSTRZP(path, pathEnd)) || IO::Path::PathExistsW(wpath))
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
