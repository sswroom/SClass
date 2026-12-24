#include "Stdafx.h"
#include "Data/StringMapNN.hpp"
#include "IO/DirectoryPackage.h"
#include "IO/Path.h"
#include "IO/StreamDataStream.h"
#include "Media/ImageList.h"
#include "Parser/FileParser/Model3DPolygon.hpp"
#include "Parser/FileParser/OBJParser.h"
#include "Parser/ParserList.h"
#include "Text/MyStringFloat.h"
#include "Text/UTF8Reader.h"

namespace
{
	static Bool Space(UTF8Char c)
	{
		return c == ' ' || c == '\t' || c == '\r' || c == '\n';
	}

	static Text::CStringNN Token(UnsafeArray<UTF8Char> &text)
	{
		while (Space(*text)) text++;
		UnsafeArray<UTF8Char> start = text;
		while (*text && !Space(*text)) text++;
		Text::CStringNN result = CSTRZP(start, text);
		if (*text) *text++ = 0;
		return result;
	}

	// 0: EOF, 1: record, -1: invalid or excessively long logical line.
	static Int32 ReadRecord(NN<Text::UTF8Reader> reader, NN<Text::StringBuilderUTF8> line)
	{
		line->ClearStr();
		do
		{
			UIntOS start = line->leng;
			if (!reader->ReadLine(line, 1048576 - start)) return start == 0 ? 0 : -1;
			if (line->leng >= 1048576) return -1;
			for (UIntOS i = start; i < line->leng; i++)
			{
				if (line->v[i] == 0) return -1;
				if (line->v[i] == '#')
				{
					line->v[i] = 0;
					line->SetEndPtr(line->v + i);
					break;
				}
			}
			line->Trim();
			if (line->leng == 0 || line->v[line->leng - 1] != '\\') return 1;
			line->v[line->leng - 1] = ' ';
		} while (true);
	}

	static Bool Number(Text::CStringNN text, OutParam<Double> value)
	{
		UIntOS i = 0;
		if (i < text.leng && (text.v[i] == '+' || text.v[i] == '-')) i++;
		UIntOS digits = 0;
		while (i < text.leng && text.v[i] >= '0' && text.v[i] <= '9') { i++; digits++; }
		Bool dot = i < text.leng && text.v[i] == '.';
		if (dot)
		{
			i++;
			while (i < text.leng && text.v[i] >= '0' && text.v[i] <= '9') { i++; digits++; }
		}
		if (digits == 0) return false;
		UIntOS expPos = i;
		if (i < text.leng && (text.v[i] == 'e' || text.v[i] == 'E'))
		{
			i++;
			if (i < text.leng && (text.v[i] == '+' || text.v[i] == '-')) i++;
			UIntOS expDigits = 0, exponent = 0;
			while (i < text.leng && text.v[i] >= '0' && text.v[i] <= '9')
			{
				exponent = exponent * 10 + (UIntOS)(text.v[i++] - '0');
				if (exponent > 10000) return false;
				expDigits++;
			}
			if (expDigits == 0) return false;
		}
		if (i != text.leng) return false;
		Text::StringBuilderUTF8 normalized;
		UIntOS start = text.v[0] == '+' ? 1 : 0;
		normalized.AppendC(text.v + start, expPos - start);
		if (!dot) normalized.AppendC(UTF8STRC(".0"));
		normalized.AppendC(text.v + expPos, text.leng - expPos);
		Double n;
		if (!Text::StrToDouble(normalized.v, n) || Math::IsNAN(n) || Math::IsInfinity(n)) return false;
		value.Set(n);
		return true;
	}

	static Bool Index(Text::CStringNZ text, UIntOS count, OutParam<UIntOS> index)
	{
		UIntOS i = 0, n = 0;
		Bool negative = text.leng > 0 && text.v[0] == '-';
		if (text.leng > 0 && (text.v[0] == '+' || negative)) i++;
		if (i == text.leng) return false;
		while (i < text.leng)
		{
			UTF8Char c = text.v[i++];
			if (c < '0' || c > '9') return false;
			UIntOS digit = (UIntOS)(c - '0');
			if (n > ((UIntOS)-1 - digit) / 10) return false;
			n = n * 10 + digit;
		}
		if (n == 0 || n > count) return false;
		index.Set(negative ? count - n : n - 1);
		return true;
	}

