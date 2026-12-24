#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/ByteBuffer.h"
#include "Core/ByteTool_C.h"
#include "IO/VirtualPackageFileFast.h"
#include "Parser/FileParser/BurikoArcParser.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"

Parser::FileParser::BurikoArcParser::BurikoArcParser()
{
}

Parser::FileParser::BurikoArcParser::~BurikoArcParser()
{
}

Int32 Parser::FileParser::BurikoArcParser::GetName()
{
	return *(Int32*)"BARC";
}

void Parser::FileParser::BurikoArcParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::PackageFile)
	{
		selector->AddFilter(CSTR("*.arc"), CSTR("ARC Package File"));
	}
}

IO::ParserType Parser::FileParser::BurikoArcParser::GetParserType()
{
	return IO::ParserType::PackageFile;
}

Optional<IO::ParsedObject> Parser::FileParser::BurikoArcParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UInt32 recCnt;
	UInt32 i;
	Int32 j;

	Int64 dataOfst;

	UInt32 fileSize;
	UInt32 fileOfst;
	UInt32 nextOfst;
	UTF8Char fileName[256];
	UnsafeArray<UTF8Char> sptr;

	if (!fd->GetFullName()->EndsWithICase(UTF8STRC(".ARC")))
	{
		return nullptr;
	}
	if (ReadLInt32(&hdr[0]) != 0x49525542 || ReadLInt32(&hdr[4]) != 0x41204f4b || ReadLInt32(&hdr[8]) != 0x30324352)
		return nullptr;
	recCnt = ReadLUInt32(&hdr[12]);
	if (recCnt == 0 || recCnt * 128 + 16 >= fd->GetDataSize())
	{
		return nullptr;
	}

	Data::ByteBuffer recBuff(recCnt * 128);
	if (fd->GetRealData(16, recCnt * 128, recBuff) != recCnt * 128)
	{
		return nullptr;
	}

	dataOfst = 16 + recCnt * 128;
	NN<IO::VirtualPackageFile> pf;
	Text::Encoding enc(932);
	NEW_CLASSNN(pf, IO::VirtualPackageFileFast(fd->GetFullName()));
	
	j = 0;
	i = 0;
	nextOfst = 0;
	while (i < recCnt)
	{
		fileOfst = ReadLUInt32(&recBuff[j + 96]);
		fileSize = ReadLUInt32(&recBuff[j + 100]);
		if (fileOfst != nextOfst)
		{
			pf.Delete();
			return nullptr;
		}
		sptr = enc.UTF8FromBytes(fileName, &recBuff[j], 96, 0);
		pf->AddData(fd, fileOfst + (UInt64)dataOfst, fileSize, IO::PackFileItem::HeaderType::No, CSTRZP(fileName, sptr), nullptr, nullptr, nullptr, 0);

		nextOfst = fileOfst + fileSize;
		i++;
		j += 128;
	}
	return pf;
}
