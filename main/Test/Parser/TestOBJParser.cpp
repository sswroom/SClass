#include "Stdafx.h"
#include "Core/Core.h"
#include "IO/StmData/MemoryDataCopy.h"
#include "IO/StmData/MemoryDataRef.h"
#include "IO/VirtualPackageFileFast.h"
#include "Math/Math_C.h"
#include "Math/Model3D.h"
#include "Media/ImageList.h"
#include "Media/StaticImage.h"
#include "Parser/FileParser/OBJParser.h"
#include "Parser/ParserList.h"

class TestOBJImageParser : public IO::FileParser
{
public:
	virtual Int32 GetName() { return (Int32)0x494a424f; }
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

class TestOBJParserList : public Parser::ParserList
{
public:
	TestOBJParserList() : Parser::ParserList() {}
};

static Optional<Math::Model3D> Parse(NN<Parser::FileParser::OBJParser> parser, Text::CStringNN text, Optional<IO::PackageFile> package)
{
	IO::StmData::MemoryDataRef fd(text.v, text.leng);
	fd.SetFullName(CSTR("test.OBJ"));
	return Optional<Math::Model3D>::ConvertFrom(parser->ParseFileHdr(fd, package, IO::ParserType::Model3D, Data::ByteArrayR(text.v, text.leng)));
}

static Bool Rejected(Text::CStringNN tail)
{
	Parser::FileParser::OBJParser parser;
	Text::StringBuilderUTF8 text;
	text.Append(CSTR("v 0 0 0\nv 1 0 0\nv 0 1 0\nvt 0 0\nvn 0 0 1\n"));
	text.Append(tail);
	NN<Math::Model3D> model;
	if (!Parse(parser, text.ToCString(), nullptr).SetTo(model)) return true;
	model.Delete();
	return false;
}

static Bool TestGeometry()
{
	Parser::FileParser::OBJParser parser;
	NN<Math::Model3D> model;
	if (!Parse(parser, CSTR(
		"# Concave polygon with independent UV and normal indices\n"
		"v +0e0 0 0\nv 2e0 0 0\nv 2 2 0\nv 1 1 0\nv 0 2 0\n"
		"vt 0 0\nvt 1 0\nvt 1 1\nvt .5 .5\nvt 0 1\nvn 0 0 1\n"
		"o polygon\ns off\nf -5/5/-1 -4/4/-1 -3/3/-1 \\\n-2/2/-1 -1/1/-1 # tail\n"
		"g plain\nf 1//1 2//1 5//1\nf 1 2 5"), nullptr).SetTo(model)) return false;
	Bool ok = model->GetCount() == 5 && model->GetTextureCount() == 0;
	if (ok)
	{
		Double area = 0;
		for (UIntOS i = 0; i < 3; i++)
		{
			NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(i));
			area += ((tri->pt2.GetX() - tri->pt1.GetX()) * (tri->pt3.GetY() - tri->pt1.GetY()) -
				(tri->pt2.GetY() - tri->pt1.GetY()) * (tri->pt3.GetX() - tri->pt1.GetX())) * 0.5;
			ok = ok && tri->elementId == 1 && tri->texture.hasUV && tri->texture.textureIndex == INVALID_INDEX;
		}
		NN<Math::Model3D::Triangle> plain = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(3));
		Math::Vector3D minPt, maxPt;
		model->GetBounds(minPt, maxPt);
		ok = ok && area == 3 && !plain->texture.hasUV && plain->elementId == 2 &&
			minPt == Math::Vector3D(0, 0, 0) && maxPt == Math::Vector3D(2, 2, 0);
	}
	model.Delete();
	return ok;
}

