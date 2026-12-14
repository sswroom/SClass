#include "Stdafx.h"
#include "Core/Core.h"
#include "IO/StmData/MemoryDataCopy.h"
#include "IO/StmData/MemoryDataRef.h"
#include "IO/VirtualPackageFileFast.h"
#include "Math/Math_C.h"
#include "Math/Model3D.h"
#include "Media/ImageList.h"
#include "Media/Model3DTextureRenderer.h"
#include "Media/StaticImage.h"
#include "Parser/FileParser/FBXParser.h"
#include "Parser/ParserList.h"

class TestFBXImageParser : public IO::FileParser
{
public:
	UIntOS count;

	TestFBXImageParser() { this->count = 0; }
	virtual Int32 GetName() { return *(Int32*)"TFBI"; }
	virtual void PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t) {}
	virtual IO::ParserType GetParserType() { return IO::ParserType::ImageList; }
	virtual Optional<IO::ParsedObject> ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
	{
		this->count++;
		if (fd->GetDataSize() != 4 || hdr[0] != 'T' || hdr[1] != 'E' || hdr[2] != 'S' || hdr[3] != 'T')
			return nullptr;
		NN<Media::StaticImage> img;
		NEW_CLASSNN(img, Media::StaticImage(Math::Size2D<UIntOS>(2, 1), 0, 32, Media::PF_B8G8R8A8, 0, Media::ColorProfile(), Media::ColorProfile::YUVT_UNKNOWN, Media::AT_ALPHA_ALL_FF, Media::YCOFST_C_CENTER_LEFT));
		NN<Media::ImageList> list;
		NEW_CLASSNN(list, Media::ImageList(fd->GetFullName()));
		list->AddImage(img, 0);
		return list;
	}
};

class TestFBXParserList : public Parser::ParserList
{
public:
	TestFBXParserList() : Parser::ParserList() {}
};

