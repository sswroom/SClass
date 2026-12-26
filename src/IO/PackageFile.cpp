#include "Stdafx.h"
#include "MyMemory.h"
#include "IO/PackageFile.h"

//#define VERBOSE
#if defined(VERBOSE)
#include <stdio.h>
#endif

IO::PackageFile::PackageFile(NN<Text::String> fileName) : IO::ParsedObject(fileName)
{
}

IO::PackageFile::PackageFile(Text::CStringNZ fileName) : IO::ParsedObject(fileName)
{
}

IO::PackageFile::~PackageFile()
{
}

IO::ParserType IO::PackageFile::GetParserType() const
{
	return IO::ParserType::PackageFile;
}


Optional<IO::StreamData> IO::PackageFile::GetItemStmDataNew(Text::CStringNN name) const
{
	UIntOS index = GetItemIndex(name);
	if (index == INVALID_INDEX)
	{
		return nullptr;
	}
#if defined(VERBOSE)
	printf("PackageFile: Found item %s in index %d\r\n", name.v.Ptr(), (UInt32)index);
#endif
	return this->GetItemStmDataNew(index);
}

Optional<IO::StreamData> IO::PackageFile::GetItemStmDataPathNew(Text::CStringNN path) const
{
	UIntOS i = path.IndexOf('\\');
	UIntOS j = path.IndexOf('/');
	if (i == INVALID_INDEX)
		i = j;
	else if (j == INVALID_INDEX)
	{
	}
	else if (i > j)
		i = j;
	if (i == INVALID_INDEX)
	{
		i = GetItemIndex(path);
		if (i == INVALID_INDEX)
			return nullptr;
		return this->GetItemStmDataNew(i);
	}
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr;
	if (i < 64)
	{
		sptr = Text::StrConcatC(sbuff, path.v, i);
		path = path.Substring(i + 1);
		j = GetItemIndex(CSTRZP(sbuff, sptr));
	}
	else
	{
		UnsafeArray<UTF8Char> tmpBuff = MemAllocArr(UTF8Char, i + 1);
		sptr = Text::StrConcatC(tmpBuff, path.v, i);
		path = path.Substring(i + 1);
		j = GetItemIndex(CSTRZP(tmpBuff, sptr));
		MemFreeArr(tmpBuff);
	}
	if (j == INVALID_INDEX)
		return nullptr;
	Bool thisNeedRelease;
	NN<IO::PackageFile> pkg;
	if (GetItemPack(j, thisNeedRelease).SetTo(pkg))
	{
		Optional<IO::StreamData> ret = pkg->GetItemStmDataPathNew(path);
		if (thisNeedRelease)
		{
			pkg.Delete();
		}
		return ret;
	}
	return nullptr;
}

Optional<IO::PackageFile> IO::PackageFile::GetItemPack(Text::CStringNZ path, OutParam<Bool> needRelease) const
{
	UIntOS i = path.IndexOf('\\');
	UIntOS j = path.IndexOf('/');
	if (i == INVALID_INDEX)
		i = j;
	else if (j == INVALID_INDEX)
	{
	}
	else if (i > j)
		i = j;
	if (i == INVALID_INDEX)
	{
		i = GetItemIndex(path);
		if (i == INVALID_INDEX)
			return nullptr;
		return this->GetItemPack(i, needRelease);
	}
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr;
	if (i < 64)
	{
		sptr = Text::StrConcatC(sbuff, path.v, i);
		path = path.Substring(i + 1);
		j = GetItemIndex(CSTRZP(sbuff, sptr));
	}
	else
	{
		UnsafeArray<UTF8Char> tmpBuff = MemAllocArr(UTF8Char, i + 1);
		sptr = Text::StrConcatC(tmpBuff, path.v, i);
		path = path.Substring(i + 1);
		j = GetItemIndex(CSTRZP(tmpBuff, sptr));
		MemFreeArr(tmpBuff);
	}
	if (j == INVALID_INDEX)
		return nullptr;
	Bool thisNeedRelease;
	NN<IO::PackageFile> pkg;
	if (GetItemPack(j, thisNeedRelease).SetTo(pkg))
	{
		if (path.leng == 0)
		{
			needRelease.Set(thisNeedRelease);
			return pkg;
		}
		Optional<IO::PackageFile> ret = pkg->GetItemPack(path, needRelease);
		if (thisNeedRelease)
		{
			pkg.Delete();
		}
		return ret;
	}
	return nullptr;
}
