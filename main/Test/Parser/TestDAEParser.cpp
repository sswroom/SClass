#include "Stdafx.h"
#include "Core/Core.h"
#include "IO/StmData/MemoryDataCopy.h"
#include "IO/StmData/MemoryDataRef.h"
#include "IO/VirtualPackageFileFast.h"
#include "Math/Math_C.h"
#include "Math/Model3D.h"
#include "Media/ImageList.h"
#include "Media/StaticImage.h"
#include "Parser/FileParser/DAEParser.h"
#include "Parser/ParserList.h"

class TestDAEImageParser : public IO::FileParser
{
public:
	virtual Int32 GetName() { return *(Int32*)"TDAI"; }
	virtual void PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t) {}
	virtual IO::ParserType GetParserType() { return IO::ParserType::ImageList; }
	virtual Optional<IO::ParsedObject> ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
	{
		if (fd->GetDataSize() != 4 || hdr[0] != 'T') return nullptr;
		NN<Media::StaticImage> img;
		NEW_CLASSNN(img, Media::StaticImage(Math::Size2D<UIntOS>(1, 1), 0, 32, Media::PF_B8G8R8A8, 0, Media::ColorProfile(), Media::ColorProfile::YUVT_UNKNOWN, Media::AT_ALPHA_ALL_FF, Media::YCOFST_C_CENTER_LEFT));
		NN<Media::ImageList> list;
		NEW_CLASSNN(list, Media::ImageList(fd->GetFullName()));
		list->AddImage(img, 0);
		return list;
	}
};

class TestDAEParserList : public Parser::ParserList
{
public:
	TestDAEParserList() : Parser::ParserList() {}
};

static const UTF8Char dae[] =
	"<?xml version=\"1.0\"?><COLLADA xmlns=\"http://www.collada.org/2005/11/COLLADASchema\" version=\"1.4.1\">"
	"<asset><unit meter=\"+5e-1\"/><up_axis>Z_UP</up_axis></asset>"
	"<library_images><image id=\"image\"><init_from>image%20one.jpg</init_from></image></library_images>"
	"<library_effects><effect id=\"effect\"><profile_COMMON>"
	"<newparam sid=\"surface\"><surface type=\"2D\"><init_from>image</init_from></surface></newparam>"
	"<newparam sid=\"sampler\"><sampler2D><source>surface</source><wrap_s>CLAMP</wrap_s></sampler2D></newparam>"
	"<technique sid=\"common\"><lambert><diffuse><texture texture=\"sampler\" texcoord=\"UV\"/></diffuse></lambert></technique>"
	"</profile_COMMON></effect></library_effects>"
	"<library_materials><material id=\"material\"><instance_effect url=\"#effect\"/></material></library_materials>"
	"<library_geometries><geometry id=\"geo\"><mesh>"
	"<source id=\"positions\"><float_array id=\"pa\" count=\"21\">99 0 0 0 77 +2e0 0 0 77 2 2 0 77 1 1 0 77 0 2 0 77</float_array>"
	"<technique_common><accessor source=\"#pa\" count=\"5\" stride=\"4\" offset=\"1\"><param name=\"X\"/><param name=\"Y\"/><param name=\"Z\"/></accessor></technique_common></source>"
	"<source id=\"uv\"><float_array id=\"ua\" count=\"10\">0 0 1 0 1 1 0.5 0.5 0 1</float_array>"
	"<technique_common><accessor source=\"#ua\" count=\"5\" stride=\"2\"><param name=\"S\"/><param name=\"T\"/></accessor></technique_common></source>"
	"<vertices id=\"v\"><input semantic=\"POSITION\" source=\"#positions\"/></vertices>"
	"<triangles count=\"1\" material=\"sym\"><input semantic=\"TEXCOORD\" source=\"#uv\" offset=\"1\" set=\"1\"/><input semantic=\"VERTEX\" source=\"#v\" offset=\"0\"/>"
	"<p>0 4 1 1 4 0</p></triangles>"
	"<polylist count=\"1\" material=\"sym\"><input semantic=\"VERTEX\" source=\"#v\" offset=\"0\"/><input semantic=\"TEXCOORD\" source=\"#uv\" offset=\"1\" set=\"1\"/>"
	"<vcount>5</vcount><p>0 0 1 1 2 2 3 3 4 4</p></polylist>"
	"</mesh></geometry></library_geometries>"
	"<library_visual_scenes><visual_scene id=\"scene\"><node>"
	"<translate>10 20 30</translate><scale>2 1 1</scale>"
	"<instance_geometry url=\"#geo\"><bind_material><technique_common>"
	"<instance_material symbol=\"sym\" target=\"#material\"><bind_vertex_input semantic=\"UV\" input_semantic=\"TEXCOORD\" input_set=\"1\"/></instance_material>"
	"</technique_common></bind_material></instance_geometry>"
	"<node><translate>0 0 2</translate><instance_geometry url=\"#geo\"><bind_material><technique_common>"
	"<instance_material symbol=\"sym\" target=\"#material\"><bind_vertex_input semantic=\"UV\" input_semantic=\"TEXCOORD\" input_set=\"1\"/></instance_material>"
	"</technique_common></bind_material></instance_geometry></node>"
	"</node></visual_scene></library_visual_scenes><scene><instance_visual_scene url=\"#scene\"/></scene></COLLADA>";

