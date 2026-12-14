#ifndef _SM_PARSER_FILEPARSER_DAEPARSER
#define _SM_PARSER_FILEPARSER_DAEPARSER
#include "IO/FileParser.h"

namespace Parser
{
	namespace FileParser
	{
		// Static COLLADA meshes: triangles, polylists and simple polygons (up to 1024 vertices).
		// Controllers, polygon holes and line primitives are rejected; animation is ignored.
		class DAEParser : public IO::FileParser
		{
		private:
			Optional<Parser::ParserList> parsers;
		public:
			DAEParser();
			virtual ~DAEParser();

			virtual Int32 GetName();
			virtual void SetParserList(Optional<Parser::ParserList> parsers);
			virtual void PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t);
			virtual IO::ParserType GetParserType();
			virtual Optional<IO::ParsedObject> ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr);
		};
	}
}
#endif