	static Bool RelativePath(Text::CStringNZ base, Text::CStringNN name, NN<Text::StringBuilderUTF8> path)
	{
		path->ClearStr();
		if (name.leng == 0 || name.leng > 4096 || name.v[0] == '/' || name.v[0] == '\\') return false;
		path->Append(base);
		UIntOS start = 0;
		for (UIntOS i = 0; i <= name.leng; i++)
		{
			if (i < name.leng && name.v[i] != '/' && name.v[i] != '\\')
			{
				if (name.v[i] == ':' || name.v[i] == 0) return false;
				continue;
			}
			Text::CStringNZ part = name.SubstringNoZ(start, i - start);
			if (part.Equals(CSTR(".."))) return false;
			if (part.leng && !part.Equals(CSTR(".")))
			{
				path->Append(part);
				if (i < name.leng) path->AppendUTF8Char('/');
			}
			start = i + 1;
		}
		return path->leng > base.leng && path->v[path->leng - 1] != '/';
	}

	struct Material
	{
		Optional<Text::String> path;
		UIntOS texture;
		Bool repeat;
		Bool supported;
		Material() : path(nullptr), texture(INVALID_INDEX), repeat(true), supported(true) {}
		~Material() { OPTSTR_DEL(this->path); }
	};

	class OBJReader
	{
	private:
		NN<Math::Model3D> model;
		Optional<IO::PackageFile> package;
		Optional<Parser::ParserList> parsers;
		Data::StringMapNN<Material> materials;
		Data::ArrayListNative<Double> positions;
		Data::ArrayListNative<Double> uvs;
		UIntOS normalCount;
		UInt32 element;
		Optional<Material> material;

		Optional<IO::StreamData> Open(Text::CStringNN path)
		{
			NN<IO::PackageFile> pkg;
			if (!this->package.SetTo(pkg)) return nullptr;
			return pkg->GetItemStmDataPathNew(path);
		}

		UIntOS Texture(NN<Material> mat)
		{
			NN<Text::String> path;
			if (mat->texture != INVALID_INDEX || !mat->path.SetTo(path)) return mat->texture;
			Optional<Media::RasterImage> image = nullptr;
			Math::Model3D::TextureStatus status;
			NN<Parser::ParserList> parserList;
			if (!mat->supported) status = Math::Model3D::TextureStatus::Unsupported;
			else if (!this->parsers.SetTo(parserList)) status = Math::Model3D::TextureStatus::NoParser;
			else
			{
				NN<IO::StreamData> data;
				if (!this->Open(path->ToCString()).SetTo(data)) status = Math::Model3D::TextureStatus::NotFound;
				else
				{
					NN<Media::ImageList> images;
					if (Optional<Media::ImageList>::ConvertFrom(parserList->ParseFileType(data, IO::ParserType::ImageList)).SetTo(images))
					{
						NN<Media::Image> img;
						if (images->GetImage2(0, nullptr).SetTo(img) && img->GetImageType() == Media::ImageType::Raster)
						{
							image = NN<Media::RasterImage>::ConvertFrom(img);
							images->RemoveImage(0, false);
						}
						images.Delete();
					}
					data.Delete();
					status = image.NotNull() ? Math::Model3D::TextureStatus::Loaded : Math::Model3D::TextureStatus::DecodeFailed;
				}
			}
			mat->texture = this->model->AddTexture(path->ToCString(), image, status, mat->repeat, mat->repeat);
			return mat->texture;
		}

		Bool ReadMaterials(NN<IO::StreamData> data, Text::CStringNN path)
		{
			if (data->GetDataSize() > 16777216) return false;
			UIntOS sep = path.LastIndexOf('/');
			Text::CStringNZ base = sep == INVALID_INDEX ? CSTR("") : path.SubstringNoZ(0, sep + 1);
			IO::StreamDataStream stream(data);
			Text::UTF8Reader reader(stream);
			Text::StringBuilderUTF8 line;
			Optional<Material> current = nullptr;
			Int32 result;
			while ((result = ReadRecord(reader, line)) == 1)
			{
				UnsafeArray<UTF8Char> cursor = line.v;
				Text::CStringNN command = Token(cursor);
				while (Space(*cursor)) cursor++;
				if (command.Equals(CSTR("newmtl")))
				{
					if (*cursor == 0) return false;
					NN<Material> mat;
					if (this->materials.GetC(Text::CStringNN::FromPtr(cursor)).SetTo(mat)) return false;
					NEW_CLASSNN(mat, Material());
					this->materials.PutC(Text::CStringNN::FromPtr(cursor), mat);
					current = mat;
				}
				else if (command.Equals(CSTR("map_Kd")))
				{
					NN<Material> mat;
					if (!current.SetTo(mat) || *cursor == 0 || mat->path.NotNull()) return false;
					Text::CStringNN spec = Text::CStringNN::FromPtr(cursor);
					if (spec.leng > 6 && spec.StartsWith(CSTR("-clamp")) && Space(spec.v[6]))
					{
						Token(cursor);
						Text::CStringNN mode = Token(cursor);
						if (mode.Equals(CSTR("on"))) mat->repeat = false;
						else if (!mode.Equals(CSTR("off"))) return false;
						while (Space(*cursor)) cursor++;
					}
					Text::StringBuilderUTF8 resolved;
					Text::CStringNN name = Text::CStringNN::FromPtr(cursor);
					if (name.leng == 0) return false;
					if (name.v[0] == '-' || !RelativePath(base, name, resolved))
					{
						mat->supported = false;
						mat->path = Text::String::New(name);
					}
					else mat->path = Text::String::New(resolved.ToCString());
				}
			}
			return result == 0 && stream.GetPosition() == data->GetDataSize();
		}