static Int32 TestTextures()
{
	static const UTF8Char fbx[] =
		"; FBX 7.4.0 project file\n"
		"FBXHeaderExtension: { FBXHeaderVersion: 1003\n FBXVersion: 7400\n }\n"
		"Objects: {\n"
		" Geometry: 1, \"Geometry::Shape\", \"Mesh\" {\n"
		"  Vertices: *12 { a: 0,0,0,1,0,0,1,1,0,0,1,0 }\n"
		"  PolygonVertexIndex: *6 { a: 0,1,-3,0,2,-4 }\n"
		"  LayerElementUV: 0 {\n"
		"   Name: \"UVMap\"\n"
		"   MappingInformationType: \"ByPolygonVertex\"\n"
		"   ReferenceInformationType: \"IndexToDirect\"\n"
		"   UV: *8 { a: 0,0,1,0,1,1,0,1 }\n"
		"   UVIndex: *6 { a: 0,1,2,0,2,3 }\n"
		"  }\n"
		"  LayerElementMaterial: 0 {\n"
		"   MappingInformationType: \"ByPolygon\"\n"
		"   ReferenceInformationType: \"IndexToDirect\"\n"
		"   Materials: *2 { a: 0,1 }\n"
		"  }\n"
		"  Layer: 0 {\n"
		"   LayerElement: { Type: \"LayerElementUV\"\n TypedIndex: 0 }\n"
		"   LayerElement: { Type: \"LayerElementMaterial\"\n TypedIndex: 0 }\n"
		"  }\n"
		" }\n"
		" Model: 2, \"Model::First\", \"Mesh\" {}\n"
		" Model: 7, \"Model::Second\", \"Mesh\" {}\n"
		" Material: 3, \"Material::Present\", \"\" { ShadingModel: \"phong\" }\n"
		" Material: 4, \"Material::Missing\", \"\" { ShadingModel: \"phong\" }\n"
		" Texture: 5, \"Texture::Present\", \"\" {\n"
		"  Type: \"TextureVideoClip\"\n"
		"  FileName: \"C:\\\\old\\\\present.jpg\"\n"
		"  RelativeFilename: \"present.jpg\"\n"
		"  ModelUVTranslation: 0,0\n"
		"  ModelUVScaling: 1,1\n"
		" }\n"
		" Texture: 6, \"Texture::Missing\", \"\" {\n"
		"  Type: \"TextureVideoClip\"\n"
		"  FileName: \"missing.jpg\"\n"
		"  RelativeFilename: \"missing.jpg\"\n"
		" }\n"
		"}\n"
		"Connections: {\n"
		" C: \"OO\",1,2\n C: \"OO\",1,7\n"
		" C: \"OO\",2,0\n C: \"OO\",7,0\n"
		" C: \"OO\",3,2\n C: \"OO\",4,2\n"
		" C: \"OO\",4,7\n C: \"OO\",3,7\n"
		" C: \"OP\",5,3,\"DiffuseColor\"\n C: \"OP\",6,4,\"DiffuseColor\"\n"
		"}\n";
	static const UInt8 imageData[] = {'T', 'E', 'S', 'T'};
	IO::StmData::MemoryDataCopy imageFd(imageData, sizeof(imageData));
	IO::VirtualPackageFileFast pkg(CSTR("test"));
	pkg.AddData(imageFd, 0, sizeof(imageData), IO::PackFileItem::HeaderType::No, CSTR("present.jpg"), nullptr, nullptr, nullptr, 0);
	IO::StmData::MemoryDataRef fd(fbx, sizeof(fbx) - 1);
	fd.SetFullName(CSTR("model.fbx"));
	TestFBXParserList parsers;
	NN<TestFBXImageParser> imageParser;
	NEW_CLASSNN(imageParser, TestFBXImageParser());
	parsers.AddFileParser(imageParser);
	Parser::FileParser::FBXParser parser;
	NN<IO::ParsedObject> obj;
	if (!parser.ParseFileHdr(fd, pkg, IO::ParserType::Unknown, Data::ByteArrayR(fbx, sizeof(fbx) - 1)).SetTo(obj))
		return 10;
	NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(obj);
	Bool ok = model->GetTextureCount() == 2;
	for (UIntOS i = 0; i < model->GetTextureCount(); i++)
	{
		NN<Math::Model3D::Texture> texture;
		ok = ok && model->GetTexture(i).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::NoParser;
	}
	model.Delete();
	if (!ok)
		return 11;
	parser.SetParserList(parsers);
	if (!parser.ParseFileHdr(fd, pkg, IO::ParserType::Unknown, Data::ByteArrayR(fbx, sizeof(fbx) - 1)).SetTo(obj))
		return 12;
	model = NN<Math::Model3D>::ConvertFrom(obj);
	ok = model->GetCount() == 4 && model->GetTextureCount() == 2 && imageParser->count == 1;
	UIntOS loadedCount = 0;
	UIntOS missingCount = 0;
	for (UIntOS i = 0; i < model->GetTextureCount(); i++)
	{
		NN<Math::Model3D::Texture> texture;
		if (!model->GetTexture(i).SetTo(texture))
			ok = false;
		else if (texture->status == Math::Model3D::TextureStatus::Loaded)
		{
			NN<Media::RasterImage> image;
			ok = ok && texture->name->Equals(CSTR("present.jpg")) && texture->image.SetTo(image) &&
				image->info.dispSize.x == 2 && image->info.dispSize.y == 1;
			loadedCount++;
		}
		else if (texture->status == Math::Model3D::TextureStatus::NotFound && texture->image.IsNull())
			missingCount++;
		else
			ok = false;
	}
	UIntOS firstFaceLoaded = 0;
	UIntOS secondFaceLoaded = 0;
	for (UIntOS i = 0; i < model->GetCount(); i++)
	{
		NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(i));
		NN<Math::Model3D::Texture> texture;
		if (!tri->texture.hasUV || !model->GetTexture(tri->texture.textureIndex).SetTo(texture))
		{
			ok = false;
			continue;
		}
		Bool firstFace = false;
		for (UIntOS n = 0; n < 3; n++)
		{
			const Math::Vector3D &point = n == 0 ? tri->pt1 : (n == 1 ? tri->pt2 : tri->pt3);
			ok = ok && tri->texture.uv[n].x == point.GetX() && tri->texture.uv[n].y == point.GetY();
			if (point.GetX() == 1 && point.GetY() == 0)
				firstFace = true;
		}
		if (texture->status == Math::Model3D::TextureStatus::Loaded)
		{
			if (firstFace) firstFaceLoaded++;
			else secondFaceLoaded++;
		}
	}
	model.Delete();
	if (!ok || loadedCount != 1 || missingCount != 1 || firstFaceLoaded != 1 || secondFaceLoaded != 1)
		return 13;
	static const UInt8 badData[] = {'B', 'A', 'D', '!'};
	IO::StmData::MemoryDataCopy badFd(badData, sizeof(badData));
	pkg.AddData(badFd, 0, sizeof(badData), IO::PackFileItem::HeaderType::No, CSTR("missing.jpg"), nullptr, nullptr, nullptr, 0);
	if (!parser.ParseFileHdr(fd, pkg, IO::ParserType::Unknown, Data::ByteArrayR(fbx, sizeof(fbx) - 1)).SetTo(obj))
		return 14;
	model = NN<Math::Model3D>::ConvertFrom(obj);
	UIntOS failedCount = 0;
	for (UIntOS i = 0; i < model->GetTextureCount(); i++)
	{
		NN<Math::Model3D::Texture> texture;
		if (model->GetTexture(i).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::DecodeFailed && texture->image.IsNull())
			failedCount++;
	}
	model.Delete();
	return failedCount == 1 ? 0 : 15;
}

