#include "Stdafx.h"
#include "AI/AIAttachmentTool.h"
#include "AI/AIMapLayerTool.h"
#include "AI/AISession.h"
#include "Core/Core.h"
#include "IO/Path.h"
#include "Map/VectorLayer.h"
#include "Math/CSys/CoordinateSystemManager.h"
#include "Math/Math_C.h"
#include "Math/Geometry/Point.h"
#include "Media/DrawEngineFactory.h"
#include "Text/JSON.h"

#define CHECK(expr) if (!(expr)) { printf("AIMapLayerToolTest: failed at line %d\n", __LINE__); return false; }

static Bool TestTool(NN<Media::DrawEngine> engine, Text::CStringNN dir)
{
	Map::VectorLayer layer(Map::DRAW_LAYER_POINT, CSTR("test-layer"), Math::CSys::CoordinateSystemManager::CreateWGS84Csys(), nullptr);
	NN<Math::Geometry::Point> point;
	NEW_CLASSNN(point, Math::Geometry::Point(4326, 0, 0));
	Optional<Text::String> strings[1];
	CHECK(layer.AddVector2(point, strings) >= 0);
	Map::VectorLayer other(Map::DRAW_LAYER_POINT, CSTR("other-layer"), Math::CSys::CoordinateSystemManager::CreateWGS84Csys(), nullptr);
	NEW_CLASSNN(point, Math::Geometry::Point(4326, 0.9, 0));
	CHECK(other.AddVector2(point, strings) >= 0);
	NN<Math::CSys::CoordinateSystem> datum;
	CHECK(Math::CSys::CoordinateSystemManager::SRCreateCSys(4611).SetTo(datum));
	Map::VectorLayer datumLayer(Map::DRAW_LAYER_POINT, CSTR("datum-layer"), datum, nullptr);
	AI::AIMapLayerTool tool(engine);
	tool.AddLayer(layer);
	tool.AddLayer(other);
	tool.SetMaxToolSize(1);
	AI::AISession session(CSTR("test"), CSTR(""));
	Data::VariObject input(Data::VariObject::NameType::Field);
	input.SetItemStr(U8STR("action"), U8STR("list_layers"));
	CHECK(tool.Invoke(session.GetSessionId(), input, session));
	NN<Text::String> text;
	NN<Text::JSONBase> json;
	NN<Text::JSONArray> layers;
	CHECK(session.GetDataText().SetTo(text) && Text::JSONBase::ParseJSONStr(text->ToCString()).SetTo(json));
	CHECK(json->GetValueArray(CSTR("layers")).SetTo(layers) && layers->GetArrayLength() == 1);
	NN<Text::JSONObject> layerInfo;
	CHECK(layers->GetArrayObject(0).SetTo(layerInfo));
	CHECK(layerInfo->GetObjectInt64(CSTR("index")) == 0 && layerInfo->GetObjectInt64(CSTR("srid")) == 4326);
	CHECK(json->GetValueAsInt64(CSTR("nextOffset")) == 1);
	json->EndUse();
	input.SetItemU32(U8STR("offset"), 1);
	CHECK(tool.Invoke(session.GetSessionId(), input, session));
	CHECK(session.GetDataText().SetTo(text) && Text::JSONBase::ParseJSONStr(text->ToCString()).SetTo(json));
	CHECK(json->GetValueType(CSTR("nextOffset")) == Text::JSONType::Null);
	json->EndUse();
	input.SetItemStr(U8STR("action"), U8STR("render"));
	input.SetItemU32(U8STR("layer"), 0);
	input.SetItemU32(U8STR("srid"), 4326);
	input.SetItemF64(U8STR("minX"), -1);
	input.SetItemF64(U8STR("maxX"), 1);
	input.SetItemF64(U8STR("minY"), -1);
	input.SetItemF64(U8STR("maxY"), 1);
	CHECK(tool.Invoke(session.GetSessionId(), input, session));
	CHECK(session.GetAttachmentCount() == 0);
	tool.SetAttachmentPath(dir);
	input.SetItemF64(U8STR("maxY"), -1);
	CHECK(tool.Invoke(session.GetSessionId(), input, session) && session.GetAttachmentCount() == 0);
	input.SetItemF64(U8STR("maxY"), 1);
	input.SetItemI32(U8STR("layer"), -1);
	CHECK(tool.Invoke(session.GetSessionId(), input, session) && session.GetAttachmentCount() == 0);
	input.SetItemU32(U8STR("layer"), 0);
	input.SetItemF64(U8STR("srid"), 4326.5);
	CHECK(tool.Invoke(session.GetSessionId(), input, session) && session.GetAttachmentCount() == 0);
	input.SetItemU32(U8STR("srid"), 4326);
	input.SetItemF64(U8STR("minX"), Math::GetInfinity());
	CHECK(tool.Invoke(session.GetSessionId(), input, session) && session.GetAttachmentCount() == 0);
	input.SetItemF64(U8STR("minX"), -1);
	CHECK(tool.Invoke(session.GetSessionId(), input, session));
	CHECK(session.GetAttachmentCount() == 1);
	NN<Text::String> attachment;
	CHECK(session.GetAttachment(0).SetTo(attachment));
	Text::StringBuilderUTF8 filePath;
	filePath.Append(dir);
	filePath.AppendUTF8Char(IO::Path::PATH_SEPERATOR);
	filePath.Append(attachment);
	NN<Media::DrawImage> image;
	CHECK(engine->LoadImage(filePath.ToCString()).SetTo(image));
	CHECK(image->PixelGetWidth() == 1024 && image->PixelGetHeight() == 768);
	CHECK((image->PixelGet32(512, 384) & 0xffffff) != 0xffffff);
	CHECK((image->PixelGet32(0, 0) & 0xffffff) == 0xffffff);
	engine->DeleteImage(image);
	AI::AIAttachmentTool attachmentTool;
	attachmentTool.SetAttachmentPath(dir);
	Data::VariObject submit(Data::VariObject::NameType::Field);
	submit.SetItemStr(U8STR("action"), U8STR("submit"));
	submit.SetItemU32(U8STR("index"), 0);
	CHECK(attachmentTool.Invoke(session.GetSessionId(), submit, session));
	CHECK(session.GetDataText().SetTo(text) && text->Equals(UTF8STRC("Attachment will be submitted in the next message.")));
	CHECK(IO::Path::DeleteFile(filePath.ToString()));

	input.SetItemU32(U8STR("srid"), 3857);
	input.SetItemF64(U8STR("minX"), -100000);
	input.SetItemF64(U8STR("maxX"), 100000);
	input.SetItemF64(U8STR("minY"), -100000);
	input.SetItemF64(U8STR("maxY"), 100000);
	CHECK(tool.Invoke(session.GetSessionId(), input, session) && session.GetAttachmentCount() == 2);
	CHECK(session.GetAttachment(1).SetTo(attachment));
	filePath.ClearStr();
	filePath.Append(dir);
	filePath.AppendUTF8Char(IO::Path::PATH_SEPERATOR);
	filePath.Append(attachment);
	CHECK(engine->LoadImage(filePath.ToCString()).SetTo(image));
	CHECK((image->PixelGet32(512, 384) & 0xffffff) != 0xffffff);
	engine->DeleteImage(image);
	CHECK(IO::Path::DeleteFile(filePath.ToString()));

	input.SetItemU32(U8STR("layer"), 1);
	input.SetItemU32(U8STR("srid"), 4326);
	input.SetItemF64(U8STR("minX"), -1);
	input.SetItemF64(U8STR("maxX"), 1);
	input.SetItemF64(U8STR("minY"), -0.1);
	input.SetItemF64(U8STR("maxY"), 0.1);
	input.SetItemU32(U8STR("width"), 0);
	CHECK(tool.Invoke(session.GetSessionId(), input, session) && session.GetAttachmentCount() == 2);
	CHECK(session.GetDataText().SetTo(text) && text->Equals(UTF8STRC("Image width and height must be integers from 1 to 4096 pixels.")));
	input.SetItemF64(U8STR("width"), 400.5);
	CHECK(tool.Invoke(session.GetSessionId(), input, session) && session.GetAttachmentCount() == 2);
	input.SetItemU32(U8STR("width"), 400);
	input.SetItemI32(U8STR("height"), -1);
	CHECK(tool.Invoke(session.GetSessionId(), input, session) && session.GetAttachmentCount() == 2);
	input.SetItemU32(U8STR("height"), 4097);
	CHECK(tool.Invoke(session.GetSessionId(), input, session) && session.GetAttachmentCount() == 2);
	input.SetItemU32(U8STR("height"), 200);
	CHECK(tool.Invoke(session.GetSessionId(), input, session) && session.GetAttachmentCount() == 3);
	CHECK(session.GetAttachment(2).SetTo(attachment));
	filePath.ClearStr();
	filePath.Append(dir);
	filePath.AppendUTF8Char(IO::Path::PATH_SEPERATOR);
	filePath.Append(attachment);
	CHECK(engine->LoadImage(filePath.ToCString()).SetTo(image));
	CHECK(image->PixelGetWidth() == 400 && image->PixelGetHeight() == 200);
	CHECK((image->PixelGet32(380, 100) & 0xffffff) != 0xffffff);
	CHECK((image->PixelGet32(200, 100) & 0xffffff) == 0xffffff);
	engine->DeleteImage(image);
	CHECK(IO::Path::DeleteFile(filePath.ToString()));

	input.SetItemU32(U8STR("width"), 200);
	input.SetItemU32(U8STR("height"), 400);
	input.SetItemF64(U8STR("minY"), -1);
	input.SetItemF64(U8STR("maxY"), 1);
	CHECK(tool.Invoke(session.GetSessionId(), input, session) && session.GetAttachmentCount() == 4);
	CHECK(session.GetAttachment(3).SetTo(attachment));
	filePath.ClearStr();
	filePath.Append(dir);
	filePath.AppendUTF8Char(IO::Path::PATH_SEPERATOR);
	filePath.Append(attachment);
	CHECK(engine->LoadImage(filePath.ToCString()).SetTo(image));
	CHECK(image->PixelGetWidth() == 200 && image->PixelGetHeight() == 400);
	CHECK((image->PixelGet32(190, 200) & 0xffffff) != 0xffffff);
	CHECK((image->PixelGet32(100, 200) & 0xffffff) == 0xffffff);
	engine->DeleteImage(image);
	CHECK(IO::Path::DeleteFile(filePath.ToString()));

	Data::VariObject widthOnly(Data::VariObject::NameType::Field);
	widthOnly.SetItemStr(U8STR("action"), U8STR("render"));
	widthOnly.SetItemU32(U8STR("layer"), 0);
	widthOnly.SetItemU32(U8STR("srid"), 4326);
	widthOnly.SetItemF64(U8STR("minX"), -1);
	widthOnly.SetItemF64(U8STR("maxX"), 1);
	widthOnly.SetItemF64(U8STR("minY"), -1);
	widthOnly.SetItemF64(U8STR("maxY"), 1);
	widthOnly.SetItemU32(U8STR("width"), 300);
	CHECK(tool.Invoke(session.GetSessionId(), widthOnly, session) && session.GetAttachmentCount() == 5);
	CHECK(session.GetAttachment(4).SetTo(attachment));
	filePath.ClearStr();
	filePath.Append(dir);
	filePath.AppendUTF8Char(IO::Path::PATH_SEPERATOR);
	filePath.Append(attachment);
	CHECK(engine->LoadImage(filePath.ToCString()).SetTo(image));
	CHECK(image->PixelGetWidth() == 300 && image->PixelGetHeight() == 768);
	CHECK((image->PixelGet32(150, 384) & 0xffffff) != 0xffffff);
	CHECK((image->PixelGet32(299, 767) & 0xffffff) == 0xffffff);
	engine->DeleteImage(image);
	CHECK(IO::Path::DeleteFile(filePath.ToString()));

	tool.AddLayer(datumLayer);
	input.SetItemU32(U8STR("layer"), 2);
	input.SetItemU32(U8STR("srid"), 4236);
	CHECK(tool.Invoke(session.GetSessionId(), input, session) && session.GetAttachmentCount() == 5);
	CHECK(session.GetDataText().SetTo(text) && text->Equals(UTF8STRC("The layer's coordinate conversion is not supported.")));
	return true;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	AI::AISession session(CSTR("test"), CSTR(""));
	Text::CStringNN id = session.GetSessionId();
	UTF8Char tempPath[512];
	UnsafeArray<UTF8Char> end = IO::Path::GetTempFile(tempPath, id.v, id.leng);
	Text::CStringNN dir = CSTRP(tempPath, end);
	if (!IO::Path::CreateDirectory(dir))
		return 1;
	NN<Media::DrawEngine> engine = Media::DrawEngineFactory::CreateDrawEngine();
	Bool ok = TestTool(engine, dir);
	engine.Delete();
	return IO::Path::RemoveDirectory(tempPath) && ok ? 0 : 1;
}
