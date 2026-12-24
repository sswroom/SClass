#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "IO/VirtualPackageFileFast.h"
#include "Parser/FileParser/NFPParser.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"

Parser::FileParser::NFPParser::NFPParser()
{
}

Parser::FileParser::NFPParser::~NFPParser()
{
}

Int32 Parser::FileParser::NFPParser::GetName()
{
	return *(Int32*)"NFPP";
}

void Parser::FileParser::NFPParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::PackageFile)
	{
		selector->AddFilter(CSTR("*.nfp"), CSTR("NFP Package File"));
	}
}

IO::ParserType Parser::FileParser::NFPParser::GetParserType()
{
	return IO::ParserType::PackageFile;
}

typedef struct
{
	UInt8 fileName[12];
	UInt32 fileSize;
	Int64 reserved;
	UInt32 startOfst;
	UInt32 storeSize;
} NFPFileInfo;

Optional<IO::ParsedObject> Parser::FileParser::NFPParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UInt32 fileCnt;
	UInt32 fileOfst;
	UIntOS i;
	NFPFileInfo *fileInfo;
	UTF8Char sbuff[13];
	UnsafeArray<UTF8Char> sptr;

	if (!Text::StrStartsWithC(&hdr[0], 64, UTF8STRC("NFP2.0 (c)NOBORI 1997-2002")))
		return nullptr;

	fileCnt = ReadLUInt32(&hdr[52]);
	fileOfst = ReadLUInt32(&hdr[56]);
//	dataOfst = ReadLInt32(&hdr[60]);
	Text::Encoding enc(932);
	NN<IO::VirtualPackageFile> pf;
	NEW_CLASSNN(pf, IO::VirtualPackageFileFast(fd->GetFullName()));

	fileInfo = MemAlloc(NFPFileInfo, fileCnt);
	fd->GetRealData(fileOfst, fileCnt * sizeof(NFPFileInfo), Data::ByteArray((UInt8*)fileInfo, fileCnt * sizeof(NFPFileInfo)));
	i = 0;
	while (i < fileCnt)
	{
		sptr = enc.UTF8FromBytes(sbuff, fileInfo[i].fileName, 12, 0);
		pf->AddData(fd, fileInfo[i].startOfst, fileInfo[i].fileSize, IO::PackFileItem::HeaderType::No, CSTRZP(sbuff, sptr),nullptr, nullptr, nullptr, 0);
		i++;
	}
	MemFree(fileInfo);

	return pf;
}
