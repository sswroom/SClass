#ifndef _SM_PARSER_FILEPARSER_GLTFPARSER
#define _SM_PARSER_FILEPARSER_GLTFPARSER
#include "IO/FileParser.h"

namespace Parser
{
	namespace FileParser
	{
		class GLTFParser : public IO::FileParser
		{
		private:
			Optional<Parser::ParserList> parsers;
		public:
			GLTFParser();
			virtual ~GLTFParser();

			virtual Int32 GetName();
			virtual void SetParserList(Optional<Parser::ParserList> parsers);
			virtual void PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t);
			virtual IO::ParserType GetParserType();
			virtual Optional<IO::ParsedObject> ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr);
		};
	}
}
#endif
