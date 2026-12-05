#ifndef _SM_PARSER_FILEPARSER_CJDPARSER
#define _SM_PARSER_FILEPARSER_CJDPARSER
#include "IO/FileParser.h"

namespace Parser
{
	namespace FileParser
	{
		class CJDParser : public IO::FileParser
		{
		public:
			CJDParser();
			virtual ~CJDParser();

			virtual Int32 GetName();
			virtual void PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t);
			virtual IO::ParserType GetParserType();
			virtual Optional<IO::ParsedObject> ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr);
		};
	}
}
#endif
