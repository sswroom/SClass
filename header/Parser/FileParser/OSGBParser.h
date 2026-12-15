#ifndef _SM_PARSER_FILEPARSER_OSGBPARSER
#define _SM_PARSER_FILEPARSER_OSGBPARSER
#include "IO/FileParser.h"

namespace Parser
{
	namespace FileParser
	{
		// Supports uncompressed, little-endian version 80 Group, PagedLOD and
		// Geode/Geometry scenes with triangles, strips or fans and inline textures.
		// A PagedLOD must contain one resident child; external levels are not loaded.
		// Transforms, external textures and other unsupported features are rejected.
		// Model3D does not retain normals, vertex colors or material shading.
		class OSGBParser : public IO::FileParser
		{
		private:
			Optional<Parser::ParserList> parsers;
		public:
			OSGBParser();
			virtual ~OSGBParser();

			virtual Int32 GetName();
			virtual void SetParserList(Optional<Parser::ParserList> parsers);
			virtual void PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t);
			virtual IO::ParserType GetParserType();
			virtual Optional<IO::ParsedObject> ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr);
		};
	}
}
#endif
