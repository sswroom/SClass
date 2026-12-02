#include "Stdafx.h"
#include "AI/GGUFModel.h"
#include "Parser/FileParser/GGUFParser.h"

Parser::FileParser::GGUFParser::GGUFParser()
{
}

Parser::FileParser::GGUFParser::~GGUFParser()
{
}

Int32 Parser::FileParser::GGUFParser::GetName()
{
	return *(Int32*)"GGUF";
}

void Parser::FileParser::GGUFParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::GGUFModel)
		selector->AddFilter(CSTR("*.gguf"), CSTR("GGUF Model"));
}

IO::ParserType Parser::FileParser::GGUFParser::GetParserType()
{
	return IO::ParserType::GGUFModel;
}

Optional<IO::ParsedObject> Parser::FileParser::GGUFParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	if ((targetType != IO::ParserType::Unknown && targetType != IO::ParserType::GGUFModel) ||
		hdr.GetSize() < 4 || hdr[0] != 'G' || hdr[1] != 'G' || hdr[2] != 'U' || hdr[3] != 'F')
		return nullptr;
	return AI::GGUFModel::Parse(fd);
}