static Bool Rejected(NN<Parser::FileParser::DAEParser> parser, NN<IO::PackageFile> pkg, Text::CStringNN find, Text::CStringNN replace)
{
	Text::StringBuilderUTF8 text;
	text.AppendC(dae, sizeof(dae) - 1);
	text.ReplaceStr(find.v, find.leng, replace.v, replace.leng);
	IO::StmData::MemoryDataRef fd(text.v, text.leng);
	fd.SetFullName(CSTR("bad.dae"));
	NN<IO::ParsedObject> obj;
	if (parser->ParseFileHdr(fd, pkg, IO::ParserType::Model3D, Data::ByteArrayR(text.v, text.leng)).SetTo(obj))
	{
		obj.Delete();
		return false;
	}
	return true;
}

static Bool TestTransforms(NN<Parser::FileParser::DAEParser> parser, NN<IO::PackageFile> pkg)
{
	Text::StringBuilderUTF8 text;
	text.AppendC(dae, sizeof(dae) - 1);
	text.ReplaceStr(UTF8STRC("<up_axis>Z_UP</up_axis>"), UTF8STRC("<up_axis>Y_UP</up_axis>"));
	text.ReplaceStr(UTF8STRC("<translate>10 20 30</translate><scale>2 1 1</scale>"),
		UTF8STRC("<matrix>1 0 0 10 0 1 0 20 0 0 1 30 0 0 0 1</matrix><rotate>0 0 1 90</rotate>"));
	IO::StmData::MemoryDataRef fd(text.v, text.leng);
	fd.SetFullName(CSTR("transforms.dae"));
	NN<IO::ParsedObject> obj;
	if (!parser->ParseFileHdr(fd, pkg, IO::ParserType::Model3D, Data::ByteArrayR(text.v, text.leng)).SetTo(obj)) return false;
	NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(obj);
	Bool ok = model->GetCount() == 8;
	if (ok)
	{
		NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(0));
		ok = Math_Abs(tri->pt1.GetX() - 5) < 0.000001 && Math_Abs(tri->pt1.GetY() + 15) < 0.000001 &&
			Math_Abs(tri->pt1.GetZ() - 10) < 0.000001 && Math_Abs(tri->pt2.GetX() - 5) < 0.000001 &&
			Math_Abs(tri->pt2.GetY() + 15) < 0.000001 && Math_Abs(tri->pt2.GetZ() - 11) < 0.000001;
	}
	model.Delete();
	return ok;
}

static Bool TestTextureStatus(NN<IO::PackageFile> pkg, NN<Parser::ParserList> parsers)
{
	Parser::FileParser::DAEParser parser;
	IO::StmData::MemoryDataRef fd(dae, sizeof(dae) - 1);
	fd.SetFullName(CSTR("no-parser.dae"));
	NN<IO::ParsedObject> obj;
	if (!parser.ParseFileHdr(fd, pkg, IO::ParserType::Model3D, Data::ByteArrayR(dae, sizeof(dae) - 1)).SetTo(obj)) return false;
	NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(obj);
	NN<Math::Model3D::Texture> texture;
	Bool ok = model->GetTexture(0).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::NoParser;
	model.Delete();
	if (!ok) return false;
	parser.SetParserList(parsers);
	Text::StringBuilderUTF8 text;
	text.AppendC(dae, sizeof(dae) - 1);
	text.ReplaceStr(UTF8STRC("image%20one.jpg"), UTF8STRC("%2e%2e/image%20one.jpg"));
	IO::StmData::MemoryDataRef unsafeFd(text.v, text.leng);
	unsafeFd.SetFullName(CSTR("unsafe.dae"));
	if (!parser.ParseFileHdr(unsafeFd, pkg, IO::ParserType::Model3D, Data::ByteArrayR(text.v, text.leng)).SetTo(obj)) return false;
	model = NN<Math::Model3D>::ConvertFrom(obj);
	ok = model->GetTexture(0).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::NotFound;
	model.Delete();
	return ok;
}

