#include "Stdafx.h"
#include "AI/AISession.h"
#include "AI/AISheetNoTool.h"
#include "Core/Core.h"
#include "Map/MapLayerCollection.h"
#include "Map/VectorLayer.h"
#include "Math/CSys/CoordinateSystemManager.h"
#include "Math/Geometry/Polygon.h"
#include "Math/Math_C.h"
#include "Text/JSON.h"

#define CHECK(expr) if (!(expr)) { printf("AISheetNoToolTest: failed at line %d\n", __LINE__); return false; }

static Bool AddSheet(NN<Map::VectorLayer> layer, Text::CStringNN name, Double x)
{
	Math::Coord2DDbl points[] = {{x, 0}, {x + 1, 0}, {x + 1, 1}, {x, 1}, {x, 0}};
	NN<Math::Geometry::Polygon> polygon;
	NN<Math::Geometry::LinearRing> ring;
	NEW_CLASSNN(polygon, Math::Geometry::Polygon(4326));
	NEW_CLASSNN(ring, Math::Geometry::LinearRing(4326, points, 5, nullptr, nullptr));
	polygon->AddGeometry(ring);
	NN<Text::String> str = Text::String::New(name);
	Optional<Text::String> strings[] = {str};
	Int64 id = layer->AddVector2(polygon, strings);
	str->Release();
	if (id < 0)
		polygon.Delete();
	return id >= 0;
}

static Bool AddTriangle(NN<Map::VectorLayer> layer)
{
	Math::Coord2DDbl points[] = {{3, 0}, {4, 0}, {3, 1}, {3, 0}};
	NN<Math::Geometry::Polygon> polygon;
	NN<Math::Geometry::LinearRing> ring;
	NEW_CLASSNN(polygon, Math::Geometry::Polygon(4326));
	NEW_CLASSNN(ring, Math::Geometry::LinearRing(4326, points, 4, nullptr, nullptr));
	polygon->AddGeometry(ring);
	NN<Text::String> str = Text::String::New(CSTR("16-SE-25D"));
	Optional<Text::String> strings[] = {str};
	Int64 id = layer->AddVector2(polygon, strings);
	str->Release();
	if (id < 0)
		polygon.Delete();
	return id >= 0;
}

static Bool ParseResult(NN<AI::AISession> session, OutParam<NN<Text::JSONBase>> result)
{
	NN<Text::String> text;
	NN<Text::JSONBase> json;
	if (!session->GetDataText().SetTo(text) || !Text::JSONBase::ParseJSONStr(text->ToCString()).SetTo(json))
		return false;
	result.Set(json);
	return true;
}

