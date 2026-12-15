#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Core/Core.h"
#include "IO/StmData/MemoryDataRef.h"
#include "Math/Model3D.h"
#include "Media/ImageList.h"
#include "Media/StaticImage.h"
#include "Parser/FileParser/OSGBParser.h"
#include "Parser/ParserList.h"

class OSGBTestWriter
{
public:
	UInt8 bytes[2048];
	UIntOS size;
	UIntOS indexOffset;
	UIntOS lodCountOffset;
	UIntOS rangeCountOffset;
	UIntOS drawableCountOffset;
	UIntOS geometryStart;
	UIntOS stateStart;
	UIntOS stateEnd;
	UIntOS vertexIdOffset;
	UIntOS uvIdOffset;
	UIntOS secondStateIdOffset;

	OSGBTestWriter() : size(0), indexOffset(0), lodCountOffset(0), rangeCountOffset(0),
		drawableCountOffset(0), geometryStart(0), stateStart(0), stateEnd(0),
		vertexIdOffset(0), uvIdOffset(0), secondStateIdOffset(0) {}
	void Byte(UInt8 v) { bytes[size++] = v; }
	void U32(UInt32 v) { WriteLUInt32(&bytes[size], v); size += 4; }
	void Float(Single v) { WriteLFloat(&bytes[size], v); size += 4; }
	void String(Text::CStringNN s)
	{
		U32((UInt32)s.leng);
		MemCopyNO(&bytes[size], s.v.Ptr(), s.leng);
		size += s.leng;
	}
	void Object(Text::CStringNN s, UInt32 id)
	{
		String(s); U32(id); String(CSTR("")); U32(2); Byte(0);
	}
	void NodeFields()
	{
		for (UIntOS i = 0; i < 5; i++) Byte(0);
		Byte(1); U32(0xffffffff); Byte(0);
	}
	void Build(UInt32 mode, Bool textured, UInt32 type = 54, UInt32 wrapper = 0)
	{
		U32(0x6c910ea1); U32(0x1afb4545); U32(1); U32(80); U32(0); U32(1); Byte('0');
		if (wrapper == 2)
		{
			Object(CSTR("osg::Group"), 1); NodeFields(); Byte(1); U32(1);
		}
		if (wrapper != 0)
		{
			Object(CSTR("osg::PagedLOD"), wrapper == 2 ? 2 : 1);
			NodeFields();
			U32(1); Byte(1); for (UIntOS i = 0; i < 8; i++) U32(0);
			U32(1); Byte(1); rangeCountOffset = size; U32(2);
			Float(0); Float(10); Float(10); Float(100);
			Byte(1); Byte(1); String(CSTR("tiles/"));
			U32(0); Byte(0); Byte(1); U32(2);
			String(CSTR("")); String(CSTR("next.osgb"));
			U32(2); Float(0); Float(1); Float(0); Float(1);
			Byte(1); lodCountOffset = size; U32(1);
		}
		Object(CSTR("osg::Geode"), 1 + wrapper);
		NodeFields(); Byte(1); drawableCountOffset = size; U32(1);
		geometryStart = size;
		Object(CSTR("osg::Geometry"), 2 + wrapper);
		Byte(textured ? 1 : 0);
		if (textured)
		{
			stateStart = size;
			Object(CSTR("osg::StateSet"), 3 + wrapper);
			Byte(0); Byte(1); U32(1);
			Object(CSTR("osg::Material"), 4 + wrapper);
			Byte(0); Byte(0); U32(0x1603);
			for (UIntOS i = 0; i < 5; i++) Byte(0);
			U32(0); Byte(0); Byte(1); U32(1); U32(1);
			Object(CSTR("osg::Texture2D"), 5 + wrapper);
			Byte(0); Byte(0);
			for (UIntOS i = 0; i < 5; i++) { Byte(1); U32(i < 3 ? 0x2901 : 0x2601); }
			Float(1);
			Byte(1); Byte(1); Byte(0); Byte(1);
			for (UIntOS i = 0; i < 8; i++) U32(0);
			U32(0); U32(0); Byte(0); Byte(0); Byte(0);
			Byte(0); U32(0x203); U32(0x1909); Float(0);
			Byte(1); U32(6 + wrapper); String(CSTR("image.jpg")); U32(0); U32(1); U32(4);
			Byte('T'); Byte('E'); Byte('S'); Byte('T');
			String(CSTR("")); U32(1); Byte(0); U32(0); U32(0);
			U32(0); Byte(0); U32(0); U32(0); U32(0); String(CSTR("")); Byte(1); Byte(0); Byte(0);
			stateEnd = size;
		}
		Byte(0); Byte(0); Byte(0); Byte(1); Byte(1); Byte(0);
		Byte(0); Byte(0); Byte(0); Byte(0);
		U32(1); U32(type); U32(mode);
		indexOffset = size;
		UInt32 count = mode == 4 ? 3 : 4;
		if (type == 50) { U32(0); U32(count); }
		else
		{
			U32(count);
			indexOffset = size;
			for (UInt32 i = 0; i < count; i++)
			{
				if (type == 52) Byte((UInt8)i);
				else if (type == 53) { Byte((UInt8)i); Byte(0); }
				else U32(i);
			}
		}
		Byte(1); Byte(1); vertexIdOffset = size; U32(1); U32(16); U32(4);
		Float(0); Float(0); Float(0);
		Float(1); Float(0); Float(0);
		Float(0); Float(1); Float(0);
		Float(1); Float(1); Float(0);
		Byte(0); U32(4); U32(0);
		Byte(0); Byte(0); Byte(0); Byte(0);
		Byte(textured ? 1 : 0);
		if (textured)
		{
			U32(1); Byte(1); uvIdOffset = size; U32(2); U32(15); U32(4);
			Float(0); Float(0); Float(1); Float(0); Float(0); Float(1); Float(1); Float(1);
			Byte(0); U32(4); U32(0);
		}
		Byte(0); Byte(0);
	}
	void AppendSharedStateGeometry()
	{
		UIntOS oldSize = size;
		UIntOS newStart = size;
		UIntOS headerEnd = stateStart + 4 + 13 + 4;
		MemCopyNO(&bytes[size], &bytes[geometryStart], headerEnd - geometryStart);
		size += headerEnd - geometryStart;
		UIntOS suffixStart = size;
		MemCopyNO(&bytes[size], &bytes[stateEnd], oldSize - stateEnd);
		size += oldSize - stateEnd;
		WriteLUInt32(&bytes[drawableCountOffset], 2);
		WriteLUInt32(&bytes[newStart + 4 + 13], 20);
		WriteLUInt32(&bytes[suffixStart + vertexIdOffset - stateEnd], 3);
		WriteLUInt32(&bytes[suffixStart + uvIdOffset - stateEnd], 4);
		secondStateIdOffset = newStart + stateStart - geometryStart + 4 + 13;
	}
};

