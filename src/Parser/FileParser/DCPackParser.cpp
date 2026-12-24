#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "IO/VirtualPackageFileFast.h"
#include "Parser/FileParser/DCPackParser.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"

Parser::FileParser::DCPackParser::DCPackParser()
{
}

Parser::FileParser::DCPackParser::~DCPackParser()
{
}

Int32 Parser::FileParser::DCPackParser::GetName()
{
	return *(Int32*)"DCPP";
}

void Parser::FileParser::DCPackParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::PackageFile)
	{
		selector->AddFilter(CSTR("*.pac"), CSTR("PAC Package File"));
	}
}

IO::ParserType Parser::FileParser::DCPackParser::GetParserType()
{
	return IO::ParserType::PackageFile;
}

Optional<IO::ParsedObject> Parser::FileParser::DCPackParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UInt32 hdrEnd;
	UInt32 hdrOfst;
	UInt32 fileOfst;
	UInt32 thisOfst;
	UInt32 thisSize;

	UTF8Char name[49];
	UnsafeArray<UTF8Char> sptr;

	if (ReadLInt32(&hdr[0]) != 0x41544144 || ReadLInt32(&hdr[4]) != 0x504f5424)
	{
		return nullptr;
	}

	hdrEnd = ReadLUInt32(&hdr[56]) << 6;
	fileOfst = 0;
	hdrOfst = 64;
	NN<IO::VirtualPackageFile> pf;
	UInt8 buff[64];
	Text::Encoding enc(932);
	NEW_CLASSNN(pf, IO::VirtualPackageFileFast(fd->GetFullName()));

	while (hdrOfst < hdrEnd)
	{
		fd->GetRealData(hdrOfst, 64, BYTEARR(buff));
		thisOfst = ReadLUInt32(&buff[48]);
		thisSize = ReadLUInt32(&buff[56]);
		if (thisOfst != fileOfst || thisOfst != ReadLUInt32(&buff[52]))
		{
			pf.Delete();
			return nullptr;
		}
		sptr = enc.UTF8FromBytes(name, buff, 48, 0);
		pf->AddData(fd, thisOfst + hdrEnd, thisSize, IO::PackFileItem::HeaderType::No, CSTRZP(name, sptr), nullptr, nullptr, nullptr, 0);

		fileOfst += thisSize;
		hdrOfst += 64;
	}
	return pf;
}
