#include "Stdafx.h"
#include "Data/ArrayListNative.hpp"
#include "Data/ByteBuffer.h"
#include "IO/DirectoryPackage.h"
#include "IO/Path.h"
#include "IO/StreamDataStream.h"
#include "Math/Math_C.h"
#include "Math/Model3D.h"
#include "Media/ImageList.h"
#include "Parser/FileParser/DAEParser.h"
#include "Parser/ParserList.h"
#include "Text/MyStringFloat.h"
#include "Text/TextBinEnc/URIEncoding.h"
#include "Text/XMLReader.h"

namespace
{
	typedef Text::XMLNode Node;

	static Bool IsNode(NN<Node> node, Text::CStringNN name)
	{
		NN<Text::String> n;
		return node->GetNodeType() == Node::NodeType::Element && node->name.SetTo(n) && n->Equals(name);
	}

	static Optional<Node> Child(NN<Node> node, Text::CStringNN name)
	{
		for (UIntOS i = 0; i < node->GetChildCnt(); i++)
		{
			NN<Node> child = node->GetChildNoCheck(i);
			if (IsNode(child, name)) return child;
		}
		return nullptr;
	}

	static Optional<Text::String> Attr(NN<Node> node, Text::CStringNN name)
	{
		NN<Text::XMLAttrib> attr;
		if (!node->GetFirstAttrib(name).SetTo(attr)) return nullptr;
		return attr->value;
	}

	static Optional<Node> ChildByAttr(NN<Node> parent, Text::CStringNN name, Text::CStringNN attrName, Text::CStringNN value)
	{
		for (UIntOS i = 0; i < parent->GetChildCnt(); i++)
		{
			NN<Node> child = parent->GetChildNoCheck(i);
			NN<Text::String> attr;
			if (IsNode(child, name) && Attr(child, attrName).SetTo(attr) && attr->Equals(value)) return child;
		}
		return nullptr;
	}

	static Optional<Node> ByRef(NN<Node> parent, Text::CStringNN name, NN<Text::String> ref)
	{
		if (ref->leng < 2 || ref->v[0] != '#') return nullptr;
		return ChildByAttr(parent, name, CSTR("id"), ref->ToCString().Substring(1));
	}

	static Bool ParseUInt(UnsafeArray<const UTF8Char> text, OutParam<UIntOS> value)
	{
		if (*text == '+') text++;
		if (*text == 0) return false;
		UIntOS n = 0;
		while (*text)
		{
			UTF8Char c = *text++;
			if (c < '0' || c > '9') return false;
			UIntOS digit = (UIntOS)(c - '0');
			if (n > ((UIntOS)-1 - digit) / 10) return false;
			n = n * 10 + digit;
		}
		value.Set(n);
		return true;
	}

	static Bool UIntAttr(NN<Node> node, Text::CStringNN name, UIntOS defValue, OutParam<UIntOS> value)
	{
		NN<Text::String> s;
		if (!Attr(node, name).SetTo(s))
		{
			value.Set(defValue);
			return true;
		}
		return ParseUInt(s->v, value);
	}

	static Bool Space(UTF8Char c)
	{
		return c == ' ' || c == '\t' || c == '\r' || c == '\n';
	}

	static Bool ParseDouble(UnsafeArray<const UTF8Char> text, OutParam<Double> value)
	{
		UIntOS i = 0;
		if (text[i] == '-' || text[i] == '+') i++;
		UIntOS digits = 0;
		while (text[i] >= '0' && text[i] <= '9')
		{
			i++;
			digits++;
		}
		Bool hasDot = text[i] == '.';
		if (text[i] == '.')
		{
			i++;
			while (text[i] >= '0' && text[i] <= '9')
			{
				i++;
				digits++;
			}
		}
		if (digits == 0) return false;
		UIntOS expPos = i;
		if (text[i] == 'e' || text[i] == 'E')
		{
			i++;
			if (text[i] == '+' || text[i] == '-') i++;
			UIntOS exponent = 0, expDigits = 0;
			while (text[i] >= '0' && text[i] <= '9')
			{
				exponent = exponent * 10 + (UIntOS)(text[i] - '0');
				if (exponent > 10000) return false;
				i++;
				expDigits++;
			}
			if (expDigits == 0) return false;
		}
		if (text[i] != 0) return false;
		Double n;
		if (text[0] == '+' || (!hasDot && expPos != i))
		{
			Text::StringBuilderUTF8 normalized;
			UIntOS start = text[0] == '+' ? 1 : 0;
			normalized.AppendC(text + start, expPos - start);
			if (!hasDot && expPos != i) normalized.AppendC(UTF8STRC(".0"));
			normalized.AppendC(text + expPos, i - expPos);
			if (!Text::StrToDouble(normalized.v, n)) return false;
		}
		else if (!Text::StrToDouble(text, n)) return false;
		if (Math::IsNAN(n) || Math::IsInfinity(n)) return false;
		value.Set(n);
		return true;
	}

	static Bool Numbers(NN<Node> node, NN<Data::ArrayListNative<Double>> values)
	{
		Text::StringBuilderUTF8 text;
		node->GetInnerText(text);
		UIntOS i = 0;
		while (i < text.leng)
		{
			while (i < text.leng && Space(text.v[i])) i++;
			if (i == text.leng) break;
			UIntOS start = i;
			while (i < text.leng && !Space(text.v[i])) i++;
			if (i < text.leng) text.v[i++] = 0;
			Double n;
			if (!ParseDouble(&text.v[start], n)) return false;
			values->Add(n);
		}
		return true;
	}

