#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Data/ArrayListNative.hpp"
#include "Data/ByteBuffer.h"
#include "IO/StmData/MemoryDataRef.h"
#include "Math/Math_C.h"
#include "Math/Model3D.h"
#include "Media/ImageList.h"
#include "Parser/FileParser/OSGBParser.h"
#include "Parser/ParserList.h"

namespace
{
	struct OSGBArray
	{
		UInt32 id;
		UInt32 type;
		UInt32 count;
		UIntOS offset;
	};

	struct OSGBPrimitive
	{
		UInt32 mode;
		UIntOS start;
		UIntOS count;
	};

	class OSGBReader
	{
	private:
		Data::ByteArrayR data;
		UIntOS pos;
		NN<Math::Model3D> model;
		Optional<Parser::ParserList> parsers;
		Data::ArrayListNative<UInt32> objectIds;
		Data::ArrayListNative<UInt32> stateSetIds;
		Data::ArrayListNative<UIntOS> stateSetTextures;
		OSGBArray arrays[4096];
		UIntOS arrayCount;
		UInt32 nextElement;
		Bool externalLOD;

		Bool Skip(UIntOS count)
		{
			if (count > data.GetSize() - pos) return false;
			pos += count;
			return true;
		}

		Bool Byte(OutParam<UInt8> value)
		{
			if (pos == data.GetSize()) return false;
			value.Set(data[pos++]);
			return true;
		}

		Bool Flag(OutParam<Bool> value)
		{
			UInt8 v;
			if (!Byte(v) || v > 1) return false;
			value.Set(v != 0);
			return true;
		}

		Bool U32(OutParam<UInt32> value)
		{
			if (data.GetSize() - pos < 4) return false;
			value.Set(ReadLUInt32(&data[pos]));
			pos += 4;
			return true;
		}

		Bool String(OutParam<Text::CStringZ> value)
		{
			UInt32 size;
			if (!U32(size) || size > 4096 || size > data.GetSize() - pos) return false;
			Text::CStringZ result(data.Arr() + pos, size);
			if (!Skip(size)) return false;
			value.Set(result);
			return true;
		}

		Bool Absent()
		{
			Bool present;
			return Flag(present) && !present;
		}

		Bool Object(Text::CStringNZ name)
		{
			Text::CStringZ actual = CSTR("");
			UInt32 id, variance;
			if (!String(actual) || !actual.Equals(name) || !U32(id)) return false;
			for (UIntOS i = 0; i < objectIds.GetCount(); i++)
				if (objectIds.GetItem(i) == id) return false;
			objectIds.Add(id);
			return String(actual) && U32(variance) && variance <= 2 && Absent();
		}

		Bool Material()
		{
			UInt32 value;
			if (!Object(CSTR("osg::Material")) || !Absent() || !Absent() || !U32(value)) return false;
			for (UIntOS i = 0; i < 5; i++)
			{
				Bool present, frontBack;
				if (!Flag(present)) return false;
				if (present && (!Flag(frontBack) || !Skip(i == 4 ? 8 : 32))) return false;
			}
			return true;
		}

