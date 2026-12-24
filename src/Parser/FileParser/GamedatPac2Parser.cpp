#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/ByteBuffer.h"
#include "Core/ByteTool_C.h"
#include "IO/VirtualPackageFileFast.h"
#include "Parser/FileParser/GamedatPac2Parser.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"

Parser::FileParser::GamedatPac2Parser::GamedatPac2Parser()
{
}

Parser::FileParser::GamedatPac2Parser::~GamedatPac2Parser()
{
}

Int32 Parser::FileParser::GamedatPac2Parser::GetName()
{
	return *(Int32*)"GDAT";
}

void Parser::FileParser::GamedatPac2Parser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::PackageFile)
	{
		selector->AddFilter(CSTR("*.dat"), CSTR("DAT Package File"));
	}
}

IO::ParserType Parser::FileParser::GamedatPac2Parser::GetParserType()
{
	return IO::ParserType::PackageFile;
}

Optional<IO::ParsedObject> Parser::FileParser::GamedatPac2Parser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UInt32 recCnt;
	UInt32 i;
	UInt32 j;
	UInt32 fileSize;
	UInt32 fileOfst;
	UInt32 dataOfst;
	UInt32 nextOfst;
	UTF8Char fileName[256];
	UnsafeArray<UTF8Char> sptr;

	if (!fd->GetFullName()->EndsWithICase(UTF8STRC(".dat")))
	{
		return nullptr;
	}
	if (ReadLInt32(&hdr[0]) != 0x454d4147 || ReadLInt32(&hdr[4]) != 0x20544144 || ReadLInt32(&hdr[8]) != 0x32434150)
		return nullptr;
	recCnt = ReadLUInt32(&hdr[12]);
	if (recCnt == 0 || recCnt >= 65536)
		return nullptr;

	Data::ByteBuffer recBuff(recCnt * 40);
	if (fd->GetRealData(16, recCnt * 40, recBuff) != recCnt * 40)
	{
		return nullptr;
	}

	NN<IO::VirtualPackageFile> pf;
	Text::Encoding enc(932);
	NEW_CLASSNN(pf, IO::VirtualPackageFileFast(fd->GetFullName()));
	
	j = recCnt * 32;
	i = 0;
	dataOfst = 16 + recCnt * 40;
	nextOfst = 0;
	while (i < recCnt)
	{
		fileOfst = ReadLUInt32(&recBuff[j + 0]);
		fileSize = ReadLUInt32(&recBuff[j + 4]);
		if (fileOfst != nextOfst)
		{
			pf.Delete();
			return nullptr;
		}
		sptr = enc.UTF8FromBytes(fileName, &recBuff[i * 32], 32, 0);
		pf->AddData(fd, fileOfst + (UInt64)dataOfst, fileSize, IO::PackFileItem::HeaderType::No, CSTRZP(fileName, sptr), nullptr, nullptr, nullptr, 0);

		nextOfst = fileOfst + fileSize;
		i++;
		j += 8;
	}
	return pf;
}
