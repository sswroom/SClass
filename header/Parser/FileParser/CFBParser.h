#ifndef _SM_PARSER_FILEPARSER_CFBPARSER
#define _SM_PARSER_FILEPARSER_CFBPARSER
#include "IO/FileParser.h"

namespace Parser
{
	namespace FileParser
	{
		class CFBParser : public IO::FileParser
		{
		public:
			CFBParser();
			virtual ~CFBParser();

			virtual Int32 GetName();
			virtual void PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t);
			virtual IO::ParserType GetParserType();
			virtual Optional<IO::ParsedObject> ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr);
		};
	}
}
#endif