static Bool TestTool()
{
	UnsafeArrayOpt<const UTF8Char> columns[] = {U8STR("sheetno")};
	NN<Map::VectorLayer> layer;
	NEW_CLASSNN(layer, Map::VectorLayer(Map::DRAW_LAYER_POLYGON, CSTR("sheets"), 1, columns, Math::CSys::CoordinateSystemManager::CreateWGS84Csys(), 0, nullptr));
	CHECK(AddSheet(layer, CSTR("9-NW-01A"), 0));
	CHECK(AddSheet(layer, CSTR("9-NW-1B"), 1));
	CHECK(AddSheet(layer, CSTR("17-NW-1B"), 0));
	CHECK(AddTriangle(layer));
	Map::MapLayerCollection collection(CSTR("collection"), nullptr);
	NN<Map::VectorLayer> other;
	NEW_CLASSNN(other, Map::VectorLayer(Map::DRAW_LAYER_POLYGON, CSTR("other"), Math::CSys::CoordinateSystemManager::CreateWGS84Csys(), nullptr));
	collection.Add(other);
	collection.Add(layer);
	AI::AISheetNoTool tool(collection);
	collection.ReleaseAll();
	AI::AISession session(CSTR("test"), CSTR(""));
	Data::VariObject input(Data::VariObject::NameType::Field);
	input.SetItemStr(U8STR("action"), U8STR("find_point"));
	input.SetItemF64(U8STR("x"), 0.5);
	input.SetItemF64(U8STR("y"), 0.5);
	NN<Text::JSONBase> json;
	NN<Text::JSONArray> matches;
	NN<Text::JSONObject> match;
	NN<Text::String> value;
	CHECK(tool.Invoke(input, session) && ParseResult(session, json));
	CHECK(json->GetValueAsInt64(CSTR("srid")) == 4326);
	CHECK(json->GetValueAsInt64(CSTR("excludedSheets")) == 1);
	CHECK(json->GetValueArray(CSTR("matches")).SetTo(matches) && matches->GetArrayLength() == 1);
	CHECK(matches->GetArrayObject(0).SetTo(match) && match->GetValueString(CSTR("sheetNo")).SetTo(value) && value->Equals(UTF8STRC("9-NW-01A")));
	CHECK(json->GetValueType(CSTR("nextOffset")) == Text::JSONType::Null);
	json->EndUse();

	tool.SetMaxToolSize(1);
	input.SetItemF64(U8STR("x"), 1);
	CHECK(tool.Invoke(input, session) && ParseResult(session, json));
	CHECK(json->GetValueArray(CSTR("matches")).SetTo(matches) && matches->GetArrayLength() == 1 && json->GetValueAsInt64(CSTR("nextOffset")) == 1);
	json->EndUse();
	input.SetItemU32(U8STR("offset"), 1);
	CHECK(tool.Invoke(input, session) && ParseResult(session, json));
	CHECK(json->GetValueArray(CSTR("matches")).SetTo(matches) && matches->GetArrayLength() == 1);
	CHECK(matches->GetArrayObject(0).SetTo(match) && match->GetValueString(CSTR("sheetNo")).SetTo(value) && value->Equals(UTF8STRC("9-NW-1B")));
	CHECK(json->GetValueType(CSTR("nextOffset")) == Text::JSONType::Null);
	json->EndUse();
	input.SetItemU32(U8STR("offset"), 0);
	input.SetItemF64(U8STR("x"), 5);
	CHECK(tool.Invoke(input, session) && ParseResult(session, json));
	CHECK(json->GetValueArray(CSTR("matches")).SetTo(matches) && matches->GetArrayLength() == 0);
	json->EndUse();
	input.SetItemF64(U8STR("x"), 3.9);
	input.SetItemF64(U8STR("y"), 0.9);
	CHECK(tool.Invoke(input, session) && ParseResult(session, json));
	CHECK(json->GetValueArray(CSTR("matches")).SetTo(matches) && matches->GetArrayLength() == 0);
	json->EndUse();

	input.SetItemStr(U8STR("action"), U8STR("get_boundary"));
	input.SetItemStr(U8STR("sheetNo"), U8STR("09-nw-1a"));
	CHECK(tool.Invoke(input, session) && ParseResult(session, json));
	CHECK(json->GetValueArray(CSTR("matches")).SetTo(matches) && matches->GetArrayLength() == 1);
	CHECK(matches->GetArrayObject(0).SetTo(match) && match->GetValueString(CSTR("geometry.type")).SetTo(value) && value->Equals(UTF8STRC("Polygon")));
	CHECK(match->GetValueArray(CSTR("geometry.coordinates")).SetTo(matches) && matches->GetArrayLength() == 1);
	json->EndUse();
	input.SetItemStr(U8STR("sheetNo"), U8STR("17-NW-01A"));
	CHECK(tool.Invoke(input, session) && session.GetDataText().SetTo(value) && value->Equals(UTF8STRC("Invalid sheet number.")));
	input.SetItemStr(U8STR("sheetNo"), U8STR("9-NW-26A"));
	CHECK(tool.Invoke(input, session) && session.GetDataText().SetTo(value) && value->Equals(UTF8STRC("Invalid sheet number.")));
	input.SetItemStr(U8STR("sheetNo"), U8STR("9-NW-1E"));
	CHECK(tool.Invoke(input, session) && session.GetDataText().SetTo(value) && value->Equals(UTF8STRC("Invalid sheet number.")));
	input.SetItemStr(U8STR("sheetNo"), U8STR("1-SE-25D"));
	CHECK(tool.Invoke(input, session) && ParseResult(session, json));
	CHECK(json->GetValueArray(CSTR("matches")).SetTo(matches) && matches->GetArrayLength() == 0);
	json->EndUse();
	input.SetItemStr(U8STR("action"), U8STR("find_point"));
	input.SetItemF64(U8STR("x"), Math::GetInfinity());
	CHECK(tool.Invoke(input, session) && session.GetDataText().SetTo(value) && value->Equals(UTF8STRC("Invalid point coordinates.")));
	input.SetItemF64(U8STR("x"), 0.5);
	input.SetItemI32(U8STR("offset"), -1);
	CHECK(tool.Invoke(input, session) && session.GetDataText().SetTo(value) && value->Equals(UTF8STRC("Invalid match offset.")));

	Map::VectorLayer empty(Map::DRAW_LAYER_POLYGON, CSTR("missing"), Math::CSys::CoordinateSystemManager::CreateWGS84Csys(), nullptr);
	AI::AISheetNoTool invalid(empty);
	CHECK(invalid.Invoke(input, session) && session.GetDataText().SetTo(value) && value->Equals(UTF8STRC("Sheet index is unavailable or contains invalid sheet numbers or geometries.")));
	Map::VectorLayer bad(Map::DRAW_LAYER_POLYGON, CSTR("bad"), 1, columns, Math::CSys::CoordinateSystemManager::CreateWGS84Csys(), 0, nullptr);
	CHECK(AddSheet(bad, CSTR("9-NW-26A"), 0));
	AI::AISheetNoTool badTool(bad);
	CHECK(badTool.Invoke(input, session) && session.GetDataText().SetTo(value) && value->Equals(UTF8STRC("Sheet index is unavailable or contains invalid sheet numbers or geometries.")));
	return true;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	return TestTool() ? 0 : 1;
}
