#include "Stdafx.h"
#include "Parser/FileParser/FBXParser.h"

Parser::FileParser::FBXParser::FBXParser()
{
	this->parsers = nullptr;
}

Parser::FileParser::FBXParser::~FBXParser()
{
}

Int32 Parser::FileParser::FBXParser::GetName()
{
	return *(Int32*)"FBXP";
}

void Parser::FileParser::FBXParser::SetParserList(Optional<Parser::ParserList> parsers)
{
	this->parsers = parsers;
}

void Parser::FileParser::FBXParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
}

IO::ParserType Parser::FileParser::FBXParser::GetParserType()
{
	return IO::ParserType::Model3D;
}

Optional<IO::ParsedObject> Parser::FileParser::FBXParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	return nullptr;
}