		Bool Texture(OutParam<UIntOS> texture)
		{
			UInt32 value, wrapU = 0, wrapV = 0;
			Bool present;
			if (!Object(CSTR("osg::Texture2D")) || !Absent() || !Absent()) return false;
			for (UIntOS i = 0; i < 5; i++)
			{
				if (!Flag(present)) return false;
				if (present)
				{
					if (!U32(value)) return false;
					if (i == 0) wrapU = value;
					if (i == 1) wrapV = value;
				}
			}
			if ((wrapU != 0 && wrapU != 0x2900 && wrapU != 0x2901 && wrapU != 0x812f) ||
				(wrapV != 0 && wrapV != 0x2900 && wrapV != 0x2901 && wrapV != 0x812f)) return false;
			if (!Skip(4)) return false;
			for (UIntOS i = 0; i < 4; i++) if (!Flag(present)) return false;
			if (!Skip(32) || !U32(value) || !U32(value)) return false;
			for (UIntOS i = 0; i < 3; i++)
			{
				if (!Flag(present) || (present && !U32(value))) return false;
			}
			if (!Flag(present) || !U32(value) || !U32(value) || !Skip(4) || !Flag(present) || !present) return false;
			UInt32 id, hint, storage, size;
			Text::CStringZ name = CSTR("");
			if (!U32(id) || !String(name) || !U32(hint) || !U32(storage) || storage != 1 ||
				!U32(size) || size == 0 || size > data.GetSize() - pos) return false;
			IO::StmData::MemoryDataRef imageData(data.SubArray(pos, size));
			imageData.SetFullName(name);
			Optional<Media::RasterImage> image = nullptr;
			Math::Model3D::TextureStatus status = Math::Model3D::TextureStatus::NoParser;
			NN<Parser::ParserList> parserList;
			if (parsers.SetTo(parserList))
			{
				NN<Media::ImageList> images;
				if (Optional<Media::ImageList>::ConvertFrom(parserList->ParseFileType(imageData, IO::ParserType::ImageList)).SetTo(images))
				{
					NN<Media::Image> img;
					if (images->GetImage2(0, nullptr).SetTo(img) && img->GetImageType() == Media::ImageType::Raster)
					{
						image = NN<Media::RasterImage>::ConvertFrom(img);
						images->RemoveImage(0, false);
					}
					images.Delete();
				}
				status = image.NotNull() ? Math::Model3D::TextureStatus::Loaded : Math::Model3D::TextureStatus::DecodeFailed;
			}
			texture.Set(model->AddTexture(name, image, status, wrapU == 0x2901, wrapV == 0x2901));
			Text::CStringZ imageName = CSTR("");
			if (!Skip(size) || !String(imageName) || !U32(value) || !Absent() || !U32(value) || !U32(value)) return false;
			return true;
		}

		Bool StateSet(OutParam<UIntOS> texture)
		{
			Bool present;
			UInt32 count, value, id;
			UIntOS start = pos;
			UIntOS result = INVALID_INDEX;
			Text::CStringZ name = CSTR("");
			if (!String(name) || !name.Equals(CSTR("osg::StateSet")) || !U32(id)) return false;
			for (UIntOS i = 0; i < stateSetIds.GetCount(); i++)
			{
				if (stateSetIds.GetItem(i) == id)
				{
					texture.Set(stateSetTextures.GetItem(i));
					return true;
				}
			}
			pos = start;
			if (!Object(CSTR("osg::StateSet")) || !Flag(present)) return false;
			if (present)
			{
				if (!U32(count) || count > 4096 || !Skip((UIntOS)count * 8)) return false;
			}
			if (!Flag(present)) return false;
			if (present)
			{
				if (!U32(count) || count > 1) return false;
				if (count && (!Material() || !U32(value))) return false;
			}
			if (!Flag(present)) return false;
			if (present)
			{
				if (!U32(count) || count > 4096) return false;
				for (UInt32 i = 0; i < count; i++)
				{
					UInt32 modes;
					if (!U32(modes) || modes > 4096 || !Skip((UIntOS)modes * 8)) return false;
				}
			}
			if (!Flag(present)) return false;
			if (present)
			{
				if (!U32(count) || count > 1) return false;
				for (UInt32 i = 0; i < count; i++)
				{
					UInt32 attrs;
					if (!U32(attrs) || attrs > 1) return false;
						if (attrs && (!Texture(result) || !U32(value))) return false;
				}
			}
			Text::CStringZ binName = CSTR("");
			if (!Absent() || !U32(value) || !U32(value) || !U32(value) || !String(binName) ||
				!Flag(present) || !Absent() || !Absent()) return false;
			stateSetIds.Add(id);
			stateSetTextures.Add(result);
			texture.Set(result);
			return true;
		}

