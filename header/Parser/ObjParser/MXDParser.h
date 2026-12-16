#ifndef _SM_PARSER_OBJPARSER_MXDPARSER
#define _SM_PARSER_OBJPARSER_MXDPARSER
#include "IO/ObjectParser.h"

namespace Parser
{
	class ParserList;

	namespace ObjParser
	{
		class MXDParser : public IO::ObjectParser
		{
		private:
			Optional<Parser::ParserList> parsers;
		public:
			MXDParser();
			virtual ~MXDParser();

			virtual Int32 GetName();
			virtual void SetParserList(Optional<Parser::ParserList> parsers);
			virtual void PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t);
			virtual IO::ParserType GetParserType();
			virtual Optional<IO::ParsedObject> ParseObject(NN<IO::ParsedObject> pobj, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType);
		};
	}
}
#endif
