#include "Stdafx.h"
#include "MyMemory.h"
#include "IO/VirtualPackageFileFast.h"
#include "Parser/FileParser/MRGParser.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"

Parser::FileParser::MRGParser::MRGParser()
{
}

Parser::FileParser::MRGParser::~MRGParser()
{
}

Int32 Parser::FileParser::MRGParser::GetName()
{
	return *(Int32*)"MRGP";
}

void Parser::FileParser::MRGParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::PackageFile)
	{
		selector->AddFilter(CSTR("*.mrg"), CSTR("MRG Package File"));
	}
}

IO::ParserType Parser::FileParser::MRGParser::GetParserType()
{
	return IO::ParserType::PackageFile;
}

Optional<IO::ParsedObject> Parser::FileParser::MRGParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UInt32 startOfst;
	UInt64 currOfst;
	UInt32 currSize;
	UInt32 hdrOfst;
	UInt8 rec[76];
	UTF8Char name[65];
	UnsafeArray<UTF8Char> sptr;

	if (ReadLUInt32(&hdr[0]) != 0x3067726D || ReadLUInt32(&hdr[4]) != 0x31)
	{
		return nullptr;
	}

	startOfst = ReadLUInt32(&hdr[8]);
	currOfst = startOfst;
	hdrOfst = 16;
	Text::Encoding enc(932);
	NN<IO::VirtualPackageFile> pf;
	NEW_CLASSNN(pf, IO::VirtualPackageFileFast(fd->GetFullName()));

	while (hdrOfst < startOfst)
	{
		fd->GetRealData(hdrOfst, 76, BYTEARR(rec));
		if (*(Int32*)&rec[68] != 0 || *(Int32*)&rec[72] != 0)
		{
			pf.Delete();
			return nullptr;
		}
		sptr = enc.UTF8FromBytes(name, rec, 64, 0);
		currSize = *(UInt32*)&rec[64];
		pf->AddData(fd, currOfst, currSize, IO::PackFileItem::HeaderType::No, CSTRZP(name, sptr), nullptr, nullptr, nullptr, 0);
		currOfst += currSize;
		hdrOfst += 76;
	}

	return pf;
}
