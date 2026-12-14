#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Core/Core.h"
#include "Data/ByteBuffer.h"
#include "IO/StmData/MemoryDataCopy.h"
#include "IO/StmData/MemoryDataRef.h"
#include "IO/VirtualPackageFileFast.h"
#include "Math/Model3D.h"
#include "Media/ImageList.h"
#include "Media/StaticImage.h"
#include "Parser/FileParser/GLTFParser.h"
#include "Parser/FileParser/B3DMParser.h"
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

static Int32 TestB3DM()
{
	static const UTF8Char json[] =
		"{\"asset\":{\"version\":\"2.0\"},\"buffers\":[{\"byteLength\":65}],"
		"\"extensionsRequired\":[\"KHR_materials_unlit\"],\"extensionsUsed\":[\"KHR_materials_unlit\"],"
		"\"bufferViews\":[{\"buffer\":0,\"byteLength\":60,\"byteStride\":20},{\"buffer\":0,\"byteOffset\":60,\"byteLength\":4}],"
		"\"accessors\":[{\"bufferView\":0,\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},"
		"{\"bufferView\":0,\"byteOffset\":12,\"componentType\":5126,\"count\":3,\"type\":\"VEC2\"}],"
		"\"images\":[{\"bufferView\":1,\"mimeType\":\"image/png\"}],\"textures\":[{\"source\":0}],"
		"\"materials\":[{\"extensions\":{\"KHR_materials_unlit\":{}},\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":0}}}],"
		"\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":0,\"TEXCOORD_0\":1},\"material\":0}]}],"
		"\"nodes\":[{\"mesh\":0}],\"scenes\":[{\"nodes\":[0]}]}";
	UIntOS jsonLength = (sizeof(json) - 1 + 3) & ~(UIntOS)3;
	UIntOS glbLength = 28 + jsonLength + 68;
	Data::ByteBuffer tile(60 + glbLength);
	tile.Fill(0);
	WriteLUInt32(&tile[0], 0x6d643362);
	WriteLUInt32(&tile[4], 1);
	WriteLUInt32(&tile[8], (UInt32)tile.GetSize());
	WriteLUInt32(&tile[12], 20);
	WriteLUInt32(&tile[16], 4);
	WriteLUInt32(&tile[20], 4);
	WriteLUInt32(&tile[24], 4);
	MemCopyNO(&tile[28], "{\"BATCH_LENGTH\":0}   ", 20);
	MemCopyNO(&tile[52], "{}  ", 4);
	Data::ByteArray glb = tile.SubArray(60);
	WriteLUInt32(&glb[0], 0x46546c67);
	WriteLUInt32(&glb[4], 2);
	WriteLUInt32(&glb[8], (UInt32)glbLength);
	WriteLUInt32(&glb[12], (UInt32)jsonLength);
	WriteLUInt32(&glb[16], 0x4e4f534a);
	glb.FillPart(20, jsonLength, ' ');
	MemCopyNO(&glb[20], json, sizeof(json) - 1);
	UIntOS binHeader = 20 + jsonLength;
	WriteLUInt32(&glb[binHeader], 68);
	WriteLUInt32(&glb[binHeader + 4], 0x004e4942);
	Data::ByteArray bytes = glb.SubArray(binHeader + 8);
	WriteLFloat(&bytes[20], 1.0f);
	WriteLFloat(&bytes[32], 1.0f);
	WriteLFloat(&bytes[44], 1.0f);
	WriteLFloat(&bytes[56], 1.0f);
	MemCopyNO(&bytes[60], "TEST", 4);
	IO::StmData::MemoryDataRef fd(tile.AsByteArray());
	fd.SetFullName(CSTR("model.b3dm"));
	TestGLTFParserList parsers;
	NN<TestGLTFImageParser> imageParser;
	NEW_CLASSNN(imageParser, TestGLTFImageParser());
	parsers.AddFileParser(imageParser);
	Parser::FileParser::B3DMParser parser;
	parser.SetParserList(parsers);
	for (UIntOS i = 0; i < 4; i++)
	{
		NN<IO::ParsedObject> obj;
		Optional<IO::ParsedObject> result;
		if (i == 2)
		{
			IO::StmData::MemoryDataRef glbFd(glb);
			glbFd.SetFullName(CSTR("model.glb"));
			Parser::FileParser::GLTFParser gltfParser;
			gltfParser.SetParserList(parsers);
			result = gltfParser.ParseFileHdr(glbFd, nullptr, IO::ParserType::Model3D, glb);
		}
		else if (i == 3)
		{
			Data::ByteBuffer plain(28 + glbLength);
			plain.Fill(0);
			WriteLUInt32(&plain[0], 0x6d643362);
			WriteLUInt32(&plain[4], 1);
			WriteLUInt32(&plain[8], (UInt32)plain.GetSize());
			plain.CopyFrom(28, glb);
			IO::StmData::MemoryDataRef plainFd(plain.AsByteArray());
			plainFd.SetFullName(CSTR("plain.b3dm"));
			result = parser.ParseFileHdr(plainFd, nullptr, IO::ParserType::Model3D, plain.AsByteArray());
		}
		else
		{
			result = parser.ParseFileHdr(fd, nullptr, i == 0 ? IO::ParserType::Model3D : IO::ParserType::Unknown, tile.AsByteArray());
		}
		if (!result.SetTo(obj)) return 20;
		if (obj->GetParserType() != IO::ParserType::Model3D)
		{
			obj.Delete();
			return 21;
		}
		NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(obj);
		Math::Vector3D minPt, maxPt;
		model->GetBounds(minPt, maxPt);
		NN<Math::Model3D::Texture> texture;
		Bool ok = model->GetCount() == 1 && minPt == Math::Vector3D(0, 0, 0) && maxPt == Math::Vector3D(1, 0, 1) &&
			model->GetTexture(0).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::Loaded;
		model.Delete();
		if (!ok) return 22;
	}
	NN<IO::ParsedObject> obj;
	if (!parser.ParseFileHdr(fd, nullptr, IO::ParserType::PackageFile, tile.AsByteArray()).SetTo(obj)) return 23;
	NN<IO::PackageFile> package = NN<IO::PackageFile>::ConvertFrom(obj);
	NN<IO::StreamData> extracted;
	Bool ok = package->GetCount() == 1 && package->GetItemStmDataPathNew(CSTR("model.b3dm.glb")).SetTo(extracted);
	if (ok)
	{
		Data::ByteBuffer copy(glbLength);
		ok = extracted->GetDataSize() == glbLength && extracted->GetRealData(0, glbLength, copy) == glbLength;
		for (UIntOS i = 0; ok && i < glbLength; i++)
			if (copy[i] != glb[i]) ok = false;
		extracted.Delete();
	}
	package.Delete();
	if (!ok) return 24;
	for (UIntOS i = 0; i < 10; i++)
	{
		Data::ByteBuffer bad(tile.GetSize());
		bad.CopyFrom(tile.AsByteArray());
		if (i == 0) WriteLUInt32(&bad[12], 0xffffffff);
		else if (i == 1) WriteLUInt32(&bad[24], (UInt32)tile.GetSize());
		else if (i == 2) WriteLUInt32(&bad[68], (UInt32)glbLength - 4);
		else if (i == 3) WriteLUInt32(&bad[72], (UInt32)glbLength);
		else if (i == 4) WriteLUInt32(&bad[60 + binHeader], 72);
		else if (i == 5) WriteLUInt32(&bad[64], 1);
		else if (i == 6) WriteLUInt32(&bad[60 + binHeader + 4], 0x4e4f534a);
		else if (i == 7) WriteLUInt32(&bad[4], 2);
		else if (i == 9)
		{
			UIntOS offset = Text::StrIndexOfC(json, sizeof(json) - 1, UTF8STRC("KHR_materials_unlit"));
			MemCopyNO(&bad[80 + offset], "KHR_materials_other", sizeof("KHR_materials_other") - 1);
		}
		IO::StmData::MemoryDataRef badFd(bad.AsByteArray());
		badFd.SetFullName(CSTR("bad.b3dm"));
		if (parser.ParseFileHdr(badFd, nullptr, IO::ParserType::Model3D,
			i == 8 ? bad.SubArray(0, 27) : bad.AsByteArray()).SetTo(obj))
		{
			obj.Delete();
			return 25;
		}
	}
	return 0;
}

