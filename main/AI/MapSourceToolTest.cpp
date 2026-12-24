#include "Stdafx.h"
#include "AI/AIMapSourceTool.h"
#include "AI/AISession.h"
#include "Core/Core.h"
#include "Data/UUID.h"
#include "IO/FileStream.h"
#include "IO/Path.h"
#include "Text/JSON.h"

#define CHECK(expr) if (!(expr)) { printf("AIMapSourceToolTest: failed at line %d\n", __LINE__); return false; }

static Bool WriteFile(Text::CStringNN path, Text::CStringNN text)
{
	IO::FileStream file(path, IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
	return !file.IsError() && file.Write(text.ToByteArray()) == text.leng && !file.IsError();
}

static Optional<Text::JSONBase> SessionLayers(NN<AI::AISession> session)
{
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	session->AppendMapLayers(json);
	return Text::JSONBase::ParseJSONStr(json.Build());
}

static Bool TestTool(Text::CStringNN path)
{
	AI::AIMapSourceTool tool(path);
	CHECK(tool.IsValid());
	AI::AISession session(CSTR("test"), CSTR(""));
	AI::AISession other(CSTR("test"), CSTR(""));
	Data::VariObject input(Data::VariObject::NameType::Field);
	input.SetItemStr(U8STR("action"), U8STR("list"));
	tool.SetMaxToolSize(180);
	NN<Text::String> text;
	NN<Text::JSONBase> json;
	NN<Text::JSONArray> array;
	NN<Text::JSONObject> obj;
	CHECK(tool.Invoke(input, session) && session.GetDataText().SetTo(text) && Text::JSONBase::ParseJSONStr(text->ToCString()).SetTo(json));
	CHECK(json->GetValueArray(CSTR("sources")).SetTo(array) && array->GetArrayLength() == 1 && json->GetValueAsInt64(CSTR("nextOffset")) == 1);
	json->EndUse();
	input.SetItemU32(U8STR("offset"), 1);
	CHECK(tool.Invoke(input, session) && session.GetDataText().SetTo(text) && Text::JSONBase::ParseJSONStr(text->ToCString()).SetTo(json));
	CHECK(json->GetValueArray(CSTR("sources")).SetTo(array) && array->GetArrayLength() == 1 && json->GetValueType(CSTR("nextOffset")) == Text::JSONType::Null);
	json->EndUse();
	input.SetItemStr(U8STR("action"), U8STR("show"));
	input.SetItemStr(U8STR("name"), U8STR("roads"));
	CHECK(tool.Invoke(input, session) && SessionLayers(session).SetTo(json));
	CHECK(json->GetValueArray(CSTR("layers")).SetTo(array) && array->GetArrayLength() == 1 && array->GetArrayObject(0).SetTo(obj));
	CHECK(obj->GetObjectString(CSTR("name")).SetTo(text) && text->Equals(UTF8STRC("roads")));
	CHECK(obj->GetObjectString(CSTR("type")).SetTo(text) && text->Equals(UTF8STRC("WMS")));
	CHECK(obj->GetObjectString(CSTR("url")).SetTo(text) && text->Equals(UTF8STRC("https://example.com/wms?layers=roads")));
	CHECK(obj->GetObjectString(CSTR("cql")).SetTo(text) && text->Equals(UTF8STRC("active=1")));
	CHECK(obj->GetObjectValue(CSTR("description")).IsNull());
	json->EndUse();
	input.SetItemStr(U8STR("cql"), U8STR("kind='A'"));
	CHECK(tool.Invoke(input, session) && SessionLayers(session).SetTo(json));
	CHECK(json->GetValueArray(CSTR("layers")).SetTo(array) && array->GetArrayLength() == 1 && array->GetArrayObject(0).SetTo(obj));
	CHECK(obj->GetObjectString(CSTR("cql")).SetTo(text) && text->Equals(UTF8STRC("kind='A'")));
	json->EndUse();
	CHECK(SessionLayers(other).SetTo(json) && json->GetValueArray(CSTR("layers")).IsNull());
	json->EndUse();
	input.SetItemStr(U8STR("name"), U8STR("base"));
	CHECK(tool.Invoke(input, session) && session.GetDataText().SetTo(text) && text->Equals(UTF8STRC("CQL filters are supported only for WFS and WMS.")));
	Data::VariObject second(Data::VariObject::NameType::Field);
	second.SetItemStr(U8STR("action"), U8STR("show"));
	second.SetItemStr(U8STR("name"), U8STR("base"));
	CHECK(tool.Invoke(second, session) && SessionLayers(session).SetTo(json));
	CHECK(json->GetValueArray(CSTR("layers")).SetTo(array) && array->GetArrayLength() == 2 && array->GetArrayObject(1).SetTo(obj));
	CHECK(obj->GetObjectValue(CSTR("cql")).IsNull());
	json->EndUse();
	second.SetItemStr(U8STR("action"), U8STR("remove"));
	CHECK(tool.Invoke(second, session) && SessionLayers(session).SetTo(json));
	CHECK(json->GetValueArray(CSTR("layers")).SetTo(array) && array->GetArrayLength() == 1);
	json->EndUse();
	second.SetItemStr(U8STR("action"), U8STR("clear"));
	CHECK(tool.Invoke(second, session) && SessionLayers(session).SetTo(json));
	CHECK(json->GetValueArray(CSTR("layers")).IsNull());
	json->EndUse();
	second.SetItemStr(U8STR("action"), U8STR("show"));
	second.SetItemStr(U8STR("name"), U8STR("unknown"));
	CHECK(tool.Invoke(second, session) && session.GetDataText().SetTo(text) && text->Equals(UTF8STRC("Unknown map source; list sources first.")));
	tool.SetMaxToolSize(20);
	second.SetItemStr(U8STR("action"), U8STR("list"));
	CHECK(tool.Invoke(second, session) && session.GetDataText().SetTo(text) && text->Equals(UTF8STRC("Map source is too large for the tool result limit.")));
	return true;
}

static Bool TestConfiguredFile(Text::CStringNN path)
{
	AI::AIMapSourceTool tool(path);
	CHECK(tool.IsValid());
	AI::AISession session(CSTR("test"), CSTR(""));
	Data::VariObject input(Data::VariObject::NameType::Field);
	input.SetItemStr(U8STR("action"), U8STR("list"));
	NN<Text::String> text;
	NN<Text::JSONBase> json;
	NN<Text::JSONArray> sources;
	NN<Text::JSONObject> first;
	NN<Text::String> name;
	CHECK(tool.Invoke(input, session) && session.GetDataText().SetTo(text) &&
		Text::JSONBase::ParseJSONStr(text->ToCString()).SetTo(json));
	CHECK(json->GetValueArray(CSTR("sources")).SetTo(sources) && sources->GetArrayLength() > 0 &&
		sources->GetArrayObject(0).SetTo(first) && first->GetObjectString(CSTR("name")).SetTo(name));
	input.SetItemStr(U8STR("name"), name);
	json->EndUse();
	input.SetItemStr(U8STR("action"), U8STR("show"));
	CHECK(tool.Invoke(input, session) && SessionLayers(session).SetTo(json));
	CHECK(json->GetValueArray(CSTR("layers")).SetTo(sources) && sources->GetArrayLength() == 1 &&
		sources->GetArrayObject(0).SetTo(first) && first->GetObjectString(CSTR("name")).SetTo(text) &&
		first->GetObjectString(CSTR("type")).SetTo(text) && first->GetObjectString(CSTR("url")).SetTo(text));
	json->EndUse();
	return true;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Data::UUID uuid;
	uuid.GenerateV4();
	UTF8Char id[37];
	uuid.ToString(id);
	UTF8Char path[512];
	UnsafeArray<UTF8Char> end = IO::Path::GetTempFile(path, id, 36);
	Text::CStringNN fileName = CSTRZP(path, end);
	Bool ok = WriteFile(fileName, CSTR("[{\"name\":\"roads\",\"description\":\"Roads\",\"type\":\"WMS\",\"url\":\"https://example.com/wms?layers=roads\",\"cql\":\"active=1\"},{\"name\":\"base\",\"type\":\"ESRIMapServer\",\"url\":\"https://example.com/MapServer\"}]"));
	if (ok)
		ok = TestTool(fileName);
	if (ok)
	{
		ok = WriteFile(fileName, CSTR("[{\"name\":\"bad\",\"type\":\"XYZ\",\"url\":\"url\",\"cql\":\"x=1\"}]"));
		AI::AIMapSourceTool invalid(fileName);
		ok = ok && !invalid.IsValid();
	}
	if (ok)
	{
		ok = WriteFile(fileName, CSTR("[{\"name\":\"x\",\"type\":\"XYZ\",\"url\":\"a\"},{\"name\":\"x\",\"type\":\"WFS\",\"url\":\"b\"}]"));
		AI::AIMapSourceTool duplicate(fileName);
		ok = ok && !duplicate.IsValid();
	}
	if (ok)
	{
		ok = WriteFile(fileName, CSTR("[] trailing"));
		AI::AIMapSourceTool malformed(fileName);
		ok = ok && !malformed.IsValid();
	}
	Bool removed = IO::Path::DeleteFile(fileName.v);
	AI::AIMapSourceTool missing(fileName);
	UIntOS argc;
	UnsafeArray<UnsafeArray<UTF8Char>> argv = progCtrl->GetCommandLines(progCtrl, argc);
	if (ok && removed && argc > 1)
		ok = TestConfiguredFile(Text::CStringNN::FromPtr(argv[1]));
	return ok && removed && !missing.IsValid() ? 0 : 1;
}
