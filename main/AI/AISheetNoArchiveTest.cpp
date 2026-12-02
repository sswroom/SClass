#include "Stdafx.h"
#include "AI/AISession.h"
#include "AI/AISheetNoTool.h"
#include "Core/Core.h"
#include "IO/StmData/FileData.h"
#include "Parser/FullParserList.h"
#include "Text/JSON.h"

#define CHECK(expr) if (!(expr)) { printf("AISheetNoArchiveTest: failed at line %d\n", __LINE__); return false; }

static Bool TestArchive(Text::CStringNN path)
{
	Parser::FullParserList parsers;
	IO::StmData::FileData data(path, false);
	NN<Map::MapDrawLayer> layer;
	CHECK(Optional<Map::MapDrawLayer>::ConvertFrom(parsers.ParseFileType(data, IO::ParserType::MapLayer)).SetTo(layer));
	AI::AISheetNoTool tool(layer);
	layer.Delete();
	AI::AISession session(CSTR("test"), CSTR(""));
	Data::VariObject input(Data::VariObject::NameType::Field);
	input.SetItemStr(U8STR("action"), U8STR("find_point"));
	input.SetItemF64(U8STR("x"), 835500);
	input.SetItemF64(U8STR("y"), 819000);
	NN<Text::String> text;
	NN<Text::JSONBase> json;
	NN<Text::JSONArray> matches;
	NN<Text::JSONObject> match;
	CHECK(tool.Invoke(input, session) && session.GetDataText().SetTo(text));
	if (text->v[0] != '{')
		printf("AISheetNoArchiveTest: %s\n", text->v.Ptr());
	CHECK(Text::JSONBase::ParseJSONStr(text->ToCString()).SetTo(json));
	CHECK(json->GetValueAsInt64(CSTR("srid")) == 2326);
	CHECK(json->GetValueAsInt64(CSTR("excludedSheets")) == 10);
	CHECK(json->GetValueArray(CSTR("matches")).SetTo(matches) && matches->GetArrayLength() == 1);
	CHECK(matches->GetArrayObject(0).SetTo(match) && match->GetValueString(CSTR("sheetNo")).SetTo(text) && text->Equals(UTF8STRC("11-NW-24B")));
	json->EndUse();
	input.SetItemStr(U8STR("action"), U8STR("get_boundary"));
	input.SetItemStr(U8STR("sheetNo"), U8STR("11-nw-24b"));
	CHECK(tool.Invoke(input, session) && session.GetDataText().SetTo(text));
	CHECK(Text::JSONBase::ParseJSONStr(text->ToCString()).SetTo(json));
	CHECK(json->GetValueArray(CSTR("matches")).SetTo(matches) && matches->GetArrayLength() == 1);
	CHECK(matches->GetArrayObject(0).SetTo(match) && match->GetValueString(CSTR("geometry.type")).SetTo(text));
	Bool multi = text->Equals(UTF8STRC("MultiPolygon"));
	CHECK(multi || text->Equals(UTF8STRC("Polygon")));
	CHECK(match->GetValueArray(CSTR("geometry.coordinates")).SetTo(matches) && matches->GetArrayLength() > 0);
	NN<Text::JSONArray> rings;
	if (multi)
	{
		CHECK(matches->GetArrayArray(0).SetTo(rings));
	}
	else
	{
		rings = matches;
	}
	NN<Text::JSONArray> ring;
	CHECK(rings->GetArrayArray(0).SetTo(ring) && ring->GetArrayLength() == 5);
	Double minX = 1e30;
	Double minY = 1e30;
	Double maxX = -1e30;
	Double maxY = -1e30;
	UIntOS i = 0;
	while (i < ring->GetArrayLength())
	{
		NN<Text::JSONArray> coord;
		CHECK(ring->GetArrayArray(i++).SetTo(coord) && coord->GetArrayLength() >= 2);
		Double x = coord->GetArrayDoubleOrNAN(0);
		Double y = coord->GetArrayDoubleOrNAN(1);
		if (x < minX) minX = x;
		if (x > maxX) maxX = x;
		if (y < minY) minY = y;
		if (y > maxY) maxY = y;
	}
	CHECK(minX == 835250 && maxX == 836000 && minY == 818600 && maxY == 819200);
	json->EndUse();
	return true;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	UIntOS argc;
	UnsafeArray<UnsafeArray<UTF8Char>> argv = progCtrl->GetCommandLines(progCtrl, argc);
	if (argc != 2)
	{
		printf("Usage: AISheetNoArchiveTest <index.zip>\n");
		return 1;
	}
	return TestArchive(Text::CStringNN::FromPtr(argv[1])) ? 0 : 1;
}