static Bool TestTextures()
{
	static const UTF8Char mtlText[] =
		"newmtl first\nKd 1 1 1\nmap_Kd -clamp\ton ./image one.jpg\n"
		"newmtl second\nmap_Kd missing.jpg\n"
		"newmtl third\nmap_Kd -s 2 2 1 image one.jpg\n"
		"newmtl fourth\nmap_Kd broken.jpg\n"
		"newmtl fifth\nmap_Kd ../outside.jpg\n";
	static const UTF8Char objText[] =
		"mtllib ./materials/test.mtl\nv 0 0 0\nv 2 0 0\nv 0 2 0\n"
		"vt 0 0\nvt 1 0\nvt 0 1\n"
		"usemtl first\nf 1/3 2/1 3/2\nf 1/1 2/2 3/3\n"
		"usemtl second\nf 1 2 3\nusemtl third\nf 1 2 3\nusemtl fourth\nf 1 2 3\n"
		"usemtl fifth\nf 1 2 3\n";
	IO::VirtualPackageFileFast pkg(CSTR("test"));
	NN<IO::VirtualPackageFileFast> materials;
	NEW_CLASSNN(materials, IO::VirtualPackageFileFast(CSTR("materials")));
	IO::StmData::MemoryDataCopy mtl(mtlText, sizeof(mtlText) - 1);
	static const UInt8 imageData[] = {'T', 'E', 'S', 'T'};
	static const UInt8 brokenData[] = {'B', 'A', 'D', '!'};
	IO::StmData::MemoryDataCopy image(imageData, sizeof(imageData));
	IO::StmData::MemoryDataCopy broken(brokenData, sizeof(brokenData));
	materials->AddData(mtl, 0, sizeof(mtlText) - 1, IO::PackFileItem::HeaderType::No, CSTR("test.mtl"), nullptr, nullptr, nullptr, 0);
	materials->AddData(image, 0, sizeof(imageData), IO::PackFileItem::HeaderType::No, CSTR("image one.jpg"), nullptr, nullptr, nullptr, 0);
	materials->AddData(broken, 0, sizeof(brokenData), IO::PackFileItem::HeaderType::No, CSTR("broken.jpg"), nullptr, nullptr, nullptr, 0);
	pkg.AddPack(materials, CSTR("materials"), nullptr, nullptr, nullptr, 0);
	TestOBJParserList parsers;
	NN<TestOBJImageParser> imageParser;
	NEW_CLASSNN(imageParser, TestOBJImageParser());
	parsers.AddFileParser(imageParser);
	NN<Parser::FileParser::OBJParser> parser;
	NEW_CLASSNN(parser, Parser::FileParser::OBJParser());
	parsers.AddFileParser(parser);
	IO::StmData::MemoryDataRef fd(objText, sizeof(objText) - 1);
	fd.SetFullName(CSTR("test.obj"));
	NN<IO::ParsedObject> obj;
	if (!parsers.ParseFile(fd, pkg, IO::ParserType::Model3D).SetTo(obj)) return false;
	NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(obj);
	NN<Math::Model3D::Texture> texture;
	Bool ok = model->GetCount() == 6 && model->GetTextureCount() == 5 &&
		model->GetTexture(0).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::Loaded &&
		texture->image.NotNull() && !texture->repeatU && !texture->repeatV &&
		texture->name->Equals(CSTR("materials/image one.jpg")) &&
		model->GetTexture(1).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::NotFound &&
		model->GetTexture(2).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::Unsupported &&
		model->GetTexture(3).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::DecodeFailed &&
		model->GetTexture(4).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::Unsupported;
	if (model->GetCount())
	{
		NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(0));
		ok = ok && tri->texture.hasUV && tri->texture.textureIndex == 0 &&
			tri->texture.uv[0] == Math::Coord2DDbl(0, 1) && tri->texture.uv[1] == Math::Coord2DDbl(0, 0) &&
			tri->texture.uv[2] == Math::Coord2DDbl(1, 0);
	}
	model.Delete();
	if (!ok) return false;
	parser->SetParserList(nullptr);
	if (!Parse(parser, CSTRZP(objText, objText + sizeof(objText) - 1), pkg).SetTo(model)) return false;
	ok = model->GetTexture(0).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::NoParser;
	model.Delete();
	return ok;
}

static Bool TestVertices()
{
	Parser::FileParser::OBJParser parser;
	NN<Math::Model3D> model;
	if (!Parse(parser, CSTR(
		"v 0 0 4 2\nv 4 0 4 2\nv 4 4 4 2\nv 0 4 4 2\n"
		"vt 0\nvt 1 0 0\nvt 1 1\nvt 0 1\n"
		"f -1/-1 -2/-2 -3/-3 -4/-4\nv 100 100 100\n"), nullptr).SetTo(model)) return false;
	Bool ok = model->GetCount() == 2;
	Math::Vector3D minPt, maxPt;
	model->GetBounds(minPt, maxPt);
	ok = ok && minPt == Math::Vector3D(0, 0, 2) && maxPt == Math::Vector3D(2, 2, 2);
	Double area = 0;
	for (UIntOS i = 0; i < model->GetCount(); i++)
	{
		NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(i));
		area += ((tri->pt2.GetX() - tri->pt1.GetX()) * (tri->pt3.GetY() - tri->pt1.GetY()) -
			(tri->pt2.GetY() - tri->pt1.GetY()) * (tri->pt3.GetX() - tri->pt1.GetX())) * 0.5;
	}
	model.Delete();
	return ok && area == -4;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	if (!TestGeometry()) return 1;
	if (!TestTextures()) return 2;
	if (!TestVertices()) return 4;
	if (!Rejected(CSTR("f 0 2 3\n")) || !Rejected(CSTR("f -4 2 3\n")) ||
		!Rejected(CSTR("f 1/2 2/1 3/1\n")) || !Rejected(CSTR("f 1//2 2//1 3//1\n")) ||
		!Rejected(CSTR("f 1/1 2 3\n")) || !Rejected(CSTR("f 1 2\n")) ||
		!Rejected(CSTR("f 18446744073709551616 2 3\n")) || !Rejected(CSTR("f 1/ 2/ 3/\n")) ||
		!Rejected(CSTR("f 1/1/1/1 2/1/1 3/1/1\n")) ||
		!Rejected(CSTR("v 1e 0 0\nf 1 2 3\n")) || !Rejected(CSTR("v NaN 0 0\nf 1 2 3\n")) ||
		!Rejected(CSTR("v 1e9999 0 0\nf 1 2 3\n")) || !Rejected(CSTR("v 1 2 3 0\nf 1 2 3\n")) ||
		!Rejected(CSTR("f 1 2 4\n")) || !Rejected(CSTR("f 1//1 2//1 3\n")) ||
		!Rejected(CSTR("f 1 2 3 \\\n")) || !Rejected(CSTR("l 1 2\n"))) return 3;
	return 0;
}
