#ifndef _SM_MAP_CSVMAPPARSER
#define _SM_MAP_CSVMAPPARSER
#include "IO/Stream.h"
#include "Map/MapDrawLayer.h"
#include "Text/CString.h"

namespace Map
{
	class CSVMapParser
	{
	public:
		static Optional<Map::MapDrawLayer> ParseAsPoint(NN<IO::Stream> stm, UInt32 codePage, Text::CStringZ layerName, Text::CStringNZ nameCol, Text::CStringNZ latCol, Text::CStringNZ lonCol, NN<Math::CSys::CoordinateSystem> csys);
	};
}
#endif
