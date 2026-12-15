#ifndef _SM_PARSER_FILEPARSER_OBJPARSER
#define _SM_PARSER_FILEPARSER_OBJPARSER
#include "IO/FileParser.h"

namespace Parser
{
	namespace FileParser
	{
		// Static OBJ faces and simple polygons (up to 1024 corners), with MTL map_Kd textures.
		// Coordinates and bottom-left UVs are preserved. Normals, smoothing and shading
		// properties are not represented by Model3D; lines and free-form geometry are rejected.
		class OBJParser : public IO::FileParser
		{
		private:
			Optional<Parser::ParserList> parsers;
		public:
			OBJParser();
			virtual ~OBJParser();

			virtual Int32 GetName();
			virtual void SetParserList(Optional<Parser::ParserList> parsers);
			virtual void PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t);
			virtual IO::ParserType GetParserType();
			virtual Optional<IO::ParsedObject> ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr);
		};
	}
}
#endif