static Int32 TestCompressed()
{
	static const UTF8Char draco[] =
		"RFJBQ08CAgEBAAAAAwEBAQAAAQf/AREBAQAC/wAAAAAAAQAJAwAAAgEDCQIAAQIBAQEAAwNVFa0qAwRwgTEQAAAAAP8/"
		"AAAAAAAAAAAAAAAAAAAAAIA/DgUBAQADA60qVRUDUWWBGQEAAAD/AREAAAAA/w8AAAAAAAAAAAAAAACAPww=";
	static const UTF8Char uastc[] =
		"q0tUWCAyMLsNChoKAAAAAAEAAAAEAAAABAAAAAAAAAAAAAAAAQAAAAEAAAACAAAAaAAAACwAAACUAAAAJAAAAAAAAAAAAAAAAAAAAAAAAAC4"
		"AAAAAAAAABYAAAAAAAAAEAAAAAAAAAAsAAAAAAAAAAIAKACmAQIAAwMAAAAAAAAAAAAAAAB/AAAAAAAAAAAA/////x8AAABLVFh3cml0"
		"ZXIAQmFzaXMgVW5pdmVyc2FsIDEuNjAAACi1L/0gEG0AADj3HwDgH3oAAQAFMAI=";
	static const UTF8Char etc1s[] =
		"q0tUWCAyMLsNChoKAAAAAAEAAAAEAAAABAAAAAAAAAAAAAAAAQAAAAEAAAABAAAAaAAAACwAAACUAAAAJAAAALgAAAAAAAAAgQAAAAAAAAA5"
		"AQAAAAAAAAEAAAAAAAAAAAAAAAAAAAAsAAAAAAAAAAIAKACjAQIAAwMAAAAAAAAAAAAAAAA/AAAAAAAAAAAA/////x8AAABLVFh3cml0"
		"ZXIAQmFzaXMgVW5pdmVyc2FsIDEuNjAAAAEAAQApAAAABQAAACsAAAAAAAAAAAAAAAAAAAABAAAAAAAAAAAAAAABwAQAAAAAAAAiApgI"
		"AAAAAABAEggAJgAAAAAAABABwAQAAAAAAAACA6yqqqoCAMFEAAAAAAAA8l8tAJgAAAAAAABACAATAAIAAAAAiAHABAAAAAAAAAIIAAA=";
	Text::TextBinEnc::Base64Enc b64;
	for (UIntOS i = 0; i < 2; i++)
	{
		UIntOS imageLength = i == 0 ? 206 : 314;
		UIntOS binLength = 131 + imageLength;
		Text::StringBuilderUTF8 json;
		json.AppendC(UTF8STRC("{\"asset\":{\"version\":\"2.0\"},\"extensionsRequired\":[\"KHR_draco_mesh_compression\","
			"\"KHR_texture_basisu\",\"KHR_materials_unlit\"],\"buffers\":[{\"byteLength\":"));
		json.AppendUIntOS(binLength);
		json.AppendC(UTF8STRC("}],\"bufferViews\":[{\"buffer\":0,\"byteLength\":131},{\"buffer\":0,\"byteOffset\":131,\"byteLength\":"));
		json.AppendUIntOS(imageLength);
		json.AppendC(UTF8STRC("}],\"accessors\":[{\"componentType\":5123,\"count\":3,\"type\":\"SCALAR\"},"
			"{\"componentType\":5126,\"count\":3,\"type\":\"VEC3\"},{\"componentType\":5126,\"count\":3,\"type\":\"VEC2\"}],"
			"\"images\":[{\"bufferView\":1,\"mimeType\":\"image/ktx2\"}],\"textures\":[{"));
		if (i == 1) json.AppendC(UTF8STRC("\"source\":99,"));
		json.AppendC(UTF8STRC("\"extensions\":{\"KHR_texture_basisu\":{\"source\":0}}}],"
			"\"materials\":[{\"extensions\":{\"KHR_materials_unlit\":{}},\"pbrMetallicRoughness\":{\"baseColorTexture\":{\"index\":0}}}],"
			"\"meshes\":[{\"primitives\":[{\"attributes\":{\"POSITION\":1,\"TEXCOORD_0\":2},\"indices\":0,\"material\":0,"
			"\"extensions\":{\"KHR_draco_mesh_compression\":{\"bufferView\":0,\"attributes\":{\"POSITION\":0,\"TEXCOORD_0\":1}}}}]}],"
			"\"nodes\":[{\"mesh\":0,\"translation\":[2,3,4]}],\"scenes\":[{\"nodes\":[0]}]}"));
		if (i == 1) json.ReplaceStr(UTF8STRC("\"count\":3,\"type\":\"VEC"), UTF8STRC("\"count\":2,\"type\":\"VEC"));
		UIntOS jsonLength = (json.leng + 3) & ~(UIntOS)3;
		UIntOS paddedBinLength = (binLength + 3) & ~(UIntOS)3;
		Data::ByteBuffer tile(56 + jsonLength + paddedBinLength);
		tile.Fill(0);
		WriteLUInt32(&tile[0], 0x6d643362);
		WriteLUInt32(&tile[4], 1);
		WriteLUInt32(&tile[8], (UInt32)tile.GetSize());
		WriteLUInt32(&tile[28], 0x46546c67);
		WriteLUInt32(&tile[32], 2);
		WriteLUInt32(&tile[36], (UInt32)tile.GetSize() - 28);
		WriteLUInt32(&tile[40], (UInt32)jsonLength);
		WriteLUInt32(&tile[44], 0x4e4f534a);
		tile.FillPart(48, jsonLength, ' ');
		MemCopyNO(&tile[48], json.v.Ptr(), json.leng);
		WriteLUInt32(&tile[48 + jsonLength], (UInt32)paddedBinLength);
		WriteLUInt32(&tile[52 + jsonLength], 0x004e4942);
		UIntOS binOffset = 56 + jsonLength;
		if (b64.DecodeBin(Text::CStringNN(draco, sizeof(draco) - 1), tile.Arr() + binOffset) != 131 ||
			b64.DecodeBin(i == 0 ? Text::CStringNN(uastc, sizeof(uastc) - 1) : Text::CStringNN(etc1s, sizeof(etc1s) - 1),
				tile.Arr() + binOffset + 131) != imageLength) return 30;
		Parser::FileParser::B3DMParser parser;
		for (UIntOS j = 0; j < 2; j++)
		{
			if (j == 1) tile[binOffset + (i == 0 ? 0 : 131)] = 0;
			IO::StmData::MemoryDataRef fd(tile.AsByteArray());
			fd.SetFullName(CSTR("compressed.b3dm"));
			NN<IO::ParsedObject> obj;
			if (!parser.ParseFileHdr(fd, nullptr, IO::ParserType::Model3D, tile.AsByteArray()).SetTo(obj))
			{
				if (i == 0 && j == 1) continue;
				return 31;
			}
			if (i == 0 && j == 1)
			{
				obj.Delete();
				return 32;
			}
			NN<Math::Model3D> model = NN<Math::Model3D>::ConvertFrom(obj);
			Math::Vector3D minPt, maxPt;
			model->GetBounds(minPt, maxPt);
			NN<Math::Model3D::Texture> texture;
			Bool ok = model->GetCount() == 1 && minPt == Math::Vector3D(2, -4, 3) && maxPt == Math::Vector3D(3, -4, 4) &&
				model->GetTextureCount() == 1 && model->GetTexture(0).SetTo(texture);
			if (ok && j == 0)
			{
				NN<Media::RasterImage> image;
				ok = texture->status == Math::Model3D::TextureStatus::Loaded && texture->image.SetTo(image) &&
					image->GetImageClass() == Media::RasterImage::ImageClass::StaticImage;
				if (ok)
				{
					NN<Media::StaticImage> staticImage = NN<Media::StaticImage>::ConvertFrom(image);
					ok = image->info.dispSize == Math::Size2D<UIntOS>(4, 4) && image->info.pf == Media::PF_B8G8R8A8;
					for (UIntOS k = 0; ok && k < 16; k++)
						ok = staticImage->data[k * 4] <= 5 && staticImage->data[k * 4 + 1] <= 5 &&
							staticImage->data[k * 4 + 2] >= 250 && staticImage->data[k * 4 + 3] == 255;
				}
				NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(0));
				Math::Vector3D points[3] = {tri->pt1, tri->pt2, tri->pt3};
				ok = ok && tri->texture.textureIndex == 0 && tri->texture.hasUV;
				for (UIntOS k = 0; ok && k < 3; k++)
				{
					Math::Coord2DDbl expected(points[k].GetX() - 2, 4 - points[k].GetZ());
					ok = tri->texture.uv[k] == expected;
				}
			}
			else if (ok)
				ok = texture->status == Math::Model3D::TextureStatus::DecodeFailed && texture->image.IsNull();
			model.Delete();
			if (!ok) return 33;
		}
	}
	return 0;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Int32 compressedResult = TestCompressed();
	if (compressedResult != 0) return compressedResult;
	Int32 b3dmResult = TestB3DM();
	if (b3dmResult != 0) return b3dmResult;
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
