#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/MyString.h"
#include "IO/Path.h"
#include "Map/SPDLayer.h"
#include "Parser/FileParser/SPDParser.h"

Parser::FileParser::SPDParser::SPDParser()
{
}

Parser::FileParser::SPDParser::~SPDParser()
{
}

Int32 Parser::FileParser::SPDParser::GetName()
{
	return *(Int32*)"SPDP";
}

void Parser::FileParser::SPDParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::MapLayer)
	{
		selector->AddFilter(CSTR("*.spd"), CSTR("SPD File"));
	}
}

IO::ParserType Parser::FileParser::SPDParser::GetParserType()
{
	return IO::ParserType::MapLayer;
}

Optional<IO::ParsedObject> Parser::FileParser::SPDParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UTF8Char sbuff[1024];
	UnsafeArray<UTF8Char> sptr;
	UIntOS i;
	if (!fd->IsFullFile())
		return nullptr;
	sptr = fd->GetFullFileName()->ConcatTo(sbuff);
	i = Text::StrLastIndexOfCharC(sbuff, (UIntOS)(sptr - sbuff), '.');
	if (i == INVALID_INDEX || !Text::StrEqualsICaseC(&sbuff[i], (UIntOS)(sptr - &sbuff[i]), UTF8STRC(".SPD")))
	{
		return nullptr;
	}
	if (IO::Path::GetPathType(CSTRZP(sbuff, sptr)) != IO::Path::PathType::File)
	{
		return nullptr;
	}
	sptr = Text::StrConcatC(&sbuff[i], UTF8STRC(".sps"));
	if (IO::Path::GetPathType(CSTRZP(sbuff, sptr)) != IO::Path::PathType::File)
	{
		return nullptr;
	}
	sptr = Text::StrConcatC(&sbuff[i], UTF8STRC(".spi"));
	if (IO::Path::GetPathType(CSTRZP(sbuff, sptr)) != IO::Path::PathType::File)
	{
		return nullptr;
	}
	sptr = Text::StrConcatC(&sbuff[i], UTF8STRC(".spb"));
	if (IO::Path::GetPathType(CSTRZP(sbuff, sptr)) != IO::Path::PathType::File)
	{
		return nullptr;
	}

	NN<Map::SPDLayer> layer;
	sbuff[i] = 0;
	NEW_CLASSNN(layer, Map::SPDLayer(Text::CStringNN(sbuff, i)));
	if (layer->IsError())
	{
		layer.Delete();
		return nullptr;
	}
	return layer;
}
