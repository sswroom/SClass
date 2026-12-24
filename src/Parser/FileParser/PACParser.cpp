#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/ByteBuffer.h"
#include "Core/ByteTool_C.h"
#include "IO/VirtualPackageFileFast.h"
#include "Parser/FileParser/PACParser.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"

Parser::FileParser::PACParser::PACParser()
{
}

Parser::FileParser::PACParser::~PACParser()
{
}

Int32 Parser::FileParser::PACParser::GetName()
{
	return *(Int32*)"PACP";
}

void Parser::FileParser::PACParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::PackageFile)
	{
		selector->AddFilter(CSTR("*.pac"), CSTR("PAC Package File"));
	}
}

IO::ParserType Parser::FileParser::PACParser::GetParserType()
{
	return IO::ParserType::PackageFile;
}

Optional<IO::ParsedObject> Parser::FileParser::PACParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UInt32 recCnt;
	UInt32 i;
	UInt32 j;
	UInt32 fileSize;
	UInt32 fileOfst;
	UInt32 nextOfst;
	UTF8Char fileName[256];
	UnsafeArray<UTF8Char> sptr;

	if (!fd->GetFullName()->EndsWithICase(UTF8STRC(".PAC")))
	{
		return nullptr;
	}
	if (*(Int32*)&hdr[0] != *(Int32*)"PAC ")
		return nullptr;
	recCnt = ReadLUInt32(&hdr[8]);
	if (recCnt == 0)
	{
		return nullptr;
	}
	if (recCnt * 40 + 2048 + 4 >= fd->GetDataSize())
		return nullptr;
	
	Data::ByteBuffer recBuff(40 * recCnt);
	if (fd->GetRealData(2052, 40 * recCnt, recBuff) != 40 * recCnt)
	{
		return nullptr;
	}

	NN<IO::VirtualPackageFile> pf;
	Text::Encoding enc(932);
	NEW_CLASSNN(pf, IO::VirtualPackageFileFast(fd->GetFullName()));
	
	j = 0;
	i = 0;
	nextOfst = recCnt * 40 + 2048 + 4;
	while (i < recCnt)
	{
		fileSize = ReadLUInt32(&recBuff[j + 32]);
		fileOfst = ReadLUInt32(&recBuff[j + 36]);
		if (fileOfst != nextOfst)
		{
			pf.Delete();
			return nullptr;
		}
		sptr = enc.UTF8FromBytes(fileName, &recBuff[j], 32, 0);
		pf->AddData(fd, fileOfst, fileSize, IO::PackFileItem::HeaderType::No, CSTRZP(fileName, sptr), nullptr, nullptr, nullptr, 0);

		nextOfst = fileOfst + fileSize;
		i++;
		j += 40;
	}
	return pf;
}
