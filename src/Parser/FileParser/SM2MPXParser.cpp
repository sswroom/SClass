#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "IO/VirtualPackageFileFast.h"
#include "Parser/FileParser/SM2MPXParser.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"

Parser::FileParser::SM2MPXParser::SM2MPXParser()
{
}

Parser::FileParser::SM2MPXParser::~SM2MPXParser()
{
}

Int32 Parser::FileParser::SM2MPXParser::GetName()
{
	return *(Int32*)"SM2M";
}

void Parser::FileParser::SM2MPXParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::PackageFile)
	{
		selector->AddFilter(CSTR("*.sm2"), CSTR("SM2 Package File"));
		selector->AddFilter(CSTR("*.mpx"), CSTR("MPX Package File"));
	}
}

IO::ParserType Parser::FileParser::SM2MPXParser::GetParserType()
{
	return IO::ParserType::PackageFile;
}

Optional<IO::ParsedObject> Parser::FileParser::SM2MPXParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UInt8 rec[20];

	UTF8Char name[13];
	UnsafeArray<UTF8Char> sptr;

	if (ReadLUInt32(&hdr[0]) != 0x4D324D53 || ReadLUInt32(&hdr[4]) != 0x30315850)
	{
		return nullptr;
	}

	UInt32 cnt = ReadLUInt32(&hdr[8]);
	UInt32 endOfst = ReadLUInt32(&hdr[12]);
	UInt32 hdrOfst = 32;
	UInt32 lastOfst;
	if (cnt * 20 != endOfst - 32 || ReadLUInt32(&hdr[28]) != 32)
	{
		return nullptr;
	}

	UInt32 thisOfst;
	UInt32 thisSize;
	lastOfst = endOfst;
	NN<IO::VirtualPackageFile> pf;
	Text::Encoding enc(932);
	NEW_CLASSNN(pf, IO::VirtualPackageFileFast(fd->GetFullName()));
	while (hdrOfst < endOfst)
	{
		fd->GetRealData(hdrOfst, 20, BYTEARR(rec));
		thisOfst = ReadLUInt32(&rec[12]);
		thisSize = ReadLUInt32(&rec[16]);
		if (thisOfst < lastOfst)
		{
			pf.Delete();
			return nullptr;
		}

		sptr = enc.UTF8FromBytes(name, rec, 12, 0);
		pf->AddData(fd, thisOfst, thisSize, IO::PackFileItem::HeaderType::No, CSTRZP(name, sptr), nullptr, nullptr, nullptr, 0);

		lastOfst = thisOfst + thisSize;
		hdrOfst += 20;
	}

	return pf;
}
