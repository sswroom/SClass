#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "IO/VirtualPackageFileFast.h"
#include "Parser/FileParser/B3DMParser.h"
#include "Parser/FileParser/GLTFParser.h"

Parser::FileParser::B3DMParser::B3DMParser()
{
	this->parsers = nullptr;
}

Parser::FileParser::B3DMParser::~B3DMParser()
{
}

Int32 Parser::FileParser::B3DMParser::GetName()
{
	return *(Int32*)"B3DM";
}

void Parser::FileParser::B3DMParser::SetParserList(Optional<Parser::ParserList> parsers)
{
	this->parsers = parsers;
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
	if (hdr.GetSize() < 28 || fd->GetDataSize() < 28 ||
		ReadNInt32(&hdr[0]) != *(Int32*)"b3dm" || ReadLUInt32(&hdr[8]) != fd->GetDataSize())
		return nullptr;

	UInt32 version = ReadLUInt32(&hdr[4]);

	if (version != 1)
	{
		return nullptr;
	}
	UInt64 ofst = 28;
	for (UIntOS i = 12; i < 28; i += 4)
	{
		UInt32 length = ReadLUInt32(&hdr[i]);
		if (length > fd->GetDataSize() - ofst) return nullptr;
		ofst += length;
	}
	if (ofst == fd->GetDataSize()) return nullptr;

	if (targetType == IO::ParserType::PackageFile)
	{
		NN<IO::VirtualPackageFile> pf;
		NEW_CLASSNN(pf, IO::VirtualPackageFileFast(fd->GetFullName()));
		sptr = fd->GetShortName().OrEmpty().ConcatTo(sbuff);
		sptr = Text::StrConcatC(sptr, UTF8STRC(".glb"));
		pf->AddData(fd, ofst, fd->GetDataSize() - ofst, IO::PackFileItem::HeaderType::No, CSTRZP(sbuff, sptr), nullptr, nullptr, nullptr, 0);

		return pf;
	}
	if (targetType == IO::ParserType::Unknown || targetType == IO::ParserType::Model3D)
	{
		NN<IO::StreamData> glb = fd->GetPartialData(ofst, fd->GetDataSize() - ofst);
		UInt8 glbHdr[12];
		Optional<IO::ParsedObject> model = nullptr;
		if (glb->GetRealData(0, sizeof(glbHdr), BYTEARR(glbHdr)) == sizeof(glbHdr) &&
			ReadLUInt32(glbHdr) == 0x46546c67)
		{
			Parser::FileParser::GLTFParser parser;
			parser.SetParserList(this->parsers);
			model = parser.ParseFileHdr(glb, pkgFile, IO::ParserType::Model3D, BYTEARR(glbHdr));
		}
		glb.Delete();
		return model;
	}
	return nullptr;
}
