#ifndef _SM_TEXT_JSONBUILDER
#define _SM_TEXT_JSONBUILDER
#include "Data/ArrayListA.hpp"
#include "Data/ArrayListNative.hpp"
#include "Data/VariItem.h"
#include "Math/Coord2DDbl.h"
#include "Math/Vector3D.h"
#include "Math/Geometry/Polygon.h"
#include "Math/Geometry/Polyline.h"
#include "Math/Geometry/Vector2D.h"
#include "Text/JSON.h"
#include "Text/StringBuilderUTF8.h"

namespace Map
{
	struct GetObjectSess;
	class MapDrawLayer;
	struct NameArray;
}
namespace Text
{
	class JSONBuilder
	{
	public:
		typedef enum
		{
			OT_OBJECT,
			OT_ARRAY,
			OT_END
		} ObjectType;
	private:
		Text::StringBuilderUTF8 sb;
		Data::ArrayListNative<ObjectType> objTypes;
		ObjectType currType;
		Bool isFirst;

		void AppendStr(Text::CStringNZ val);
		void AppendStrW(UnsafeArray<const WChar> val);
		void AppendDouble(Double val);
		void AppendTSStr(Data::Timestamp ts);
		void AppendDateStr(Data::Date dat);
		void AppendCoord2D(Math::Coord2DDbl coord);
		void AppendCoord2DArray(UnsafeArray<const Math::Coord2DDbl> coordList, UIntOS nPoints);
		void AppendCoordPL(NN<Math::Geometry::Polyline> pl);
		void AppendCoordPG(NN<Math::Geometry::Polygon> pg);
		Bool AppendGeometry(NN<Math::Geometry::Vector2D> vec);
	public:
		JSONBuilder(ObjectType rootType);
		~JSONBuilder();

		Bool ArrayAddInt32(Int32 val);
		Bool ArrayAddNInt32(NInt32 val);
		Bool ArrayAddInt64(Int64 val);
		Bool ArrayAddFloat64(Double val);
		Bool ArrayAddBool(Bool val);
		Bool ArrayAddStr(Text::CStringNZ val);
		Bool ArrayAddStr(NN<Text::String> val);
		Bool ArrayAddStrOptC(Text::CString val);
		Bool ArrayAddStrOpt(Optional<Text::PString> val);
		Bool ArrayAddStrOpt(Optional<Text::String> val);
		Bool ArrayAddTSStr(Data::Timestamp ts);
		Bool ArrayAddDateStr(Data::Date dat);
		Bool ArrayAddNull();
		Bool ArrayAddCoord2D(Math::Coord2DDbl coord);
		Bool ArrayAddVector3D(Math::Vector3D vec3);
		Bool ArrayAddFeature(NN<Map::MapDrawLayer> layer, Int64 id, Optional<Map::NameArray> nameArr, NN<Math::Geometry::Vector2D> vec);
		Bool ArrayAddGeometry(NN<Math::Geometry::Vector2D> vec);
		Bool ArrayAdd(NN<Text::JSONArray> arr);
		Bool ArrayBeginObject();
		Bool ArrayBeginArray();
		Bool ArrayEnd();

		Bool ObjectAddFloat64(Text::CStringNZ name, Double val);
		Bool ObjectAddInt32(Text::CStringNZ name, Int32 val);
		Bool ObjectAddNInt32(Text::CStringNZ name, NInt32 val);
		Bool ObjectAddInt64(Text::CStringNZ name, Int64 val);
		Bool ObjectAddUInt64(Text::CStringNZ name, UInt64 val);
		Bool ObjectAddUInt64Str(Text::CStringNZ name, UInt64 val);
		Bool ObjectAddBool(Text::CStringNZ name, Bool val);
		Bool ObjectAddStr(Text::CStringNZ name, NN<const Text::String> val);
		Bool ObjectAddStr(Text::CStringNZ name, Text::CStringNZ val);
		Bool ObjectAddStrOpt(Text::CStringNZ name, Optional<Text::PString> val);
		Bool ObjectAddStrOptC(Text::CStringNZ name, Text::CString val);
		Bool ObjectAddStrW(Text::CStringNZ name, UnsafeArrayOpt<const WChar> val);
		Bool ObjectAddArrayStr(Text::CStringNZ name, Text::CStringNZ value, UTF8Char splitChar);
		Bool ObjectAddChar(Text::CStringNZ name, UTF8Char val);
		Bool ObjectAddTSStr(Text::CStringNZ name, Data::Timestamp ts);
		Bool ObjectAddDateStr(Text::CStringNZ name, Data::Date dat);
		Bool ObjectAddNull(Text::CStringNZ name);
		Bool ObjectAddArrayInt32(Text::CStringNZ name, Optional<Data::ArrayListNative<Int32>> i32Arr);
		Bool ObjectAddCoord2D(Text::CStringNZ name, Math::Coord2DDbl coord);
		Bool ObjectAddArrayCoord2D(Text::CStringNZ name, Optional<Data::ArrayListA<Math::Coord2DDbl>> coordArr);
		Bool ObjectAddVector3D(Text::CStringNZ name, Math::Vector3D vec3);
		Bool ObjectAddGeometry(Text::CStringNZ name, NN<Math::Geometry::Vector2D> vec);
		Bool ObjectAddGeometryOpt(Text::CStringNZ name, Optional<Math::Geometry::Vector2D> vec);
		Bool ObjectAddVarItem(Text::CStringNZ name, NN<Data::VariItem> item);
		Bool ObjectAdd(NN<Text::JSONObject> obj);
		Bool ObjectBeginArray(Text::CStringNZ name);
		Bool ObjectBeginObject(Text::CStringNZ name);
		Bool ObjectBeginFeatureCollection();
		Bool ObjectEnd();

		UIntOS GetLength() const;
		Text::CStringZ Build();
	};
}
#endif