static Bool TestPolygons(NN<Parser::FileParser::DAEParser> parser, NN<IO::PackageFile> pkg)
{
	Text::StringBuilderUTF8 text;
	text.AppendC(dae, sizeof(dae) - 1);
	text.ReplaceStr(UTF8STRC("<polylist count=\"1\""), UTF8STRC("<polygons count=\"1\""));
	text.ReplaceStr(UTF8STRC("</polylist>"), UTF8STRC("</polygons>"));
	text.ReplaceStr(UTF8STRC("<vcount>5</vcount>"), UTF8STRC(""));
	IO::StmData::MemoryDataRef fd(text.v, text.leng);
	fd.SetFullName(CSTR("polygons.dae"));
	NN<IO::ParsedObject> obj;
	if (!parser->ParseFileHdr(fd, pkg, IO::ParserType::Model3D, Data::ByteArrayR(text.v, text.leng)).SetTo(obj)) return false;
	NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(obj);
	Bool ok = model->GetCount() == 8;
	model.Delete();
	return ok;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	static const UInt8 imageData[] = {'T', 'E', 'S', 'T'};
	IO::StmData::MemoryDataCopy image(imageData, sizeof(imageData));
	IO::VirtualPackageFileFast pkg(CSTR("test"));
	pkg.AddData(image, 0, sizeof(imageData), IO::PackFileItem::HeaderType::No, CSTR("image one.jpg"), nullptr, nullptr, nullptr, 0);
	TestDAEParserList parsers;
	NN<TestDAEImageParser> imageParser;
	NEW_CLASSNN(imageParser, TestDAEImageParser());
	parsers.AddFileParser(imageParser);
	Parser::FileParser::DAEParser parser;
	parser.SetParserList(parsers);
	IO::StmData::MemoryDataRef fd(dae, sizeof(dae) - 1);
	fd.SetFullName(CSTR("test.dae"));
	NN<IO::ParsedObject> obj;
	if (!parser.ParseFileHdr(fd, pkg, IO::ParserType::Model3D, Data::ByteArrayR(dae, sizeof(dae) - 1)).SetTo(obj)) return 1;
	NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(obj);
	NN<Math::Model3D::Texture> texture;
	Math::Vector3D minPt, maxPt;
	model->GetBounds(minPt, maxPt);
	Bool ok = model->GetCount() == 8 && model->GetTextureCount() == 1 &&
		model->GetTexture(0).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::Loaded &&
		!texture->repeatU && texture->repeatV &&
		minPt == Math::Vector3D(5, 10, 15) && maxPt == Math::Vector3D(7, 11, 16);
	if (model->GetCount() == 8)
	{
		NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(0));
		ok = ok && tri->pt1 == Math::Vector3D(5, 10, 15) && tri->pt2 == Math::Vector3D(7, 10, 15) &&
			tri->pt3 == Math::Vector3D(5, 11, 15) && tri->texture.hasUV && tri->texture.textureIndex == 0 &&
			tri->texture.uv[0] == Math::Coord2DDbl(0, 1) && tri->texture.uv[1] == Math::Coord2DDbl(1, 0);
		Double area = 0;
		for (UIntOS i = 1; i < 4; i++)
		{
			tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(i));
			area += ((tri->pt2.GetX() - tri->pt1.GetX()) * (tri->pt3.GetY() - tri->pt1.GetY()) -
				(tri->pt2.GetY() - tri->pt1.GetY()) * (tri->pt3.GetX() - tri->pt1.GetX())) * 0.5;
		}
		ok = ok && area == 1.5;
	}
	model.Delete();
	if (!ok) return 2;
	if (!Rejected(parser, pkg, CSTR("<p>0 4 1 1 4 0</p>"), CSTR("<p>0 4 9 1 4 0</p>"))) return 3;
	if (!Rejected(parser, pkg, CSTR("<vcount>5</vcount>"), CSTR("<vcount>6</vcount>"))) return 4;
	if (!Rejected(parser, pkg, CSTR("url=\"#geo\""), CSTR("url=\"#missing\""))) return 5;
	if (!Rejected(parser, pkg, CSTR("</COLLADA>"), CSTR(""))) return 6;
	if (!Rejected(parser, pkg, CSTR("+2e0"), CSTR("2e"))) return 7;
	if (!Rejected(parser, pkg, CSTR("<p>0 4 1 1 4 0</p>"), CSTR("<p>18446744073709551616 4 1 1 4 0</p>"))) return 8;
	if (!Rejected(parser, pkg, CSTR("<library_visual_scenes><visual_scene id=\"scene\"><node>"),
		CSTR("<library_nodes><node id=\"loop\"><instance_node url=\"#loop\"/></node></library_nodes><library_visual_scenes><visual_scene id=\"scene\"><node><instance_node url=\"#loop\"/>"))) return 9;
	if (!TestTransforms(parser, pkg)) return 10;
	if (!TestTextureStatus(pkg, parsers)) return 11;
	if (!TestPolygons(parser, pkg)) return 12;
	if (!Rejected(parser, pkg, CSTR("<p>0 4 1 1 4 0</p>"), CSTR("<p>0 4 1 1 4 0</p><p>0 0 1 1 4 4</p>"))) return 13;
	NN<Parser::FileParser::DAEParser> registered;
	NEW_CLASSNN(registered, Parser::FileParser::DAEParser());
	parsers.AddFileParser(registered);
	if (!parsers.ParseFile(fd, pkg, IO::ParserType::Model3D).SetTo(obj)) return 14;
	model = NN<Math::Model3D>::ConvertFrom(obj);
	ok = model->GetCount() == 8 && model->GetTexture(0).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::Loaded;
	model.Delete();
	if (!ok) return 15;
	return 0;
}