	static Bool Indices(NN<Node> node, NN<Data::ArrayListNative<UIntOS>> values)
	{
		Text::StringBuilderUTF8 text;
		node->GetInnerText(text);
		UIntOS i = 0;
		while (i < text.leng)
		{
			while (i < text.leng && Space(text.v[i])) i++;
			if (i == text.leng) break;
			UIntOS start = i;
			while (i < text.leng && !Space(text.v[i])) i++;
			if (i < text.leng) text.v[i++] = 0;
			UIntOS n;
			if (!ParseUInt(&text.v[start], n)) return false;
			values->Add(n);
		}
		return true;
	}

	static Bool ReadXML(NN<IO::StreamData> data, NN<Node> document)
	{
		IO::StreamDataStream stream(data);
		Text::XMLReader reader(nullptr, stream, Text::XMLReader::PM_XML);
		Data::ArrayListNN<Node> stack;
		Bool hasRoot = false;
		stack.Add(document);
		while (reader.ReadNext())
		{
			Node::NodeType type = reader.GetNodeType();
			if (type == Node::NodeType::Element)
			{
				if (stack.GetCount() > 256) return false;
				if (stack.GetCount() == 1)
				{
					if (hasRoot) return false;
					hasRoot = true;
				}
				NN<Node> node;
				NEW_CLASSNN(node, Node(type));
				node->name = Text::String::New(reader.GetElementName());
				for (UIntOS i = 0; i < reader.GetAttribCount(); i++)
				{
					NN<Text::XMLAttrib> src = reader.GetAttribNoCheck(i);
					NN<Text::XMLAttrib> attr;
					NEW_CLASSNN(attr, Text::XMLAttrib(CSTR(""), nullptr));
					attr->name = Text::String::CopyOrNull(src->name);
					attr->value = Text::String::CopyOrNull(src->value);
					node->AddAttrib(attr);
				}
				stack.GetItemNoCheck(stack.GetCount() - 1)->AddChild(node);
				if (!reader.IsElementEmpty()) stack.Add(node);
			}
			else if (type == Node::NodeType::ElementEnd)
			{
				if (stack.GetCount() <= 1) return false;
				stack.Pop();
			}
			else if (type == Node::NodeType::Text || type == Node::NodeType::CData)
			{
				if (stack.GetCount() > 1)
				{
					NN<Node> node;
					NEW_CLASSNN(node, Node(type));
					node->value = Text::String::CopyOrNull(reader.GetNodeText());
					stack.GetItemNoCheck(stack.GetCount() - 1)->AddChild(node);
				}
			}
			else if (type == Node::NodeType::DocType)
				return false;
		}
		return hasRoot && !reader.HasError() && reader.IsComplete() && stack.GetCount() == 1;
	}

	struct Matrix
	{
		Double v[16];
		Matrix()
		{
			for (UIntOS i = 0; i < 16; i++) v[i] = i % 5 == 0 ? 1 : 0;
		}
		Matrix Multiply(const Matrix &other) const
		{
			Matrix result;
			for (UIntOS r = 0; r < 4; r++)
				for (UIntOS c = 0; c < 4; c++)
				{
					result.v[r * 4 + c] = 0;
					for (UIntOS k = 0; k < 4; k++)
						result.v[r * 4 + c] += v[r * 4 + k] * other.v[k * 4 + c];
				}
			return result;
		}
		Math::Vector3D Transform(Double x, Double y, Double z) const
		{
			return Math::Vector3D(v[0] * x + v[1] * y + v[2] * z + v[3],
				v[4] * x + v[5] * y + v[6] * z + v[7],
				v[8] * x + v[9] * y + v[10] * z + v[11]);
		}
	};

	struct Source
	{
		Data::ArrayListNative<Double> values;
		UIntOS count;
		UIntOS stride;
		UIntOS offset;
		UIntOS component[3];
	};

	static Bool ReadSource(NN<Node> mesh, NN<Text::String> ref, UIntOS components, Source &out)
	{
		NN<Node> source;
		NN<Node> common;
		NN<Node> accessor;
		NN<Node> array;
		NN<Text::String> arrayRef;
		UIntOS arrayCount;
		if (!ByRef(mesh, CSTR("source"), ref).SetTo(source) ||
			!Child(source, CSTR("technique_common")).SetTo(common) ||
			!Child(common, CSTR("accessor")).SetTo(accessor) ||
			!Attr(accessor, CSTR("source")).SetTo(arrayRef) ||
			!ByRef(source, CSTR("float_array"), arrayRef).SetTo(array) ||
			!UIntAttr(array, CSTR("count"), INVALID_INDEX, arrayCount) || arrayCount == INVALID_INDEX ||
			!UIntAttr(accessor, CSTR("count"), INVALID_INDEX, out.count) || out.count == INVALID_INDEX ||
			!UIntAttr(accessor, CSTR("stride"), 1, out.stride) || out.stride == 0 ||
			!UIntAttr(accessor, CSTR("offset"), 0, out.offset) ||
			!Numbers(array, out.values) || out.values.GetCount() != arrayCount) return false;
		for (UIntOS i = 0; i < components; i++) out.component[i] = INVALID_INDEX;
		UIntOS paramIndex = 0;
		for (UIntOS i = 0; i < accessor->GetChildCnt(); i++)
		{
			NN<Node> param = accessor->GetChildNoCheck(i);
			if (!IsNode(param, CSTR("param"))) continue;
			NN<Text::String> name;
			if (Attr(param, CSTR("name")).SetTo(name))
			{
				if (name->Equals(CSTR("X")) || name->Equals(CSTR("S")) || name->Equals(CSTR("U"))) out.component[0] = paramIndex;
				else if (name->Equals(CSTR("Y")) || name->Equals(CSTR("T")) || name->Equals(CSTR("V"))) out.component[1] = paramIndex;
				else if (name->Equals(CSTR("Z")) && components == 3) out.component[2] = paramIndex;
			}
			paramIndex++;
		}
		for (UIntOS i = 0; i < components; i++)
			if (out.component[i] == INVALID_INDEX || out.component[i] >= out.stride) return false;
		if (out.count == 0) return out.offset <= arrayCount;
		if (out.offset >= arrayCount || out.count - 1 > (arrayCount - out.offset - 1) / out.stride) return false;
		UIntOS last = out.offset + (out.count - 1) * out.stride;
		for (UIntOS i = 0; i < components; i++)
			if (out.component[i] >= arrayCount - last) return false;
		return true;
	}