		Bool ReadArray(OutParam<OSGBArray> array)
		{
			UInt32 id, type, count;
			if (!U32(id)) return false;
			for (UIntOS i = 0; i < arrayCount; i++)
			{
				if (arrays[i].id == id)
				{
					array.Set(arrays[i]);
					return true;
				}
			}
			static const UInt8 sizes[32] = {1, 1, 2, 2, 4, 4, 4, 8, 2, 3, 4, 4, 4, 6, 8, 8, 12, 16, 16, 24, 32, 2, 3, 4, 6, 8, 8, 12, 16, 8, 12, 16};
			if (!U32(type) || type >= 32 || !U32(count) || count > 10000000 ||
				(UInt64)count * sizes[type] > data.GetSize() - pos || arrayCount >= 4096) return false;
			OSGBArray result;
			result.id = id;
			result.type = type;
			result.count = count;
			result.offset = pos;
			arrays[arrayCount++] = result;
			if (!Skip((UIntOS)count * sizes[type])) return false;
			array.Set(result);
			return true;
		}

		Bool ArrayData(OutParam<OSGBArray> array, OutParam<Bool> hasArray)
		{
			UInt32 binding, normalize;
			Bool present;
			if (!Flag(present)) return false;
			if (present && !ReadArray(array)) return false;
			if (!Absent() || !U32(binding) || !U32(normalize)) return false;
			if (present && (binding != 4 || normalize != 0)) return false;
			hasArray.Set(present);
			return true;
		}