static Int32 TestEmbeddedTexture()
{
	static const UTF8Char fbx[] =
		"; FBX 7.4.0 project file\n"
		"FBXHeaderExtension: { FBXHeaderVersion: 1003\n FBXVersion: 7400\n }\n"
		"Objects: {\n"
		" Geometry: 1, \"Geometry::Shape\", \"Mesh\" {\n"
		"  Vertices: *9 { a: 0,0,0,1,0,0,0,1,0 }\n"
		"  PolygonVertexIndex: *3 { a: 0,1,-3 }\n"
		"  LayerElementUV: 0 {\n"
		"   Name: \"UVMap\"\n"
		"   MappingInformationType: \"ByPolygonVertex\"\n"
		"   ReferenceInformationType: \"Direct\"\n"
		"   UV: *6 { a: 0,0,1,0,0,1 }\n"
		"  }\n"
		"  Layer: 0 { LayerElement: { Type: \"LayerElementUV\"\n TypedIndex: 0 } }\n"
		" }\n"
		" Model: 2, \"Model::Shape\", \"Mesh\" {}\n"
		" Material: 3, \"Material::Surface\", \"\" { ShadingModel: \"phong\" }\n"
		" Texture: 4, \"Texture::Image\", \"\" {\n"
		"  Type: \"TextureVideoClip\"\n"
		"  RelativeFilename: \"embedded.jpg\"\n"
		"  Properties70: {\n"
		"   P: \"UVSet\", \"KString\", \"\", \"\", \"UVMap\"\n"
		"   P: \"Translation\", \"Vector3D\", \"Vector\", \"\", 0.25,0.5,0\n"
		"   P: \"WrapModeU\", \"enum\", \"\", \"\", 1\n"
		"   P: \"WrapModeV\", \"enum\", \"\", \"\", 0\n"
		"  }\n"
		" }\n"
		" Video: 5, \"Video::Image\", \"Clip\" {\n"
		"  Type: \"Clip\"\n"
		"  RelativeFilename: \"embedded.jpg\"\n"
		"  Content: , \"VEVTVA==\"\n"
		" }\n"
		"}\n"
		"Connections: {\n"
		" C: \"OO\",1,2\n C: \"OO\",2,0\n C: \"OO\",3,2\n"
		" C: \"OP\",4,3,\"DiffuseColor\"\n C: \"OO\",5,4\n"
		"}\n";
	IO::StmData::MemoryDataRef fd(fbx, sizeof(fbx) - 1);
	fd.SetFullName(CSTR("embedded.fbx"));
	TestFBXParserList parsers;
	NN<TestFBXImageParser> imageParser;
	NEW_CLASSNN(imageParser, TestFBXImageParser());
	parsers.AddFileParser(imageParser);
	Parser::FileParser::FBXParser parser;
	parser.SetParserList(parsers);
	NN<IO::ParsedObject> obj;
	if (!parser.ParseFileHdr(fd, nullptr, IO::ParserType::Model3D, Data::ByteArrayR(fbx, sizeof(fbx) - 1)).SetTo(obj))
		return 16;
	NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(obj);
	Bool ok = model->GetCount() == 1 && model->GetTextureCount() == 1 && imageParser->count == 1;
	NN<Math::Model3D::Texture> texture;
	ok = ok && model->GetTexture(0).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::Loaded &&
		!texture->repeatU && texture->repeatV;
	if (model->GetCount() == 1)
	{
		NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(0));
		ok = ok && tri->texture.textureIndex == 0 && tri->texture.hasUV;
		for (UIntOS i = 0; i < 3; i++)
		{
			const Math::Vector3D &point = i == 0 ? tri->pt1 : (i == 1 ? tri->pt2 : tri->pt3);
			ok = ok && tri->texture.uv[i].x == point.GetX() - 0.25 && tri->texture.uv[i].y == point.GetY() - 0.5;
		}
	}
	model.Delete();
	return ok ? 0 : 17;
}

