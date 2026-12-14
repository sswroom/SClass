#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "IO/VirtualPackageFileFast.h"
#include "Parser/FileParser/B3DMParser.h"

Parser::FileParser::B3DMParser::B3DMParser()
{
}

Parser::FileParser::B3DMParser::~B3DMParser()
{
}

Int32 Parser::FileParser::B3DMParser::GetName()
{
	return *(Int32*)"B3DM";
}

void Parser::FileParser::B3DMParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::PackageFile || t == IO::ParserType::Model3D)
	{
		selector->AddFilter(CSTR("*.b3dm"), CSTR("Batched 3D Model"));
	}
}

IO::ParserType Parser::FileParser::B3DMParser::GetParserType()
{
	return IO::ParserType::PackageFile;
}

Optional<IO::ParsedObject> Parser::FileParser::B3DMParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	if (ReadNInt32(&hdr[0]) != *(Int32*)"b3dm" || ReadLUInt32(&hdr[8]) != fd->GetDataSize())
		return nullptr;

	UInt32 version = ReadLUInt32(&hdr[4]);
	UInt32 featureTableJSONByteLength = ReadLUInt32(&hdr[12]);
	UInt32 featureTableBinaryByteLength = ReadLUInt32(&hdr[16]);
	UInt32 batchTableJSONByteLength = ReadLUInt32(&hdr[20]);
	UInt32 batchTableBinaryByteLength = ReadLUInt32(&hdr[24]);

	if (version != 1)
	{
		return nullptr;
	}
	UIntOS ofst = 28;
	if (featureTableJSONByteLength != 0)
	{
		ofst += featureTableJSONByteLength;
	}
	if (featureTableBinaryByteLength != 0)
	{
		ofst += featureTableBinaryByteLength;
	}
	if (batchTableJSONByteLength != 0)
	{
		ofst += batchTableJSONByteLength;
	}
	if (batchTableBinaryByteLength != 0)
	{
		ofst += batchTableBinaryByteLength;
	}

	if (targetType == IO::ParserType::PackageFile)
	{
		NN<IO::VirtualPackageFile> pf;
		NEW_CLASSNN(pf, IO::VirtualPackageFileFast(fd->GetFullName()));
		sptr = fd->GetShortName().OrEmpty().ConcatTo(sbuff);
		sptr = Text::StrConcatC(sptr, UTF8STRC(".glb"));
		pf->AddData(fd, ofst, fd->GetDataSize() - ofst, IO::PackFileItem::HeaderType::No, CSTRP(sbuff, sptr), nullptr, nullptr, nullptr, 0);

		return pf;
	}
	return nullptr;
}
