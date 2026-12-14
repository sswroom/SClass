#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Core/Core.h"
#include "IO/StmData/MemoryDataCopy.h"
#include "IO/StmData/MemoryDataRef.h"
#include "IO/VirtualPackageFileFast.h"
#include "Math/Model3D.h"
#include "Media/ImageList.h"
#include "Media/StaticImage.h"
#include "Parser/FileParser/GLTFParser.h"
#include "Parser/ParserList.h"
#include "Text/TextBinEnc/Base64Enc.h"

class TestGLTFImageParser : public IO::FileParser
{
public:
	virtual Int32 GetName() { return *(Int32*)"TGLI"; }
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

class TestGLTFParserList : public Parser::ParserList
{
public:
	TestGLTFParserList() : Parser::ParserList() {}
};

static Int32 TestEmbedded()
{
	UInt8 bytes[84] = {};
	WriteLFloat(&bytes[20], 1.0f);
	WriteLFloat(&bytes[32], 1.0f);
	WriteLFloat(&bytes[44], 1.0f);
	WriteLFloat(&bytes[56], 1.0f);
	WriteLFloat(&bytes[60], 1.0f);
	WriteLFloat(&bytes[64], 1.0f);
	WriteLFloat(&bytes[72], 1.0f);
	WriteLFloat(&bytes[76], 1.0f);
	bytes[80] = 'T'; bytes[81] = 'E'; bytes[82] = 'S'; bytes[83] = 'T';
	TestGLTFParserList parsers;
	NN<TestGLTFImageParser> imageParser;
	NEW_CLASSNN(imageParser, TestGLTFImageParser());
	parsers.AddFileParser(imageParser);
	Parser::FileParser::GLTFParser parser;
	parser.SetParserList(parsers);
	for (UIntOS i = 0; i < 3; i++)
	{
		Text::StringBuilderUTF8 json;
		json.AppendC(UTF8STRC("{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":84,\"uri\":\"data:application/octet-stream;base64,"));
		Text::TextBinEnc::Base64Enc b64;
		b64.EncodeBin(json, bytes, sizeof(bytes));
		json.AppendC(UTF8STRC("\"}],\"bufferViews\":[{\"buffer\":0,\"byteLength\":80,\"byteStride\":20},{\"buffer\":0,\"byteOffset\":80,\"byteLength\":4}],"
			"\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":4,\"type\":\"VEC3\"},"
			"{\"bufferView\":0,\"byteOffset\":12,\"componentType\":5126,\"count\":4,\"type\":\"VEC2\"}],"));
		if (i == 0)
			json.AppendC(UTF8STRC("\"images\":[{\"uri\":\"data:image/jpeg;base64,VEVTVA==\"}],"));
		else
			json.AppendC(UTF8STRC("\"images\":[{\"bufferView\":1,\"mimeType\":\"image/jpeg\"}],"));
		json.AppendC(UTF8STRC("\"textures\":[{\"source\":0}],\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":0}}}],"
			"\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"TEXCOORD_0\":1},\"mode\":"));
		if (i == 2)
			json.AppendC(UTF8STRC("6"));
		else
			json.AppendC(UTF8STRC("5"));
		json.AppendC(UTF8STRC(",\"material\":0}]}],\"nodes\":[{\"mesh\":0}],\"scenes\":[{\"nodes\":[0]}]}"));
		IO::StmData::MemoryDataRef fd(json.v, json.leng);
		fd.SetFullName(CSTR("embedded.gltf"));
		NN<IO::ParsedObject> obj;
		if (!parser.ParseFileHdr(fd, nullptr, IO::ParserType::Model3D, Data::ByteArrayR(json.v, json.leng)).SetTo(obj)) return 10;
		NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(obj);
		NN<Math::Model3D::Texture> texture;
		Bool ok = model->GetCount() == 2 && model->GetTexture(0).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::Loaded;
		if (model->GetCount() == 2)
		{
			NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(1));
			ok = ok && tri->pt1 == (i == 2 ? Math::Vector3D(0, 0, 0) : Math::Vector3D(0, 0, 1)) &&
				tri->pt2 == (i == 2 ? Math::Vector3D(0, 0, 1) : Math::Vector3D(1, 0, 0)) && tri->pt3 == Math::Vector3D(1, 0, 1);
		}
		model.Delete();
		if (!ok) return 11;
		if (i == 0)
		{
			json.ReplaceStr(UTF8STRC("\"byteLength\":80"), UTF8STRC("\"byteLength\":12"));
			IO::StmData::MemoryDataRef badFd(json.v, json.leng);
			badFd.SetFullName(CSTR("short.gltf"));
			if (parser.ParseFileHdr(badFd, nullptr, IO::ParserType::Model3D, Data::ByteArrayR(json.v, json.leng)).SetTo(obj))
			{
				obj.Delete();
				return 12;
			}
		}
	}
	return 0;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Int32 embeddedResult = TestEmbedded();
	if (embeddedResult != 0) return embeddedResult;
	static const UTF8Char gltf[] =
		"{\"asset\":{\"version\":\"2.0\"},"
		"\"buffers\":[{\"uri\":\"mesh.bin\",\"byteLength\":63}],"
		"\"bufferViews\":[{\"buffer\":0,\"byteLength\":60,\"byteStride\":20},{\"buffer\":0,\"byteOffset\":60,\"byteLength\":3}],"
		"\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
		"{\"bufferView\":0,\"byteOffset\":12,\"componentType\":5126,\"count\":3,\"type\":\"VEC2\"},"
		"{\"bufferView\":1,\"componentType\":5121,\"count\":3,\"type\":\"SCALAR\"}],"
		"\"images\":[{\"uri\":\"image%20one.jpg\"}],\"textures\":[{\"source\":0}],"
		"\"materials\":[{\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":0}}}],"
		"\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"TEXCOORD_0\":1},\"indices\":2,\"material\":0}]}],"
		"\"nodes\":[{\"translation\":[10,20,30],\"children\":[1,2]},"
		"{\"mesh\":0,\"scale\":[2,1,1]},{\"mesh\":0,\"translation\":[0,0,5]}],"
		"\"scenes\":[{\"nodes\":[0]}],\"scene\":0}";
	UInt8 bytes[63] = {};
	WriteLFloat(&bytes[20], 1.0f);
	WriteLFloat(&bytes[32], 1.0f);
	WriteLFloat(&bytes[44], 1.0f);
	WriteLFloat(&bytes[56], 1.0f);
	bytes[60] = 0; bytes[61] = 1; bytes[62] = 2;
	IO::StmData::MemoryDataCopy bin(bytes, sizeof(bytes));
	static const UInt8 imageData[] = {'T', 'E', 'S', 'T'};
	IO::StmData::MemoryDataCopy image(imageData, sizeof(imageData));
	IO::VirtualPackageFileFast pkg(CSTR("test"));
	pkg.AddData(bin, 0, sizeof(bytes), IO::PackFileItem::HeaderType::No, CSTR("mesh.bin"), nullptr, nullptr, nullptr, 0);
	pkg.AddData(image, 0, sizeof(imageData), IO::PackFileItem::HeaderType::No, CSTR("image one.jpg"), nullptr, nullptr, nullptr, 0);
	IO::StmData::MemoryDataRef fd(gltf, sizeof(gltf) - 1);
	fd.SetFullName(CSTR("model.gltf"));
	TestGLTFParserList parsers;
	NN<TestGLTFImageParser> imageParser;
	NEW_CLASSNN(imageParser, TestGLTFImageParser());
	parsers.AddFileParser(imageParser);
	Parser::FileParser::GLTFParser parser;
	parser.SetParserList(parsers);
	NN<IO::ParsedObject> obj;
	if (!parser.ParseFileHdr(fd, pkg, IO::ParserType::Model3D, Data::ByteArrayR(gltf, sizeof(gltf) - 1)).SetTo(obj)) return 1;
	NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(obj);
	Math::Vector3D minPt, maxPt;
	model->GetBounds(minPt, maxPt);
	NN<Math::Model3D::Texture> texture;
	Bool ok = model->GetCount() == 2 && model->GetTextureCount() == 1 &&
		model->GetTexture(0).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::Loaded &&
		minPt == Math::Vector3D(10, -35, 20) && maxPt == Math::Vector3D(12, -30, 21);
	if (model->GetCount() == 2)
	{
		NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(0));
		ok = ok && tri->elementId == 1 && tri->texture.textureIndex == 0 && tri->texture.hasUV &&
			tri->pt2 == Math::Vector3D(12, -30, 20) &&
			tri->texture.uv[1].x == 1 && tri->texture.uv[2].y == 0;
	}
	model.Delete();
	if (!ok) return 2;
	bytes[62] = 3;
	IO::StmData::MemoryDataCopy badBin(bytes, sizeof(bytes));
	IO::VirtualPackageFileFast badPkg(CSTR("test"));
	badPkg.AddData(badBin, 0, sizeof(bytes), IO::PackFileItem::HeaderType::No, CSTR("mesh.bin"), nullptr, nullptr, nullptr, 0);
	if (parser.ParseFileHdr(fd, badPkg, IO::ParserType::Model3D, Data::ByteArrayR(gltf, sizeof(gltf) - 1)).SetTo(obj))
	{
		obj.Delete();
		return 3;
	}
	Text::StringBuilderUTF8 cycle;
	cycle.AppendC(gltf, sizeof(gltf) - 1);
	cycle.ReplaceStr(UTF8STRC("\"children\":[1,2]"), UTF8STRC("\"children\":[0]"));
	IO::StmData::MemoryDataRef cycleFd(cycle.v, cycle.leng);
	cycleFd.SetFullName(CSTR("cycle.gltf"));
	if (parser.ParseFileHdr(cycleFd, pkg, IO::ParserType::Model3D, Data::ByteArrayR(cycle.v, cycle.leng)).SetTo(obj))
	{
		obj.Delete();
		return 4;
	}
	return 0;
}
