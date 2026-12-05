#include "Stdafx.h"
#include "MyMemory.h"
#include "Parser/FileParser/CJDParser.h"
#include "Text/CangjieData.h"

Parser::FileParser::CJDParser::CJDParser()
{
}

Parser::FileParser::CJDParser::~CJDParser()
{
}

Int32 Parser::FileParser::CJDParser::GetName()
{
	return *(Int32*)"CJDP";
}

void Parser::FileParser::CJDParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::CangjieData)
	{
		selector->AddFilter(CSTR("*.cjd"), CSTR("Cangjie Data File"));
	}
}

IO::ParserType Parser::FileParser::CJDParser::GetParserType()
{
	return IO::ParserType::CangjieData;
}

Optional<IO::ParsedObject> Parser::FileParser::CJDParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	if (hdr[0] != 'S' || hdr[1] != 'm' || hdr[2] != 'C' || hdr[3] != 'j')
		return nullptr;
	UIntOS usedCharCount = hdr.ReadU32(4);
	if (usedCharCount == 0 || usedCharCount > 0x110000 || usedCharCount * 5 + 8 != fd->GetDataSize())
		return nullptr;
	NN<Text::CangjieData> cjd;
	NEW_CLASSNN(cjd, Text::CangjieData(fd->GetFullFileName()));
	if (!cjd->ImportStreamData(fd, 8, usedCharCount))
	{
		cjd.Delete();
		return nullptr;
	}
	if (!cjd->Validate())
	{
		cjd.Delete();
		return nullptr;
	}
	return cjd;
}