		Bool Geometry(UInt32 element)
		{
			Bool present;
			UIntOS texture = INVALID_INDEX;
			if (!Object(CSTR("osg::Geometry")) || !Flag(present)) return false;
			if (present && !StateSet(texture)) return false;
			if (!Flag(present) || (present && !Skip(48)) || !Absent() || !Absent()) return false;
			for (UIntOS i = 0; i < 3; i++) if (!Flag(present)) return false;
			for (UIntOS i = 0; i < 4; i++) if (!Absent()) return false;
			UInt32 primitiveCount;
			if (!U32(primitiveCount) || primitiveCount > 4096) return false;
			Data::ArrayListNative<UInt32> indices;
			OSGBPrimitive primitives[4096];
			UIntOS triangleCount = 0;
			for (UInt32 i = 0; i < primitiveCount; i++)
			{
				UInt32 type, mode, count, first;
				if (!U32(type) || !U32(mode) || (mode != 4 && mode != 5 && mode != 6)) return false;
				OSGBPrimitive primitive;
				primitive.mode = mode;
				primitive.start = indices.GetCount();
				if (type == 50)
				{
					if (!U32(first) || !U32(count) || count > 10000000 - indices.GetCount() || (UInt64)first + count > 0x100000000ULL) return false;
					for (UInt32 j = 0; j < count; j++) indices.Add(first + j);
				}
				else if (type >= 52 && type <= 54)
				{
					if (!U32(count) || count > 10000000 - indices.GetCount()) return false;
					UIntOS size = type == 52 ? 1 : type == 53 ? 2 : 4;
					if ((UInt64)count * size > data.GetSize() - pos) return false;
					for (UInt32 j = 0; j < count; j++)
					{
						UInt32 index = size == 1 ? data[pos] : size == 2 ? ReadLUInt16(&data[pos]) : ReadLUInt32(&data[pos]);
						indices.Add(index);
						pos += size;
					}
				}
				else return false;
				if (count < 3 || (mode == 4 && count % 3 != 0)) return false;
				triangleCount += mode == 4 ? count / 3 : count - 2;
				if ((UInt64)model->GetCount() + triangleCount > 10000000) return false;
				primitive.count = count;
				primitives[i] = primitive;
			}
			OSGBArray vertex = {}, uv = {}, ignored = {};
			Bool hasVertex = false, hasUV = false, hasArray;
			for (UIntOS i = 0; i < 5; i++)
			{
				if (!Flag(present)) return false;
				if (present)
				{
					OSGBArray array = {};
					if (!ArrayData(array, hasArray)) return false;
					if (i == 0) { vertex = array; hasVertex = hasArray; }
				}
			}
			for (UIntOS i = 0; i < 2; i++)
			{
				if (!Flag(present)) return false;
				if (present)
				{
					UInt32 count;
					if (!U32(count) || count > 4096) return false;
					for (UInt32 j = 0; j < count; j++)
					{
						if (!ArrayData(ignored, hasArray)) return false;
						if (i == 0 && j == 0) { uv = ignored; hasUV = hasArray; }
						else if (i == 0 && hasArray) return false;
					}
				}
			}
			if (!Flag(present) || !hasVertex || (vertex.type != 16 && vertex.type != 19) ||
				(hasUV && (uv.type != 15 && uv.type != 18)) || (texture != INVALID_INDEX && !hasUV)) return false;
			for (UIntOS i = 0; i < primitiveCount; i++)
			{
				OSGBPrimitive primitive = primitives[i];
				for (UIntOS j = 0; j < (primitive.mode == 4 ? primitive.count / 3 : primitive.count - 2); j++)
				{
					UIntOS k[3];
					if (primitive.mode == 4) { k[0] = j * 3; k[1] = j * 3 + 1; k[2] = j * 3 + 2; }
					else if (primitive.mode == 5) { k[0] = j + (j & 1); k[1] = j + 1 - (j & 1); k[2] = j + 2; }
					else { k[0] = 0; k[1] = j + 1; k[2] = j + 2; }
					Math::Vector3D points[3];
					Math::Model3D::TriangleTexture tex;
					for (UIntOS n = 0; n < 3; n++) tex.uv[n] = Math::Coord2DDbl(0, 0);
					tex.textureIndex = texture;
					tex.hasUV = hasUV;
					for (UIntOS n = 0; n < 3; n++)
					{
						UInt32 index = indices.GetItem(primitive.start + k[n]);
						if (index >= vertex.count || (hasUV && index >= uv.count)) return false;
						UIntOS off = vertex.offset + (UIntOS)index * (vertex.type == 16 ? 12 : 24);
						Double x = vertex.type == 16 ? ReadLFloat(&data[off]) : ReadLDouble(&data[off]);
						Double y = vertex.type == 16 ? ReadLFloat(&data[off + 4]) : ReadLDouble(&data[off + 8]);
						Double z = vertex.type == 16 ? ReadLFloat(&data[off + 8]) : ReadLDouble(&data[off + 16]);
						if (Math::IsNAN(x) || Math::IsNAN(y) || Math::IsNAN(z) || Math::IsInfinity(x) || Math::IsInfinity(y) || Math::IsInfinity(z)) return false;
						points[n] = Math::Vector3D(x, y, z);
						if (hasUV)
						{
							off = uv.offset + (UIntOS)index * (uv.type == 15 ? 8 : 16);
							Double u = uv.type == 15 ? ReadLFloat(&data[off]) : ReadLDouble(&data[off]);
							Double v = uv.type == 15 ? ReadLFloat(&data[off + 4]) : ReadLDouble(&data[off + 8]);
							if (Math::IsNAN(u) || Math::IsNAN(v) || Math::IsInfinity(u) || Math::IsInfinity(v)) return false;
							tex.uv[n] = Math::Coord2DDbl(u, v);
						}
					}
					model->AddTriangle(points[0], points[1], points[2], element, tex);
				}
			}
			return true;
		}

		Bool NodeFields()
		{
			Bool present;
			UInt32 value;
			if (!Flag(present) || (present && !Skip(32))) return false;
			for (UIntOS i = 0; i < 4; i++) if (!Absent()) return false;
			return Flag(present) && U32(value) && Absent();
		}

		Bool PagedLOD()
		{
			UInt32 value, count;
			Bool present;
			Text::CStringZ text = CSTR("");
			if (!U32(value) || value > 2 || !Flag(present) || (present && !Skip(32)) ||
				!U32(value) || value > 1 || !Flag(present)) return false;
			if (present)
			{
				if (!U32(count) || count > 4096 || !Skip((UIntOS)count * 8)) return false;
			}
			if (!Flag(present)) return false;
			if (present)
			{
				if (!Flag(present) || (present && !String(text))) return false;
			}
			if (!U32(value) || !Flag(present) || !Flag(present)) return false;
			if (present)
			{
				if (!U32(count) || count > 4096) return false;
				for (UInt32 i = 0; i < count; i++)
				{
					if (!String(text)) return false;
					if (text.leng) externalLOD = true;
				}
				if (!U32(count) || count > 4096 || !Skip((UIntOS)count * 8)) return false;
			}
			return true;
		}