	static Double SourceValue(const Source &source, UIntOS index, UIntOS component)
	{
		return source.values.GetItem(source.offset + index * source.stride + source.component[component]);
	}

	struct TextureEntry
	{
		NN<Node> node;
		UIntOS index;
		TextureEntry(NN<Node> node, UIntOS index) : node(node), index(index) {}
	};

	struct Vertex
	{
		Math::Vector3D point;
		Math::Coord2DDbl uv;
	};

	class DAEReader
	{
	private:
		NN<Node> root;
		NN<Math::Model3D> model;
		Optional<IO::PackageFile> package;
		Optional<Parser::ParserList> parsers;
		Data::ArrayListNN<TextureEntry> textures;
		Data::ArrayListNN<Node> activeNodes;
		UInt32 nextElement;

		Optional<Node> LibraryItem(Text::CStringNN library, Text::CStringNN item, NN<Text::String> ref)
		{
			NN<Node> found;
			for (UIntOS i = 0; i < this->root->GetChildCnt(); i++)
			{
				NN<Node> lib = this->root->GetChildNoCheck(i);
				if (IsNode(lib, library) && ByRef(lib, item, ref).SetTo(found)) return found;
			}
			return nullptr;
		}

		Optional<IO::StreamData> OpenImage(NN<Text::String> uri)
		{
			NN<IO::PackageFile> pkg;
			if (!this->package.SetTo(pkg) || uri->leng == 0 || uri->leng > 4096) return nullptr;
			for (UIntOS i = 0; i < uri->leng; i++)
			{
				UTF8Char c = uri->v[i];
				if (c == ':' || c == '?' || c == '#' || c == 0) return nullptr;
				if (c == '%')
				{
					if (i + 2 >= uri->leng) return nullptr;
					for (UIntOS j = 1; j <= 2; j++)
					{
						UTF8Char h = uri->v[i + j];
						if (!((h >= '0' && h <= '9') || (h >= 'a' && h <= 'f') || (h >= 'A' && h <= 'F'))) return nullptr;
					}
					i += 2;
				}
			}
			Data::ByteBuffer decoded(uri->leng + 1);
			UnsafeArray<UTF8Char> end = Text::TextBinEnc::URIEncoding::URIDecode(decoded.Arr(), uri->v);
			UIntOS len = (UIntOS)(end - decoded.Arr());
			if (len == 0 || decoded.Arr()[0] == '/' || decoded.Arr()[0] == '\\') return nullptr;
			for (UIntOS i = 0; i < len; i++)
				if (decoded.Arr()[i] == 0 || decoded.Arr()[i] == ':' ||
					(decoded.Arr()[i] == '.' && (i == 0 || decoded.Arr()[i - 1] == '/' || decoded.Arr()[i - 1] == '\\') &&
					(i + 1 == len || decoded.Arr()[i + 1] == '/' || decoded.Arr()[i + 1] == '\\' ||
					(decoded.Arr()[i + 1] == '.' && (i + 2 == len || decoded.Arr()[i + 2] == '/' || decoded.Arr()[i + 2] == '\\'))))) return nullptr;
			return pkg->GetItemStmDataPathNew(Text::CStringNN(decoded.Arr(), len));
		}