static Int32 TestTextureRendering()
{
	Media::StaticImage target(Math::Size2D<UIntOS>(2, 2), 0, 32, Media::PF_B8G8R8A8, 0, Media::ColorProfile(), Media::ColorProfile::YUVT_UNKNOWN, Media::AT_ALPHA_ALL_FF, Media::YCOFST_C_CENTER_LEFT);
	Media::StaticImage texture(Math::Size2D<UIntOS>(2, 2), 0, 32, Media::PF_B8G8R8A8, 0, Media::ColorProfile(), Media::ColorProfile::YUVT_UNKNOWN, Media::AT_ALPHA_ALL_FF, Media::YCOFST_C_CENTER_LEFT);
	texture.FillColor(0xff000000);
	texture.data[2] = 255;
	texture.data[4] = 255;
	texture.data[9] = 255;
	texture.data[12] = 255;
	texture.data[13] = 255;
	texture.data[14] = 255;
	Math::Coord2DDbl points[] = {Math::Coord2DDbl(0, 0), Math::Coord2DDbl(4, 0), Math::Coord2DDbl(0, 4)};
	Math::Coord2DDbl uv[] = {Math::Coord2DDbl(0.25, 0.75), Math::Coord2DDbl(0.25, 0.75), Math::Coord2DDbl(0.25, 0.75)};
	target.FillColor(0xff000000);
	Media::Model3DTextureRenderer::DrawTriangle(target, points, uv, texture, true, true, 0);
	if (target.data[0] != 0 || target.data[1] != 0 || target.data[2] != 255)
		return 18;
	for (UIntOS i = 0; i < 3; i++)
		uv[i] = Math::Coord2DDbl(-0.75, -0.75);
	Media::Model3DTextureRenderer::DrawTriangle(target, points, uv, texture, true, true, 0);
	if (target.data[0] != 0 || target.data[1] != 255 || target.data[2] != 0)
		return 19;
	for (UIntOS i = 0; i < 3; i++)
		uv[i] = Math::Coord2DDbl(1.5, 1.5);
	Media::Model3DTextureRenderer::DrawTriangle(target, points, uv, texture, false, false, 0);
	if (target.data[0] != 255 || target.data[1] != 0 || target.data[2] != 0)
		return 20;
	Media::Model3DTextureRenderer::DrawTriangle(target, points, uv, nullptr, false, false, 0xff123456);
	if (target.data[0] != 0x56 || target.data[1] != 0x34 || target.data[2] != 0x12)
		return 21;
	Media::StaticImage interpolated(Math::Size2D<UIntOS>(4, 4), 0, 32, Media::PF_B8G8R8A8, 0, Media::ColorProfile(), Media::ColorProfile::YUVT_UNKNOWN, Media::AT_ALPHA_ALL_FF, Media::YCOFST_C_CENTER_LEFT);
	uv[0] = Math::Coord2DDbl(0, 1);
	uv[1] = Math::Coord2DDbl(1, 1);
	uv[2] = Math::Coord2DDbl(0, 0);
	interpolated.FillColor(0xff000000);
	Media::Model3DTextureRenderer::DrawTriangle(interpolated, points, uv, texture, false, false, 0);
	if (interpolated.data[2] != 255 || interpolated.data[8] != 255 || interpolated.data[33] != 255)
		return 22;
	texture.info.atype = Media::AT_ALPHA;
	texture.data[3] = 128;
	for (UIntOS i = 0; i < 3; i++)
		uv[i] = Math::Coord2DDbl(0.25, 0.75);
	target.FillColor(0xff0000ff);
	Media::Model3DTextureRenderer::DrawTriangle(target, points, uv, texture, false, false, 0);
	if (target.data[0] != 127 || target.data[1] != 0 || target.data[2] != 128 || target.data[3] != 255)
		return 23;
	return 0;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Int32 textureResult = TestTextures();
	if (textureResult != 0)
		return textureResult;
	textureResult = TestTextureRendering();
	if (textureResult != 0)
		return textureResult;
	textureResult = TestEmbeddedTexture();
	if (textureResult != 0)
		return textureResult;
	static const UTF8Char fbx[] =
		"; FBX 7.4.0 project file\n"
		"FBXHeaderExtension:  {\n"
		" FBXHeaderVersion: 1003\n"
		" FBXVersion: 7400\n"
		"}\n"
		"Objects:  {\n"
		" Geometry: 1, \"Geometry::Shape\", \"Mesh\" {\n"
		"  Vertices: *15 { a: 0,0,0,2,0,0,2,2,0,1,1,0,0,2,0 }\n"
		"  PolygonVertexIndex: *5 { a: 0,1,2,3,-5 }\n"
		" }\n"
		" Model: 2, \"Model::First\", \"Mesh\" {\n"
		"  Properties70:  { P: \"Lcl Translation\", \"Lcl Translation\", \"\", \"A\",10,20,30 }\n"
		" }\n"
		" Model: 3, \"Model::Second\", \"Mesh\" {\n"
		"  Properties70:  { P: \"Lcl Translation\", \"Lcl Translation\", \"\", \"A\",-10,0,0 }\n"
		" }\n"
		"}\n"
		"Connections:  {\n"
		" C: \"OO\",1,2\n"
		" C: \"OO\",1,3\n"
		" C: \"OO\",2,0\n"
		" C: \"OO\",3,0\n"
		"}\n";
	IO::StmData::MemoryDataRef fd(fbx, sizeof(fbx) - 1);
	fd.SetFullName(CSTR("test.fbx"));
	Parser::FileParser::FBXParser parser;
	NN<IO::ParsedObject> obj;
	if (!parser.ParseFileHdr(fd, nullptr, IO::ParserType::Model3D, Data::ByteArrayR(fbx, sizeof(fbx) - 1)).SetTo(obj))
		return 1;
	NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(obj);
	Math::Vector3D minPt;
	Math::Vector3D maxPt;
	model->GetBounds(minPt, maxPt);
	Bool ok = model->GetCount() == 6 &&
		minPt.GetX() == -10 && minPt.GetY() == 0 && minPt.GetZ() == 0 &&
		maxPt.GetX() == 12 && maxPt.GetY() == 22 && maxPt.GetZ() == 30;
	Double area = 0;
	for (UIntOS i = 0; i < model->GetCount(); i++)
	{
		NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(i));
		area += Math_Abs((tri->pt2.GetX() - tri->pt1.GetX()) * (tri->pt3.GetY() - tri->pt1.GetY()) -
			(tri->pt2.GetY() - tri->pt1.GetY()) * (tri->pt3.GetX() - tri->pt1.GetX())) * 0.5;
	}
	model.Delete();
	if (!ok || area != 6)
		return 2;
	if (parser.ParseFileHdr(fd, nullptr, IO::ParserType::ImageList, Data::ByteArrayR(fbx, sizeof(fbx) - 1)).SetTo(obj))
	{
		obj.Delete();
		return 3;
	}
	static const UTF8Char bad[] = "; FBX 7.4.0 project file\nObjects: { Geometry:";
	IO::StmData::MemoryDataRef badFd(bad, sizeof(bad) - 1);
	badFd.SetFullName(CSTR("bad.fbx"));
	if (parser.ParseFileHdr(badFd, nullptr, IO::ParserType::Unknown, Data::ByteArrayR(bad, sizeof(bad) - 1)).SetTo(obj))
	{
		obj.Delete();
		return 4;
	}
	static const UInt8 binary[] = {
		0x4b, 0x61, 0x79, 0x64, 0x61, 0x72, 0x61, 0x20, 0x46, 0x42, 0x58, 0x20, 0x42, 0x69, 0x6e, 0x61,
		0x72, 0x79, 0x20, 0x20, 0x00, 0x1a, 0x00, 0xe8, 0x1c, 0x00, 0x00, 0x2c, 0x01, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x07, 0x4f, 0x62, 0x6a, 0x65, 0x63, 0x74, 0x73, 0xea,
		0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x26, 0x00, 0x00, 0x00, 0x08, 0x47, 0x65, 0x6f, 0x6d,
		0x65, 0x74, 0x72, 0x79, 0x4c, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x53, 0x0f, 0x00,
		0x00, 0x00, 0x47, 0x65, 0x6f, 0x6d, 0x65, 0x74, 0x72, 0x79, 0x3a, 0x3a, 0x53, 0x68, 0x61, 0x70,
		0x65, 0x53, 0x04, 0x00, 0x00, 0x00, 0x4d, 0x65, 0x73, 0x68, 0x9e, 0x00, 0x00, 0x00, 0x01, 0x00,
		0x00, 0x00, 0x1f, 0x00, 0x00, 0x00, 0x08, 0x56, 0x65, 0x72, 0x74, 0x69, 0x63, 0x65, 0x73, 0x64,
		0x09, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x12, 0x00, 0x00, 0x00, 0x78, 0x9c, 0x63, 0x60,
		0xc0, 0x07, 0x3e, 0xd8, 0xe3, 0x95, 0x46, 0x92, 0x07, 0x00, 0x3d, 0x56, 0x02, 0x5f, 0xdd, 0x00,
		0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x20, 0x00, 0x00, 0x00, 0x12, 0x50, 0x6f, 0x6c, 0x79, 0x67,
		0x6f, 0x6e, 0x56, 0x65, 0x72, 0x74, 0x65, 0x78, 0x49, 0x6e, 0x64, 0x65, 0x78, 0x69, 0x03, 0x00,
		0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x13, 0x00, 0x00, 0x00, 0x78, 0x9c, 0x63, 0x60, 0x60, 0x60,
		0x60, 0x04, 0xe2, 0xbf, 0xff, 0xff, 0xff, 0x07, 0x00, 0x0a, 0x02, 0x03, 0xfc, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f, 0x01, 0x00, 0x00, 0x03, 0x00,
		0x00, 0x00, 0x23, 0x00, 0x00, 0x00, 0x05, 0x4d, 0x6f, 0x64, 0x65, 0x6c, 0x4c, 0x02, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x53, 0x0c, 0x00, 0x00, 0x00, 0x4d, 0x6f, 0x64, 0x65, 0x6c, 0x3a,
		0x3a, 0x53, 0x68, 0x61, 0x70, 0x65, 0x53, 0x04, 0x00, 0x00, 0x00, 0x4d, 0x65, 0x73, 0x68, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x9f, 0x01, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x0b, 0x43, 0x6f, 0x6e, 0x6e, 0x65, 0x63, 0x74,
		0x69, 0x6f, 0x6e, 0x73, 0x6b, 0x01, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00, 0x19, 0x00, 0x00, 0x00,
		0x01, 0x43, 0x53, 0x02, 0x00, 0x00, 0x00, 0x4f, 0x4f, 0x4c, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x4c, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x92, 0x01, 0x00, 0x00, 0x03,
		0x00, 0x00, 0x00, 0x19, 0x00, 0x00, 0x00, 0x01, 0x43, 0x53, 0x02, 0x00, 0x00, 0x00, 0x4f, 0x4f,
		0x4c, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4c, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
		0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
	};
	IO::StmData::MemoryDataRef binaryFd(binary, sizeof(binary));
	if (!parser.ParseFileHdr(binaryFd, nullptr, IO::ParserType::Unknown, Data::ByteArrayR(binary, sizeof(binary))).SetTo(obj))
		return 5;
	model = NN<Math::Model3D>::ConvertFrom(obj);
	model->GetBounds(minPt, maxPt);
	ok = model->GetCount() == 1 && minPt == Math::Vector3D(0, 0, 0) && maxPt == Math::Vector3D(1, 1, 0);
	model.Delete();
	if (!ok)
		return 6;
	IO::StmData::MemoryDataRef truncatedFd(binary, sizeof(binary) / 2);
	if (parser.ParseFileHdr(truncatedFd, nullptr, IO::ParserType::Unknown, Data::ByteArrayR(binary, sizeof(binary) / 2)).SetTo(obj))
	{
		obj.Delete();
		return 7;
	}
	return 0;
}