		Bool Node(UIntOS depth)
		{
			if (depth >= 64) return false;
			UIntOS start = pos;
			Text::CStringZ name = CSTR("");
			if (!String(name)) return false;
			pos = start;
			Bool geode = name.Equals(CSTR("osg::Geode"));
			Bool group = name.Equals(CSTR("osg::Group"));
			Bool lod = name.Equals(CSTR("osg::PagedLOD"));
			if ((!geode && !group && !lod) || !Object(name) || !NodeFields()) return false;
			if (lod && !PagedLOD()) return false;
			Bool present;
			UInt32 count;
			if (!Flag(present) || !present || !U32(count) || count > 4096) return false;
			if (lod && count != 1) return false;
			for (UInt32 i = 0; i < count; i++)
			{
				if (geode)
				{
					if (nextElement == (UInt32)-1 || !Geometry(nextElement++)) return false;
				}
				else if (!Node(depth + 1)) return false;
			}
			return true;
		}

	public:
		OSGBReader(Data::ByteArrayR data, NN<Math::Model3D> model, Optional<Parser::ParserList> parsers) :
			data(data), pos(25), model(model), parsers(parsers), arrayCount(0), nextElement(0), externalLOD(false) {}

		Bool Parse()
		{
			return Node(0) && pos == data.GetSize() && model->GetCount() != 0;
		}

		Bool HasExternalLOD() const
		{
			return externalLOD;
		}
	};
}

Parser::FileParser::OSGBParser::OSGBParser()
{
	this->parsers = nullptr;
}

Parser::FileParser::OSGBParser::~OSGBParser()
{
}

Int32 Parser::FileParser::OSGBParser::GetName()
{
	return (Int32)0x4247534f;
}

void Parser::FileParser::OSGBParser::SetParserList(Optional<Parser::ParserList> parsers)
{
	this->parsers = parsers;
}

void Parser::FileParser::OSGBParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::Model3D)
		selector->AddFilter(CSTR("*.osgb"), CSTR("OpenSceneGraph Binary Model"));
}

IO::ParserType Parser::FileParser::OSGBParser::GetParserType()
{
	return IO::ParserType::Model3D;
}

Optional<IO::ParsedObject> Parser::FileParser::OSGBParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	if (targetType != IO::ParserType::Unknown && targetType != IO::ParserType::Model3D) return nullptr;
	if (fd->GetDataSize() < 25 || hdr.GetSize() < 25 ||
		ReadLUInt32(&hdr[0]) != 0x6c910ea1 || ReadLUInt32(&hdr[4]) != 0x1afb4545) return nullptr;
	if (fd->GetDataSize() > 536870912 ||
		ReadLUInt32(&hdr[8]) != 1 || ReadLUInt32(&hdr[12]) != 80 || ReadLUInt32(&hdr[16]) != 0 ||
		ReadLUInt32(&hdr[20]) != 1 || hdr[24] != '0')
	{
		printf("OSGBParser: unsupported OSGB header: %s\n", fd->GetFullName()->v.Ptr());
		return nullptr;
	}
	Data::ByteBuffer data((UIntOS)fd->GetDataSize());
	if (fd->GetRealData(0, data.GetSize(), data) != data.GetSize())
	{
		printf("OSGBParser: could not read OSGB file: %s\n", fd->GetFullName()->v.Ptr());
		return nullptr;
	}
	NN<Math::Model3D> model;
	NEW_CLASSNN(model, Math::Model3D(fd->GetFullName()));
	OSGBReader reader(data.AsByteArray(), model, this->parsers);
	if (!reader.Parse())
	{
		printf("OSGBParser: invalid or unsupported OSGB scene: %s\n", fd->GetFullName()->v.Ptr());
		model.Delete();
		return nullptr;
	}
	if (reader.HasExternalLOD())
		printf("OSGBParser: external PagedLOD detail not loaded: %s\n", fd->GetFullName()->v.Ptr());
	return model;
}
