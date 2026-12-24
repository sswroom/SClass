#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/ByteBuffer.h"
#include "IO/VirtualPackageFileFast.h"
#include "Parser/FileParser/X13Parser.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"

Parser::FileParser::X13Parser::X13Parser()
{
}

Parser::FileParser::X13Parser::~X13Parser()
{
}

Int32 Parser::FileParser::X13Parser::GetName()
{
	//From Hooligans
	return *(Int32*)"X13P";
}

void Parser::FileParser::X13Parser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::MapLayer)
	{
		selector->AddFilter(CSTR("*.x13"), CSTR("X13 (Hooligans) Package File"));
	}
}

IO::ParserType Parser::FileParser::X13Parser::GetParserType()
{
	return IO::ParserType::PackageFile;
}

Optional<IO::ParsedObject> Parser::FileParser::X13Parser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UIntOS buffOfst;
	UTF8Char name[49];
	UnsafeArray<UTF8Char> sptr;

	if (ReadLUInt32(&hdr[0]) != 0x4B434150 || (ReadLUInt32(&hdr[4]) + ReadLUInt32(&hdr[8])) != fd->GetDataSize() || (ReadLUInt32(&hdr[8]) & 63) != 0)
	{
		return nullptr;
	}

	NN<IO::VirtualPackageFile> pf;
	Text::Encoding enc;
	Data::ByteBuffer recHdrs(ReadLUInt32(&hdr[8]));
	fd->GetRealData(ReadLUInt32(&hdr[4]), ReadLUInt32(&hdr[8]), recHdrs);
	NEW_CLASSNN(pf, IO::VirtualPackageFileFast(fd->GetFullName()));
	buffOfst = 0;
	while (buffOfst < ReadLUInt32(&hdr[8]))
	{
		sptr = enc.UTF8FromBytes(name, &recHdrs[buffOfst], 48, 0);
		pf->AddData(fd, ReadLUInt32(&recHdrs[buffOfst + 56]), ReadLUInt32(&recHdrs[buffOfst + 60]), IO::PackFileItem::HeaderType::No, CSTRZP(name, sptr), nullptr, nullptr, nullptr, 0);
		buffOfst += 64;
	}
	return pf;
}