		Bool Face(UnsafeArray<UTF8Char> cursor)
		{
			Data::ArrayListNative<UIntOS> indices;
			Bool hasUV = false, hasNormal = false;
			Text::CStringNN token;
			while ((token = Token(cursor)).leng)
			{
				if (indices.GetCount() >= 2048) return false;
				UIntOS slash = token.IndexOf('/');
				UIntOS p, uv = INVALID_INDEX, normal;
				if (!Index(slash == INVALID_INDEX ? token : token.SubstringNoZ(0, slash), this->positions.GetCount() / 3, p)) return false;
				Bool thisUV = false, thisNormal = false;
				if (slash != INVALID_INDEX)
				{
					Text::CStringNN rest = token.Substring(slash + 1);
					UIntOS second = rest.IndexOf('/');
					Text::CStringNZ uvText = second == INVALID_INDEX ? rest : rest.SubstringNoZ(0, second);
					if (uvText.leng)
					{
						if (!Index(uvText, this->uvs.GetCount() / 2, uv)) return false;
						thisUV = true;
					}
					if (second != INVALID_INDEX)
					{
						if (!Index(rest.Substring(second + 1), this->normalCount, normal)) return false;
						thisNormal = true;
					}
					else if (!thisUV) return false;
				}
				if (indices.GetCount() == 0) { hasUV = thisUV; hasNormal = thisNormal; }
				else if (hasUV != thisUV || hasNormal != thisNormal) return false;
				indices.Add(p);
				indices.Add(uv);
			}
			UIntOS count = indices.GetCount() / 2;
			if (count < 3) return false;
			typedef Parser::FileParser::Model3DPolygon::Vertex Vertex;
			UnsafeArray<Vertex> vertices = UnsafeArray<Vertex>::FromPtr(new Vertex[count]);
			for (UIntOS i = 0; i < count; i++)
			{
				UIntOS p = indices.GetItem(i * 2) * 3;
				vertices[i].point = Math::Vector3D(this->positions.GetItem(p), this->positions.GetItem(p + 1), this->positions.GetItem(p + 2));
				UIntOS uv = indices.GetItem(i * 2 + 1);
				vertices[i].uv = hasUV ? Math::Coord2DDbl(this->uvs.GetItem(uv * 2), this->uvs.GetItem(uv * 2 + 1)) : Math::Coord2DDbl(0, 0);
			}
			NN<Material> mat;
			UIntOS texture = this->material.SetTo(mat) ? this->Texture(mat) : INVALID_INDEX;
			Bool ok = Parser::FileParser::Model3DPolygon::Add(this->model, vertices, count, this->element, texture, hasUV);
			delete[] vertices.Ptr();
			return ok;
		}

	public:
		OBJReader(NN<Math::Model3D> model, Optional<IO::PackageFile> package, Optional<Parser::ParserList> parsers) :
			model(model), package(package), parsers(parsers), normalCount(0), element(0), material(nullptr) {}
		~OBJReader() { this->materials.DeleteAll(); }