class OSGBTestImageParser : public IO::FileParser
{
public:
	virtual Int32 GetName() { return (Int32)0x4947534f; }
	virtual void PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t) {}
	virtual IO::ParserType GetParserType() { return IO::ParserType::ImageList; }
	virtual Optional<IO::ParsedObject> ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
	{
		if (fd->GetDataSize() != 4 || hdr[0] != 'T') return nullptr;
		NN<Media::StaticImage> image;
		NEW_CLASSNN(image, Media::StaticImage(Math::Size2D<UIntOS>(1, 1), 0, 32, Media::PF_B8G8R8A8, 0, Media::ColorProfile(), Media::ColorProfile::YUVT_UNKNOWN, Media::AT_ALPHA_ALL_FF, Media::YCOFST_C_CENTER_LEFT));
		NN<Media::ImageList> images;
		NEW_CLASSNN(images, Media::ImageList(fd->GetFullName()));
		images->AddImage(image, 0);
		return images;
	}
};

class OSGBTestParserList : public Parser::ParserList
{
public:
	OSGBTestParserList() : Parser::ParserList() {}
};

static Optional<Math::Model3D> Parse(NN<Parser::FileParser::OSGBParser> parser, OSGBTestWriter &writer, UIntOS size)
{
	IO::StmData::MemoryDataRef data(writer.bytes, size);
	data.SetFullName(CSTR("test.osgb"));
	return Optional<Math::Model3D>::ConvertFrom(parser->ParseFileHdr(data, nullptr, IO::ParserType::Model3D, Data::ByteArrayR(writer.bytes, size)));
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	OSGBTestParserList parsers;
	NN<OSGBTestImageParser> imageParser;
	NEW_CLASSNN(imageParser, OSGBTestImageParser());
	parsers.AddFileParser(imageParser);
	Parser::FileParser::OSGBParser parser;
	parser.SetParserList(parsers);
	for (UInt32 mode = 4; mode <= 6; mode++)
	{
		OSGBTestWriter writer;
		writer.Build(mode, true);
		NN<Math::Model3D> model;
		if (!Parse(parser, writer, writer.size).SetTo(model)) return 1;
		NN<Math::Model3D::Texture> texture;
		NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(0));
		Bool ok = model->GetCount() == (mode == 4 ? 1 : 2) && model->GetTextureCount() == 1 &&
			model->GetTexture(0).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::Loaded &&
			texture->repeatU && texture->repeatV && tri->pt2 == Math::Vector3D(1, 0, 0) &&
			tri->texture.hasUV && tri->texture.textureIndex == 0 && tri->texture.uv[2] == Math::Coord2DDbl(0, 1);
		if (mode == 5)
		{
			NN<Math::Model3D::Triangle> second = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(1));
			ok = ok && second->pt1 == Math::Vector3D(0, 1, 0) && second->pt2 == Math::Vector3D(1, 0, 0);
		}
		model.Delete();
		if (!ok) return 2;
		if (Parse(parser, writer, writer.size - 1).NotNull()) return 3;
		WriteLUInt32(&writer.bytes[writer.indexOffset], 4);
		if (Parse(parser, writer, writer.size).NotNull()) return 4;
	}
	OSGBTestWriter plain;
	plain.Build(4, false);
	NN<Math::Model3D> model;
	if (!Parse(parser, plain, plain.size).SetTo(model)) return 5;
	Bool ok = model->GetCount() == 1 && model->GetTextureCount() == 0;
	model.Delete();
	if (!ok) return 6;
	for (UInt32 type = 50; type <= 53; type++)
	{
		if (type == 51) continue;
		OSGBTestWriter writer;
		writer.Build(4, false, type);
		if (!Parse(parser, writer, writer.size).SetTo(model)) return 10;
		NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(0));
		ok = model->GetCount() == 1 && tri->pt3 == Math::Vector3D(0, 1, 0) && !tri->texture.hasUV;
		model.Delete();
		if (!ok) return 11;
	}
	OSGBTestWriter textured;
	textured.Build(4, true);
	parser.SetParserList(nullptr);
	if (!Parse(parser, textured, textured.size).SetTo(model)) return 7;
	NN<Math::Model3D::Texture> texture;
	ok = model->GetTexture(0).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::NoParser;
	model.Delete();
	if (!ok) return 8;
	WriteLUInt32(&textured.bytes[12], 79);
	if (Parse(parser, textured, textured.size).NotNull()) return 9;
	parser.SetParserList(parsers);
	for (UInt32 wrapper = 1; wrapper <= 2; wrapper++)
	{
		OSGBTestWriter writer;
		writer.Build(4, true, 54, wrapper);
		if (!Parse(parser, writer, writer.size).SetTo(model)) return 14;
		NN<Math::Model3D::Triangle> tri = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(0));
		ok = model->GetCount() == 1 && tri->elementId == 0 &&
			tri->pt2 == Math::Vector3D(1, 0, 0) && tri->texture.hasUV &&
			model->GetTexture(0).SetTo(texture) && texture->status == Math::Model3D::TextureStatus::Loaded;
		model.Delete();
		if (!ok) return 15;
		if (Parse(parser, writer, writer.size - 1).NotNull()) return 16;
		WriteLUInt32(&writer.bytes[writer.lodCountOffset], 2);
		if (Parse(parser, writer, writer.size).NotNull()) return 17;
		WriteLUInt32(&writer.bytes[writer.lodCountOffset], 0);
		if (Parse(parser, writer, writer.size).NotNull()) return 18;
		WriteLUInt32(&writer.bytes[writer.lodCountOffset], 1);
		WriteLUInt32(&writer.bytes[writer.rangeCountOffset], 0xffffffff);
		if (Parse(parser, writer, writer.size).NotNull()) return 19;
	}
	OSGBTestWriter shared;
	shared.Build(4, true);
	shared.AppendSharedStateGeometry();
	if (!Parse(parser, shared, shared.size).SetTo(model)) return 20;
	if (model->GetCount() != 2)
	{
		model.Delete();
		return 21;
	}
	NN<Math::Model3D::Triangle> first = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(0));
	NN<Math::Model3D::Triangle> second = NN<Math::Model3D::Triangle>::ConvertFrom(model->GetItemNoCheck(1));
	ok = model->GetTextureCount() == 1 &&
		first->texture.textureIndex == 0 && second->texture.textureIndex == 0 &&
		second->elementId == 1 && second->texture.hasUV &&
		second->texture.uv[2] == Math::Coord2DDbl(0, 1);
	model.Delete();
	if (!ok) return 21;
	WriteLUInt32(&shared.bytes[shared.secondStateIdOffset], 2);
	if (Parse(parser, shared, shared.size).NotNull()) return 22;
	WriteLUInt32(&shared.bytes[shared.secondStateIdOffset], 999);
	if (Parse(parser, shared, shared.size).NotNull()) return 23;
	NN<Parser::FileParser::OSGBParser> registered;
	NEW_CLASSNN(registered, Parser::FileParser::OSGBParser());
	parsers.AddFileParser(registered);
	IO::StmData::MemoryDataRef data(plain.bytes, plain.size);
	data.SetFullName(CSTR("test.osgb"));
	NN<IO::ParsedObject> parsed;
	if (!parsers.ParseFile(data, nullptr, IO::ParserType::Model3D).SetTo(parsed)) return 12;
	ok = NN<Math::Model3D>::ConvertFrom(parsed)->GetCount() == 1;
	parsed.Delete();
	if (!ok) return 13;
	return 0;
}