		UIntOS LoadTexture(NN<Node> texture, NN<Text::String> uri, Bool repeatU, Bool repeatV)
		{
			for (UIntOS i = 0; i < this->textures.GetCount(); i++)
			{
				NN<TextureEntry> entry = this->textures.GetItemNoCheck(i);
				if (entry->node == texture) return entry->index;
			}
			Optional<Media::RasterImage> image = nullptr;
			Math::Model3D::TextureStatus status;
			NN<Parser::ParserList> parserList;
			if (!this->parsers.SetTo(parserList))
				status = Math::Model3D::TextureStatus::NoParser;
			else
			{
				NN<IO::StreamData> data;
				if (!this->OpenImage(uri).SetTo(data))
					status = Math::Model3D::TextureStatus::NotFound;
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
			UIntOS index = this->model->AddTexture(uri->ToCString(), image, status, repeatU, repeatV);
			NN<TextureEntry> entry;
			NEW_CLASSNN(entry, TextureEntry(texture, index));
			this->textures.Add(entry);
			return index;
		}

		Bool Material(NN<Node> instance, Optional<Text::String> symbol, OutParam<UIntOS> textureIndex, OutParam<UIntOS> uvSet)
		{
			textureIndex.Set(INVALID_INDEX);
			uvSet.Set(0);
			NN<Text::String> sym;
			if (!symbol.SetTo(sym)) return true;
			NN<Node> bind, common, binding, material, effectInst, effect, profile, technique, shader, diffuse, texture;
			NN<Text::String> ref;
			if (!Child(instance, CSTR("bind_material")).SetTo(bind) ||
				!Child(bind, CSTR("technique_common")).SetTo(common) ||
				!ChildByAttr(common, CSTR("instance_material"), CSTR("symbol"), sym->ToCString()).SetTo(binding) ||
				!Attr(binding, CSTR("target")).SetTo(ref) ||
				!this->LibraryItem(CSTR("library_materials"), CSTR("material"), ref).SetTo(material) ||
				!Child(material, CSTR("instance_effect")).SetTo(effectInst) || !Attr(effectInst, CSTR("url")).SetTo(ref) ||
				!this->LibraryItem(CSTR("library_effects"), CSTR("effect"), ref).SetTo(effect) ||
				!Child(effect, CSTR("profile_COMMON")).SetTo(profile) ||
				!Child(profile, CSTR("technique")).SetTo(technique)) return false;
			if (!Child(technique, CSTR("phong")).SetTo(shader) && !Child(technique, CSTR("blinn")).SetTo(shader) &&
				!Child(technique, CSTR("lambert")).SetTo(shader) && !Child(technique, CSTR("constant")).SetTo(shader)) return false;
			if (!Child(shader, CSTR("diffuse")).SetTo(diffuse) || !Child(diffuse, CSTR("texture")).SetTo(texture)) return true;
			NN<Text::String> texcoord;
			if (Attr(texture, CSTR("texcoord")).SetTo(texcoord))
			{
				for (UIntOS i = 0; i < binding->GetChildCnt(); i++)
				{
					NN<Node> vertexInput = binding->GetChildNoCheck(i);
					NN<Text::String> semantic, inputSemantic;
					if (IsNode(vertexInput, CSTR("bind_vertex_input")) && Attr(vertexInput, CSTR("semantic")).SetTo(semantic) &&
						semantic->Equals(texcoord->ToCString()) && Attr(vertexInput, CSTR("input_semantic")).SetTo(inputSemantic) &&
						inputSemantic->Equals(CSTR("TEXCOORD")))
					{
						UIntOS set;
						if (!UIntAttr(vertexInput, CSTR("input_set"), 0, set)) return false;
						uvSet.Set(set);
						break;
					}
				}
			}
			NN<Text::String> textureRef;
			if (!Attr(texture, CSTR("texture")).SetTo(textureRef)) return false;
			Bool repeatU = true, repeatV = true;
			NN<Node> samplerParam, sampler, source, surfaceParam, surface, init, imageNode;
			Text::StringBuilderUTF8 id;
			if (ChildByAttr(profile, CSTR("newparam"), CSTR("sid"), textureRef->ToCString()).SetTo(samplerParam))
			{
				if (!Child(samplerParam, CSTR("sampler2D")).SetTo(sampler) || !Child(sampler, CSTR("source")).SetTo(source)) return false;
				source->GetInnerText(id);
				id.Trim();
				if (!ChildByAttr(profile, CSTR("newparam"), CSTR("sid"), id.ToCString()).SetTo(surfaceParam) ||
					!Child(surfaceParam, CSTR("surface")).SetTo(surface) || !Child(surface, CSTR("init_from")).SetTo(init)) return false;
				id.ClearStr();
				init->GetInnerText(id);
				id.Trim();
				NN<Node> wrap;
				Text::StringBuilderUTF8 val;
				if (Child(sampler, CSTR("wrap_s")).SetTo(wrap))
				{
					wrap->GetInnerText(val); val.Trim();
					if (val.Equals(CSTR("CLAMP"))) repeatU = false;
					else if (!val.Equals(CSTR("WRAP"))) return false;
				}
				val.ClearStr();
				if (Child(sampler, CSTR("wrap_t")).SetTo(wrap))
				{
					wrap->GetInnerText(val); val.Trim();
					if (val.Equals(CSTR("CLAMP"))) repeatV = false;
					else if (!val.Equals(CSTR("WRAP"))) return false;
				}
			}
			else
				id.Append(textureRef);
			NN<Node> extra, extraTechnique, wrap;
			if (Child(texture, CSTR("extra")).SetTo(extra) &&
				ChildByAttr(extra, CSTR("technique"), CSTR("profile"), CSTR("MAYA")).SetTo(extraTechnique))
			{
				Text::StringBuilderUTF8 val;
				if (Child(extraTechnique, CSTR("wrapU")).SetTo(wrap))
				{
					wrap->GetInnerText(val); val.Trim();
					if (val.Equals(CSTR("TRUE")) || val.Equals(CSTR("1"))) repeatU = true;
					else if (val.Equals(CSTR("FALSE")) || val.Equals(CSTR("0"))) repeatU = false;
					else return false;
				}
				val.ClearStr();
				if (Child(extraTechnique, CSTR("wrapV")).SetTo(wrap))
				{
					wrap->GetInnerText(val); val.Trim();
					if (val.Equals(CSTR("TRUE")) || val.Equals(CSTR("1"))) repeatV = true;
					else if (val.Equals(CSTR("FALSE")) || val.Equals(CSTR("0"))) repeatV = false;
					else return false;
				}
			}
			Text::StringBuilderUTF8 imageRef;
			imageRef.AppendUTF8Char('#');
			imageRef.Append(id);
			NN<Text::String> imageId = Text::String::New(imageRef.ToCString());
			Bool foundImage = this->LibraryItem(CSTR("library_images"), CSTR("image"), imageId).SetTo(imageNode);
			imageId->Release();
			if (!foundImage || !Child(imageNode, CSTR("init_from")).SetTo(init)) return false;
			Text::StringBuilderUTF8 path;
			init->GetInnerText(path);
			path.Trim();
			if (path.leng == 0) return false;
			NN<Text::String> uri = Text::String::New(path.ToCString());
			textureIndex.Set(this->LoadTexture(texture, uri, repeatU, repeatV));
			uri->Release();
			return true;
		}

		void AddTriangle(const Vertex &a, const Vertex &b, const Vertex &c, UInt32 element, UIntOS texture, Bool hasUV)
		{
			Math::Model3D::TriangleTexture info = {};
			info.uv[0] = a.uv;
			info.uv[1] = b.uv;
			info.uv[2] = c.uv;
			info.textureIndex = texture;
			info.hasUV = hasUV;
			this->model->AddTriangle(a.point, b.point, c.point, element, info);
		}

		static Double Cross(const Vertex &a, const Vertex &b, const Vertex &c, UIntOS axis)
		{
			Double ax, ay, bx, by, cx, cy;
			if (axis == 0)
			{
				ax = a.point.GetY(); ay = a.point.GetZ(); bx = b.point.GetY(); by = b.point.GetZ(); cx = c.point.GetY(); cy = c.point.GetZ();
			}
			else if (axis == 1)
			{
				ax = a.point.GetX(); ay = a.point.GetZ(); bx = b.point.GetX(); by = b.point.GetZ(); cx = c.point.GetX(); cy = c.point.GetZ();
			}
			else
			{
				ax = a.point.GetX(); ay = a.point.GetY(); bx = b.point.GetX(); by = b.point.GetY(); cx = c.point.GetX(); cy = c.point.GetY();
			}
			return (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
		}

		Bool Polygon(UnsafeArray<Vertex> v, UIntOS count, UInt32 element, UIntOS texture, Bool hasUV)
		{
			if (count < 3 || count > 1024) return false;
			if (count == 3)
			{
				this->AddTriangle(v[0], v[1], v[2], element, texture, hasUV);
				return true;
			}
			Double nx = 0, ny = 0, nz = 0;
			for (UIntOS i = 0; i < count; i++)
			{
				const Math::Vector3D &a = v[i].point;
				const Math::Vector3D &b = v[(i + 1) % count].point;
				nx += (a.GetY() - b.GetY()) * (a.GetZ() + b.GetZ());
				ny += (a.GetZ() - b.GetZ()) * (a.GetX() + b.GetX());
				nz += (a.GetX() - b.GetX()) * (a.GetY() + b.GetY());
			}
			UIntOS axis = Math_Abs(nx) >= Math_Abs(ny) && Math_Abs(nx) >= Math_Abs(nz) ? 0 : (Math_Abs(ny) >= Math_Abs(nz) ? 1 : 2);
			Double area = 0;
			for (UIntOS i = 1; i + 1 < count; i++) area += Cross(v[0], v[i], v[i + 1], axis);
			if (area == 0 || Math::IsNAN(area) || Math::IsInfinity(area)) return false;
			Double sign = area > 0 ? 1 : -1;
			Data::ArrayListNative<UIntOS> remaining;
			for (UIntOS i = 0; i < count; i++) remaining.Add(i);
			while (remaining.GetCount() > 3)
			{
				Bool found = false;
				UIntOS n = remaining.GetCount();
				for (UIntOS i = 0; i < n; i++)
				{
					UIntOS a = remaining.GetItem((i + n - 1) % n), b = remaining.GetItem(i), c = remaining.GetItem((i + 1) % n);
					if (Cross(v[a], v[b], v[c], axis) * sign <= 0) continue;
					Bool contains = false;
					for (UIntOS j = 0; j < n; j++)
					{
						UIntOS p = remaining.GetItem(j);
						if (p == a || p == b || p == c) continue;
						if (Cross(v[a], v[b], v[p], axis) * sign >= 0 &&
							Cross(v[b], v[c], v[p], axis) * sign >= 0 &&
							Cross(v[c], v[a], v[p], axis) * sign >= 0)
						{
							contains = true;
							break;
						}
					}
					if (contains) continue;
					this->AddTriangle(v[a], v[b], v[c], element, texture, hasUV);
					remaining.RemoveAt(i);
					found = true;
					break;
				}
				if (!found) return false;
			}
			this->AddTriangle(v[remaining.GetItem(0)], v[remaining.GetItem(1)], v[remaining.GetItem(2)], element, texture, hasUV);
			return true;
		}

		Bool MakePolygon(NN<Data::ArrayListNative<UIntOS>> indices, UIntOS start, UIntOS count, UIntOS stride,
			UIntOS positionOffset, UIntOS uvOffset, const Source &position, const Source &uv,
			const Matrix &matrix, UInt32 element, UIntOS texture)
		{
			if (count < 3 || count > 1024 || stride == 0 || start > indices->GetCount() ||
				count > (indices->GetCount() - start) / stride) return false;
			Bool hasUV = uvOffset != INVALID_INDEX;
			UnsafeArray<Vertex> vertices = UnsafeArray<Vertex>::FromPtr(new Vertex[count]);
			Bool valid = true;
			for (UIntOS i = 0; i < count; i++)
			{
				UIntOS base = start + i * stride;
				UIntOS p = indices->GetItem(base + positionOffset);
				if (p >= position.count) { valid = false; break; }
				Vertex &vertex = vertices[i];
				vertex.point = matrix.Transform(SourceValue(position, p, 0), SourceValue(position, p, 1), SourceValue(position, p, 2));
				if (Math::IsNAN(vertex.point.GetX()) || Math::IsNAN(vertex.point.GetY()) || Math::IsNAN(vertex.point.GetZ()) ||
					Math::IsInfinity(vertex.point.GetX()) || Math::IsInfinity(vertex.point.GetY()) || Math::IsInfinity(vertex.point.GetZ())) { valid = false; break; }
				vertex.uv = Math::Coord2DDbl(0, 0);
				if (hasUV)
				{
					UIntOS t = indices->GetItem(base + uvOffset);
					if (t >= uv.count) { valid = false; break; }
					vertex.uv = Math::Coord2DDbl(SourceValue(uv, t, 0), SourceValue(uv, t, 1));
				}
			}
			Bool result = valid && this->Polygon(vertices, count, element, texture, hasUV);
			delete[] vertices.Ptr();
			return result;
		}

		Bool Primitive(NN<Node> mesh, NN<Node> primitive, NN<Node> instance, const Matrix &matrix, UInt32 element)
		{
			UIntOS texture, uvSet;
			if (!this->Material(instance, Attr(primitive, CSTR("material")), texture, uvSet)) return false;
			Optional<Text::String> posRef = nullptr;
			Optional<Text::String> uvRef = nullptr;
			Optional<Text::String> verticesRef = nullptr;
			UIntOS positionOffset = INVALID_INDEX, uvOffset = INVALID_INDEX, vertexOffset = INVALID_INDEX, stride = 0;
			for (UIntOS i = 0; i < primitive->GetChildCnt(); i++)
			{
				NN<Node> input = primitive->GetChildNoCheck(i);
				if (!IsNode(input, CSTR("input"))) continue;
				NN<Text::String> semantic, source;
				UIntOS offset, set;
				if (!Attr(input, CSTR("semantic")).SetTo(semantic) || !Attr(input, CSTR("source")).SetTo(source) ||
					!UIntAttr(input, CSTR("offset"), 0, offset) || offset >= 64 ||
					!UIntAttr(input, CSTR("set"), 0, set)) return false;
				if (stride <= offset) stride = offset + 1;
				if (semantic->Equals(CSTR("VERTEX")))
				{
					if (verticesRef.NotNull()) return false;
					verticesRef = source;
					vertexOffset = offset;
				}
				else if (semantic->Equals(CSTR("POSITION")))
				{
					if (posRef.NotNull()) return false;
					posRef = source;
					positionOffset = offset;
				}
				else if (semantic->Equals(CSTR("TEXCOORD")) && set == uvSet)
				{
					if (uvRef.NotNull()) return false;
					uvRef = source;
					uvOffset = offset;
				}
			}
			NN<Text::String> ref;
			if (verticesRef.SetTo(ref))
			{
				NN<Node> vertices;
				if (!ByRef(mesh, CSTR("vertices"), ref).SetTo(vertices)) return false;
				for (UIntOS i = 0; i < vertices->GetChildCnt(); i++)
				{
					NN<Node> input = vertices->GetChildNoCheck(i);
					if (!IsNode(input, CSTR("input"))) continue;
					NN<Text::String> semantic, source;
					UIntOS set;
					if (!Attr(input, CSTR("semantic")).SetTo(semantic) || !Attr(input, CSTR("source")).SetTo(source) ||
						!UIntAttr(input, CSTR("set"), 0, set)) return false;
					if (semantic->Equals(CSTR("POSITION")))
					{
						if (posRef.NotNull()) return false;
						posRef = source;
						positionOffset = vertexOffset;
					}
					else if (semantic->Equals(CSTR("TEXCOORD")) && set == uvSet && uvRef.IsNull())
					{
						uvRef = source;
						uvOffset = vertexOffset;
					}
				}
			}
			Source pos, uv;
			if (!posRef.SetTo(ref) || !ReadSource(mesh, ref, 3, pos) || stride == 0 ||
				(texture != INVALID_INDEX && uvRef.IsNull())) return false;
			if (uvRef.SetTo(ref) && !ReadSource(mesh, ref, 2, uv)) return false;
			UIntOS declared;
			if (!UIntAttr(primitive, CSTR("count"), INVALID_INDEX, declared) || declared == INVALID_INDEX) return false;
			if (IsNode(primitive, CSTR("polygons")))
			{
				UIntOS polygons = 0;
				for (UIntOS i = 0; i < primitive->GetChildCnt(); i++)
				{
					NN<Node> p = primitive->GetChildNoCheck(i);
					if (IsNode(p, CSTR("ph"))) return false;
					if (!IsNode(p, CSTR("p"))) continue;
					Data::ArrayListNative<UIntOS> indices;
					if (!Indices(p, indices) || indices.GetCount() % stride != 0 ||
						!this->MakePolygon(indices, 0, indices.GetCount() / stride, stride, positionOffset, uvOffset, pos, uv, matrix, element, texture)) return false;
					polygons++;
				}
				return polygons == declared;
			}
			NN<Node> p;
			UIntOS pCount = 0;
			for (UIntOS i = 0; i < primitive->GetChildCnt(); i++)
				if (IsNode(primitive->GetChildNoCheck(i), CSTR("p"))) pCount++;
			if (pCount > 1) return false;
			if (!Child(primitive, CSTR("p")).SetTo(p)) return declared == 0;
			Data::ArrayListNative<UIntOS> indices;
			if (!Indices(p, indices)) return false;
			if (IsNode(primitive, CSTR("triangles")))
			{
				if (declared > indices.GetCount() / stride / 3 || indices.GetCount() != declared * 3 * stride) return false;
				for (UIntOS i = 0; i < declared; i++)
					if (!this->MakePolygon(indices, i * 3 * stride, 3, stride, positionOffset, uvOffset, pos, uv, matrix, element, texture)) return false;
				return true;
			}
			NN<Node> countsNode;
			Data::ArrayListNative<UIntOS> counts;
			if (!Child(primitive, CSTR("vcount")).SetTo(countsNode) || !Indices(countsNode, counts) || counts.GetCount() != declared) return false;
			UIntOS offset = 0;
			for (UIntOS i = 0; i < declared; i++)
			{
				UIntOS count = counts.GetItem(i);
				if (!this->MakePolygon(indices, offset, count, stride, positionOffset, uvOffset, pos, uv, matrix, element, texture)) return false;
				offset += count * stride;
			}
			return offset == indices.GetCount();
		}

		Bool Geometry(NN<Node> instance, const Matrix &matrix, UInt32 element)
		{
			NN<Text::String> ref;
			NN<Node> geometry, mesh;
			if (!Attr(instance, CSTR("url")).SetTo(ref) ||
				!this->LibraryItem(CSTR("library_geometries"), CSTR("geometry"), ref).SetTo(geometry) ||
				!Child(geometry, CSTR("mesh")).SetTo(mesh)) return false;
			for (UIntOS i = 0; i < mesh->GetChildCnt(); i++)
			{
				NN<Node> primitive = mesh->GetChildNoCheck(i);
				if (IsNode(primitive, CSTR("triangles")) || IsNode(primitive, CSTR("polylist")) || IsNode(primitive, CSTR("polygons")))
				{
					if (!this->Primitive(mesh, primitive, instance, matrix, element)) return false;
				}
				else if (IsNode(primitive, CSTR("tristrips")) || IsNode(primitive, CSTR("trifans")) ||
					IsNode(primitive, CSTR("lines")) || IsNode(primitive, CSTR("linestrips"))) return false;
			}
			return true;
		}

		Bool Transform(NN<Node> node, Matrix &out)
		{
			Data::ArrayListNative<Double> values;
			if (!Numbers(node, values)) return false;
			if (IsNode(node, CSTR("matrix")))
			{
				if (values.GetCount() != 16) return false;
				for (UIntOS i = 0; i < 16; i++) out.v[i] = values.GetItem(i);
				return out.v[12] == 0 && out.v[13] == 0 && out.v[14] == 0 && out.v[15] == 1;
			}
			if (IsNode(node, CSTR("translate")) || IsNode(node, CSTR("scale")))
			{
				if (values.GetCount() != 3) return false;
				if (IsNode(node, CSTR("translate")))
				{
					out.v[3] = values.GetItem(0); out.v[7] = values.GetItem(1); out.v[11] = values.GetItem(2);
				}
				else
				{
					out.v[0] = values.GetItem(0); out.v[5] = values.GetItem(1); out.v[10] = values.GetItem(2);
				}
				return true;
			}
			if (values.GetCount() != 4) return false;
			Double x = values.GetItem(0), y = values.GetItem(1), z = values.GetItem(2);
			Double length = Math_Sqrt(x*x + y*y + z*z);
			if (length == 0 || Math::IsInfinity(length)) return false;
			x /= length; y /= length; z /= length;
			Double angle = values.GetItem(3) * Math::PI / 180.0;
			Double c = Math_Cos(angle), s = Math_Sin(angle), t = 1 - c;
			out.v[0] = t*x*x+c; out.v[1] = t*x*y-s*z; out.v[2] = t*x*z+s*y;
			out.v[4] = t*x*y+s*z; out.v[5] = t*y*y+c; out.v[6] = t*y*z-s*x;
			out.v[8] = t*x*z-s*y; out.v[9] = t*y*z+s*x; out.v[10] = t*z*z+c;
			return true;
		}

		Bool SceneNode(NN<Node> node, const Matrix &parent)
		{
			if (this->activeNodes.GetCount() >= 256 || this->activeNodes.IndexOf(node) != INVALID_INDEX || this->nextElement == 0xffffffff) return false;
			this->activeNodes.Add(node);
			UInt32 element = this->nextElement++;
			Matrix local;
			for (UIntOS i = 0; i < node->GetChildCnt(); i++)
			{
				NN<Node> child = node->GetChildNoCheck(i);
				if (IsNode(child, CSTR("matrix")) || IsNode(child, CSTR("translate")) ||
					IsNode(child, CSTR("rotate")) || IsNode(child, CSTR("scale")))
				{
					Matrix transform;
					if (!this->Transform(child, transform)) return false;
					local = local.Multiply(transform);
				}
				else if (IsNode(child, CSTR("skew")) || IsNode(child, CSTR("lookat")) || IsNode(child, CSTR("instance_controller"))) return false;
			}
			Matrix world = parent.Multiply(local);
			for (UIntOS i = 0; i < 16; i++) if (Math::IsNAN(world.v[i]) || Math::IsInfinity(world.v[i])) return false;
			for (UIntOS i = 0; i < node->GetChildCnt(); i++)
			{
				NN<Node> child = node->GetChildNoCheck(i);
				if (IsNode(child, CSTR("node")))
				{
					if (!this->SceneNode(child, world)) return false;
				}
				else if (IsNode(child, CSTR("instance_geometry")))
				{
					if (!this->Geometry(child, world, element)) return false;
				}
				else if (IsNode(child, CSTR("instance_node")))
				{
					NN<Node> referenced;
					NN<Text::String> ref;
					if (!Attr(child, CSTR("url")).SetTo(ref) ||
						!this->LibraryItem(CSTR("library_nodes"), CSTR("node"), ref).SetTo(referenced) ||
						!this->SceneNode(referenced, world)) return false;
				}
			}
			this->activeNodes.Pop();
			return true;
		}

	public:
		DAEReader(NN<Node> root, NN<Math::Model3D> model, Optional<IO::PackageFile> package, Optional<Parser::ParserList> parsers) :
			root(root), model(model), package(package), parsers(parsers), nextElement(0) {}
		~DAEReader() { this->textures.DeleteAll(); }

		Bool Parse()
		{
			Matrix transform;
			NN<Node> asset, unit, axis;
			if (Child(this->root, CSTR("asset")).SetTo(asset))
			{
				if (Child(asset, CSTR("unit")).SetTo(unit))
				{
					NN<Text::String> meter;
					Double scale;
					if (Attr(unit, CSTR("meter")).SetTo(meter))
					{
						if (!ParseDouble(meter->v, scale) || scale <= 0) return false;
						transform.v[0] = transform.v[5] = transform.v[10] = scale;
					}
				}
				if (Child(asset, CSTR("up_axis")).SetTo(axis))
				{
					Text::StringBuilderUTF8 text;
					axis->GetInnerText(text); text.Trim();
					Matrix rotation;
					if (text.Equals(CSTR("Y_UP")))
					{
						rotation.v[5] = 0; rotation.v[6] = -1; rotation.v[9] = 1; rotation.v[10] = 0;
					}
					else if (text.Equals(CSTR("X_UP")))
					{
						rotation.v[0] = 0; rotation.v[2] = -1; rotation.v[8] = 1; rotation.v[10] = 0;
					}
					else if (!text.Equals(CSTR("Z_UP"))) return false;
					transform = transform.Multiply(rotation);
				}
				else
				{
					Matrix rotation;
					rotation.v[5] = 0; rotation.v[6] = -1; rotation.v[9] = 1; rotation.v[10] = 0;
					transform = transform.Multiply(rotation);
				}
			}
			else
			{
				transform.v[5] = 0; transform.v[6] = -1; transform.v[9] = 1; transform.v[10] = 0;
			}
			NN<Node> scene, instance, visual;
			NN<Text::String> ref;
			if (!Child(this->root, CSTR("scene")).SetTo(scene) ||
				!Child(scene, CSTR("instance_visual_scene")).SetTo(instance) ||
				!Attr(instance, CSTR("url")).SetTo(ref) ||
				!this->LibraryItem(CSTR("library_visual_scenes"), CSTR("visual_scene"), ref).SetTo(visual)) return false;
			for (UIntOS i = 0; i < visual->GetChildCnt(); i++)
			{
				NN<Node> node = visual->GetChildNoCheck(i);
				if (IsNode(node, CSTR("node")) && !this->SceneNode(node, transform)) return false;
			}
			return this->model->GetCount() != 0;
		}
	};
}

Parser::FileParser::DAEParser::DAEParser()
{
	this->parsers = nullptr;
}

Parser::FileParser::DAEParser::~DAEParser()
{
}

Int32 Parser::FileParser::DAEParser::GetName()
{
	return *(Int32*)"DAEP";
}

void Parser::FileParser::DAEParser::SetParserList(Optional<Parser::ParserList> parsers)
{
	this->parsers = parsers;
}

void Parser::FileParser::DAEParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::Model3D)
		selector->AddFilter(CSTR("*.dae"), CSTR("COLLADA 3D Model"));
}

IO::ParserType Parser::FileParser::DAEParser::GetParserType()
{
	return IO::ParserType::Model3D;
}

Optional<IO::ParsedObject> Parser::FileParser::DAEParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	if ((targetType != IO::ParserType::Unknown && targetType != IO::ParserType::Model3D) ||
		!fd->GetFullName()->EndsWithICase(UTF8STRC(".dae"))) return nullptr;
	if (fd->GetDataSize() == 0 || fd->GetDataSize() > 536870912) return nullptr;
	Node document(Node::NodeType::Document);
	NN<Node> root;
	if (!ReadXML(fd, document) || !Child(document, CSTR("COLLADA")).SetTo(root))
	{
		printf("DAEParser: invalid COLLADA XML: %s\n", fd->GetFullName()->v.Ptr());
		return nullptr;
	}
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
		DAEReader reader(root, model, pkgFile, this->parsers);
		ok = reader.Parse();
	}
	dirPkg.Delete();
	if (!ok)
	{
		printf("DAEParser: invalid or unsupported COLLADA: %s\n", fd->GetFullName()->v.Ptr());
		model.Delete();
		return nullptr;
	}
	return model;
}