		Bool Parse(NN<IO::StreamData> data)
		{
			IO::StreamDataStream stream(data);
			Text::UTF8Reader reader(stream);
			Text::StringBuilderUTF8 line;
			Int32 result;
			while ((result = ReadRecord(reader, line)) == 1)
			{
				UnsafeArray<UTF8Char> cursor = line.v;
				Text::CStringNN command = Token(cursor);
				if (command.leng == 0) continue;
				if (command.Equals(CSTR("v")) || command.Equals(CSTR("vt")) || command.Equals(CSTR("vn")))
				{
					Double n[4] = {0, 0, 0, 1};
					UIntOS count = 0;
					Text::CStringNN token;
					while ((token = Token(cursor)).leng)
					{
						if (count == 4 || !Number(token, n[count])) return false;
						count++;
					}
					if (command.Equals(CSTR("v")))
					{
						if (count < 3 || n[3] == 0) return false;
						Math::Vector3D point(n[0] / n[3], n[1] / n[3], n[2] / n[3]);
						if (Math::IsInfinity(point.GetX()) || Math::IsInfinity(point.GetY()) || Math::IsInfinity(point.GetZ())) return false;
						this->positions.Add(point.GetX());
						this->positions.Add(point.GetY());
						this->positions.Add(point.GetZ());
					}
					else if (command.Equals(CSTR("vt")))
					{
						if (count < 1 || count > 3) return false;
						this->uvs.Add(n[0]); this->uvs.Add(n[1]);
					}
					else
					{
						if (count != 3) return false;
						this->normalCount++;
					}
				}
				else if (command.Equals(CSTR("f")))
				{
					if (!this->Face(cursor)) return false;
				}
				else if (command.Equals(CSTR("mtllib")))
				{
					Text::CStringNN name = Token(cursor);
					if (name.leng == 0) return false;
					do
					{
						Text::StringBuilderUTF8 path;
						NN<IO::StreamData> mtl;
						if (!RelativePath(CSTR(""), name, path) || !this->Open(path.ToCString()).SetTo(mtl))
							printf("OBJParser: material library unavailable: %s\n", name.v.Ptr());
						else
						{
							Bool ok = this->ReadMaterials(mtl, path.ToCString());
							mtl.Delete();
							if (!ok) return false;
						}
					} while ((name = Token(cursor)).leng);
				}
				else if (command.Equals(CSTR("usemtl")))
				{
					while (Space(*cursor)) cursor++;
					if (*cursor == 0) return false;
					this->material = this->materials.GetC(Text::CStringNN::FromPtr(cursor));
					if (this->material.IsNull()) printf("OBJParser: undefined material: %s\n", cursor.Ptr());
				}
				else if (command.Equals(CSTR("o")) || command.Equals(CSTR("g")))
				{
					if (this->element == (UInt32)-1) return false;
					this->element++;
				}
				else if (!command.Equals(CSTR("s")))
				{
					return false;
				}
			}
			return result == 0 && stream.GetPosition() == data->GetDataSize() && this->model->GetCount() != 0;
		}
	};
}

Parser::FileParser::OBJParser::OBJParser()
{
	this->parsers = nullptr;
}

Parser::FileParser::OBJParser::~OBJParser()
{
}

Int32 Parser::FileParser::OBJParser::GetName()
{
	return (Int32)0x504a424f;
}

void Parser::FileParser::OBJParser::SetParserList(Optional<Parser::ParserList> parsers)
{
	this->parsers = parsers;
}

void Parser::FileParser::OBJParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::Model3D)
		selector->AddFilter(CSTR("*.obj"), CSTR("Wavefront OBJ 3D Model"));
}

IO::ParserType Parser::FileParser::OBJParser::GetParserType()
{
	return IO::ParserType::Model3D;
}

Optional<IO::ParsedObject> Parser::FileParser::OBJParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	if ((targetType != IO::ParserType::Unknown && targetType != IO::ParserType::Model3D) ||
		!fd->GetFullName()->EndsWithICase(UTF8STRC(".obj"))) return nullptr;
	if (fd->GetDataSize() == 0 || fd->GetDataSize() > 536870912) return nullptr;
	Optional<IO::DirectoryPackage> dirPkg = nullptr;
	if (pkgFile.IsNull() && fd->IsFullFile())
	{
		NN<Text::String> fullName = fd->GetFullFileName();
		UIntOS sep = fullName->LastIndexOf(IO::Path::PATH_SEPERATOR);
		if (sep != INVALID_INDEX)
		{
			UIntOS dirLength = sep;
			if (sep == 0 || (sep == 2 && fullName->v[1] == ':')) dirLength++;
			NEW_CLASSOPT(dirPkg, IO::DirectoryPackage(Text::CStringNN(fullName->v, dirLength)));
			pkgFile = dirPkg;
		}
	}
	NN<Math::Model3D> model;
	NEW_CLASSNN(model, Math::Model3D(fd->GetFullName()));
	Bool ok;
	{
		OBJReader reader(model, pkgFile, this->parsers);
		ok = reader.Parse(fd);
	}
	dirPkg.Delete();
	if (!ok)
	{
		printf("OBJParser: invalid or unsupported OBJ: %s\n", fd->GetFullName()->v.Ptr());
		model.Delete();
		return nullptr;
	}
	return model;
}
