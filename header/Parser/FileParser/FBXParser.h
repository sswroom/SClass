#ifndef _SM_PARSER_FILEPARSER_FBXPARSER
#define _SM_PARSER_FILEPARSER_FBXPARSER
#include "IO/FileParser.h"

namespace Parser
{
	namespace FileParser
	{
		class FBXParser : public IO::FileParser
		{
		private:
			Optional<Parser::ParserList> parsers;
		public:
			FBXParser();
			virtual ~FBXParser();

			virtual Int32 GetName();
			virtual void SetParserList(Optional<Parser::ParserList> parsers);
			virtual void PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t);
			virtual IO::ParserType GetParserType();
			virtual Optional<IO::ParsedObject> ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr);
		};
	}
}
#endif
