#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Data/ArrayListNN.hpp"
#include "Data/ArrayListNative.hpp"
#include "Data/ByteBuffer.h"
#include "Data/Compress/DracoDecoder.h"
#include "IO/DirectoryPackage.h"
#include "IO/Path.h"
#include "IO/StmData/MemoryDataRef.h"
#include "Math/Model3D.h"
#include "Media/ImageList.h"
#include "Media/KTX2Decoder.h"
#include "Parser/FileParser/GLTFParser.h"
#include "Parser/ParserList.h"
#include "Text/JSON.h"
#include "Text/TextBinEnc/Base64Enc.h"
#include "Text/TextBinEnc/URIEncoding.h"

namespace
{
	struct GLTFMatrix
	{
		Double v[16];

		GLTFMatrix()
		{
			for (UIntOS i = 0; i < 16; i++) this->v[i] = (i % 5 == 0) ? 1 : 0;
		}

		GLTFMatrix Multiply(const GLTFMatrix &b) const
		{
			GLTFMatrix result;
			for (UIntOS c = 0; c < 4; c++)
				for (UIntOS r = 0; r < 4; r++)
				{
					result.v[c * 4 + r] = 0;
					for (UIntOS k = 0; k < 4; k++)
						result.v[c * 4 + r] += this->v[k * 4 + r] * b.v[c * 4 + k];
				}
			return result;
		}

		Math::Vector3D Transform(Double x, Double y, Double z) const
		{
			return Math::Vector3D(v[0] * x + v[4] * y + v[8] * z + v[12],
				v[1] * x + v[5] * y + v[9] * z + v[13],
				v[2] * x + v[6] * y + v[10] * z + v[14]);
		}
	};

	struct GLTFAccessor
	{
		NN<Data::ByteBuffer> buffer;
		UIntOS offset;
		UIntOS stride;
		UIntOS count;
		Int32 component;
		Bool normalized;

		GLTFAccessor(NN<Data::ByteBuffer> buffer) : buffer(buffer), offset(0), stride(0), count(0), component(0), normalized(false) {}
	};

	static Bool GLTFUInt(NN<Text::JSONObject> obj, Text::CStringNN key, UIntOS defaultVal, OutParam<UIntOS> result)
	{
		NN<Text::JSONBase> value;
		Int64 n;
		if (!obj->GetObjectValue(key).SetTo(value))
		{
			result.Set(defaultVal);
			return true;
		}
		if ((value->GetType() != Text::JSONType::INT32 && value->GetType() != Text::JSONType::INT64 && value->GetType() != Text::JSONType::Number) ||
			!value->GetAsInt64(n) || n < 0 || (UInt64)n > (UInt64)(UIntOS)-1) return false;
		result.Set((UIntOS)n);
		return true;
	}

	static Optional<Data::ByteBuffer> GLTFDataURI(NN<Text::String> uri)
	{
		UIntOS comma = uri->IndexOf(',');
		if (!uri->StartsWith(UTF8STRC("data:")) || comma == INVALID_INDEX || comma < 7 ||
			!Text::StrEqualsC(&uri->v[comma - 7], 7, UTF8STRC(";base64"))) return nullptr;
		Text::CStringNN encoded(&uri->v[comma + 1], uri->leng - comma - 1);
		if (encoded.leng % 4 != 0 || encoded.leng > 715827884) return nullptr;
		UIntOS padding = 0;
		if (encoded.leng && encoded.v[encoded.leng - 1] == '=') padding++;
		if (encoded.leng > 1 && encoded.v[encoded.leng - 2] == '=') padding++;
		for (UIntOS i = 0; i < encoded.leng - padding; i++)
		{
			UTF8Char c = encoded.v[i];
			if (!((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '+' || c == '/')) return nullptr;
		}
		UIntOS length = encoded.leng / 4 * 3 - padding;
		NN<Data::ByteBuffer> result;
		NEW_CLASSNN(result, Data::ByteBuffer(length));
		Text::TextBinEnc::Base64Enc b64;
		if (b64.DecodeBin(encoded, result->Arr()) != length)
		{
			result.Delete();
			return nullptr;
		}
		return result;
	}

	static Bool GLTFNumberArray(NN<Text::JSONObject> obj, Text::CStringNN key, UnsafeArray<Double> values, UIntOS count)
	{
		NN<Text::JSONBase> value;
		if (!obj->GetObjectValue(key).SetTo(value)) return true;
		NN<Text::JSONArray> array;
		if (!obj->GetObjectArray(key).SetTo(array) || array->GetArrayLength() != count) return false;
		for (UIntOS i = 0; i < count; i++)
		{
			if (!array->GetArrayValue(i).SetTo(value) ||
				(value->GetType() != Text::JSONType::INT32 && value->GetType() != Text::JSONType::INT64 && value->GetType() != Text::JSONType::Number) ||
				!value->GetAsDouble(values[i]) || Math::IsNAN(values[i]) || Math::IsInfinity(values[i])) return false;
		}
		return true;
	}

	class GLTFReader
	{
	private:
		NN<Text::JSONObject> root;
		NN<Math::Model3D> model;
		Optional<IO::PackageFile> package;
		Optional<Parser::ParserList> parsers;
		Optional<IO::StreamData> binary;
		Data::ArrayListNN<Data::ByteBuffer> buffers;
		Data::ArrayListNative<UIntOS> textureIndices;
		Data::ArrayListNative<UIntOS> activeNodes;
		Data::ArrayListNative<UIntOS> visitedNodes;

		Optional<Text::JSONObject> GetObject(Text::CStringNN arrayName, UIntOS index)
		{
			NN<Text::JSONArray> array;
			if (!this->root->GetObjectArray(arrayName).SetTo(array) || index >= array->GetArrayLength()) return nullptr;
			return array->GetArrayObject(index);
		}

		Optional<IO::StreamData> OpenURI(NN<Text::String> uri)
		{
			NN<IO::PackageFile> pkg;
			if (!this->package.SetTo(pkg) || uri->leng > 4096) return nullptr;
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
						if (!((h >= '0' && h <= '9') || (h >= 'A' && h <= 'F') || (h >= 'a' && h <= 'f'))) return nullptr;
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

		Bool LoadBuffers()
		{
			NN<Text::JSONArray> array;
			if (!this->root->GetObjectArray(CSTR("buffers")).SetTo(array)) return false;
			for (UIntOS i = 0; i < array->GetArrayLength(); i++)
			{
				NN<Text::JSONObject> obj;
				NN<Text::String> uri;
				UIntOS length;
				if (!array->GetArrayObject(i).SetTo(obj) ||
					!GLTFUInt(obj, CSTR("byteLength"), INVALID_INDEX, length) || length == INVALID_INDEX || length > 536870912)
					return false;
				NN<Data::ByteBuffer> data;
				if (obj->GetObjectValue(CSTR("uri")).IsNull())
				{
					NN<IO::StreamData> stream;
					if (i != 0 || !this->binary.SetTo(stream) || length > stream->GetDataSize() ||
						stream->GetDataSize() - length > 3) return false;
					NEW_CLASSNN(data, Data::ByteBuffer(length));
					this->buffers.Add(data);
					if (stream->GetRealData(0, length, Data::ByteArray(data->Arr(), length)) != length) return false;
				}
				else if (!obj->GetObjectString(CSTR("uri")).SetTo(uri))
				{
					return false;
				}
				else if (uri->StartsWith(UTF8STRC("data:")))
				{
					if (!GLTFDataURI(uri).SetTo(data)) return false;
					this->buffers.Add(data);
					if (data->GetSize() != length) return false;
				}
				else
				{
					NEW_CLASSNN(data, Data::ByteBuffer(length));
					this->buffers.Add(data);
					NN<IO::StreamData> stream;
					if (!this->OpenURI(uri).SetTo(stream)) return false;
					Bool ok = stream->GetDataSize() >= length && stream->GetRealData(0, length, Data::ByteArray(data->Arr(), length)) == length;
					stream.Delete();
					if (!ok) return false;
				}
			}
			return true;
		}

		Bool GetAccessor(UIntOS index, Text::CStringNN type, UIntOS components, GLTFAccessor &out)
		{
			NN<Text::JSONObject> acc;
			NN<Text::JSONObject> view;
			NN<Text::String> accType;
			UIntOS viewIndex, bufferIndex, viewOffset, viewLength, accOffset, count, component, stride;
			if (!this->GetObject(CSTR("accessors"), index).SetTo(acc) ||
				acc->GetObjectValue(CSTR("sparse")).NotNull() ||
				!acc->GetObjectString(CSTR("type")).SetTo(accType) || !accType->Equals(type) ||
				!GLTFUInt(acc, CSTR("bufferView"), INVALID_INDEX, viewIndex) ||
				!GLTFUInt(acc, CSTR("byteOffset"), 0, accOffset) ||
				!GLTFUInt(acc, CSTR("count"), INVALID_INDEX, count) || count == INVALID_INDEX ||
				!GLTFUInt(acc, CSTR("componentType"), 0, component) ||
				!this->GetObject(CSTR("bufferViews"), viewIndex).SetTo(view) ||
				!GLTFUInt(view, CSTR("buffer"), INVALID_INDEX, bufferIndex) ||
				!GLTFUInt(view, CSTR("byteOffset"), 0, viewOffset) ||
				!GLTFUInt(view, CSTR("byteLength"), INVALID_INDEX, viewLength) ||
				!this->buffers.GetItem(bufferIndex).SetTo(out.buffer)) return false;
			UIntOS componentSize = component == 5121 ? 1 : (component == 5123 ? 2 : (component == 5125 || component == 5126 ? 4 : 0));
			if (componentSize == 0) return false;
			UIntOS elementSize = componentSize * components;
			if (!GLTFUInt(view, CSTR("byteStride"), elementSize, stride) || stride < elementSize ||
				viewOffset > out.buffer->GetSize() || viewLength > out.buffer->GetSize() - viewOffset ||
				accOffset > viewLength || (count > 0 && (elementSize > viewLength - accOffset ||
				count - 1 > (viewLength - accOffset - elementSize) / stride))) return false;
			out.offset = viewOffset + accOffset;
			out.stride = stride;
			out.count = count;
			out.component = (Int32)component;
			out.normalized = acc->GetObjectBool(CSTR("normalized"));
			return true;
		}

		Double Component(const GLTFAccessor &acc, UIntOS index, UIntOS component)
		{
			UIntOS size = acc.component == 5121 ? 1 : (acc.component == 5123 ? 2 : 4);
			UnsafeArray<const UInt8> p = acc.buffer->Arr() + acc.offset + index * acc.stride + component * size;
			if (acc.component == 5126) return ReadLFloat(p.Ptr());
			UInt32 value = acc.component == 5121 ? p[0] : (acc.component == 5123 ? ReadLUInt16(p.Ptr()) : ReadLUInt32(p.Ptr()));
			if (acc.normalized && acc.component == 5121) return value / 255.0;
			if (acc.normalized && acc.component == 5123) return value / 65535.0;
			return (Double)value;
		}

		Bool GetBufferView(UIntOS index, OutParam<Data::ByteArrayR> data)
		{
			NN<Text::JSONObject> view;
			NN<Data::ByteBuffer> buffer;
			UIntOS bufferIndex, offset, length;
			if (!this->GetObject(CSTR("bufferViews"), index).SetTo(view) ||
				!GLTFUInt(view, CSTR("buffer"), INVALID_INDEX, bufferIndex) ||
				!GLTFUInt(view, CSTR("byteOffset"), 0, offset) ||
				!GLTFUInt(view, CSTR("byteLength"), INVALID_INDEX, length) ||
				!this->buffers.GetItem(bufferIndex).SetTo(buffer) ||
				offset > buffer->GetSize() || length > buffer->GetSize() - offset) return false;
			data.Set(buffer->SubArray(offset, length));
			return true;
		}

		Bool GetDecodedAccessor(UIntOS index, Text::CStringNN type, UIntOS components, NN<Data::ByteBuffer> buffer, GLTFAccessor &out)
		{
			NN<Text::JSONObject> acc;
			NN<Text::String> accType;
			UIntOS count, component;
			if (!this->GetObject(CSTR("accessors"), index).SetTo(acc) ||
				acc->GetObjectValue(CSTR("sparse")).NotNull() ||
				!acc->GetObjectString(CSTR("type")).SetTo(accType) || !accType->Equals(type) ||
				!GLTFUInt(acc, CSTR("count"), INVALID_INDEX, count) || count == INVALID_INDEX ||
				!GLTFUInt(acc, CSTR("componentType"), 0, component)) return false;
			Bool normalized = acc->GetObjectBool(CSTR("normalized"));
			if (type.Equals(CSTR("SCALAR")))
			{
				if ((component != 5121 && component != 5123 && component != 5125) || normalized) return false;
				out.component = 5125;
			}
			else
			{
				if (!((component == 5126 && !normalized) ||
					(components == 2 && (component == 5121 || component == 5123) && normalized))) return false;
				out.component = 5126;
			}
			out.buffer = buffer;
			out.offset = 0;
			out.stride = components * 4;
			out.count = buffer->GetSize() / out.stride;
			if (out.count != count)
			{
				printf("GLTFParser: Draco accessor %llu declares %llu entries, decoded %llu; using decoded topology\n",
					(unsigned long long)index, (unsigned long long)count, (unsigned long long)out.count);
			}
			out.normalized = false;
			return true;
		}

		Optional<Media::RasterImage> ParseImage(NN<IO::StreamData> stream, Optional<Parser::ParserList> parsers)
		{
			UInt8 header[12];
			if (stream->GetRealData(0, sizeof(header), BYTEARR(header)) == sizeof(header) &&
				ReadLUInt32(header) == 0x58544bab && ReadLUInt32(&header[4]) == 0xbb303220 && ReadLUInt32(&header[8]) == 0x0a1a0a0d)
			{
				UInt64 length = stream->GetDataSize();
				if (length > 536870912) return nullptr;
				Data::ByteBuffer data((UIntOS)length);
				if (stream->GetRealData(0, (UIntOS)length, data) != length) return nullptr;
				return Optional<Media::RasterImage>::ConvertFrom(Media::KTX2Decoder::Decode(data.AsByteArray()));
			}
			NN<Parser::ParserList> parserList;
			if (!parsers.SetTo(parserList)) return nullptr;
			Optional<Media::RasterImage> image = nullptr;
			NN<Media::ImageList> images;
			if (Optional<Media::ImageList>::ConvertFrom(parserList->ParseFileType(stream, IO::ParserType::ImageList)).SetTo(images))
			{
				NN<Media::Image> img;
				if (images->GetImage2(0, nullptr).SetTo(img) && img->GetImageType() == Media::ImageType::Raster)
				{
					image = NN<Media::RasterImage>::ConvertFrom(img);
					images->RemoveImage(0, false);
				}
				images.Delete();
			}
			return image;
		}

		UIntOS LoadTexture(UIntOS textureIndex)
		{
			if (textureIndex >= this->textureIndices.GetCount()) return INVALID_INDEX;
			UIntOS result = this->textureIndices.GetItem(textureIndex);
			if (result != INVALID_INDEX) return result;
			NN<Text::JSONObject> texture;
			NN<Text::JSONObject> imageObj;
			NN<Text::String> uri = this->model->GetSourceNameObj();
			UIntOS source, samplerIndex;
			if (!this->GetObject(CSTR("textures"), textureIndex).SetTo(texture) ||
				!GLTFUInt(texture, CSTR("source"), INVALID_INDEX, source) ||
				!GLTFUInt(texture, CSTR("sampler"), INVALID_INDEX, samplerIndex)) return INVALID_INDEX;
			Bool isKTX2 = false;
			NN<Text::JSONObject> extensions;
			NN<Text::JSONObject> basis;
			if (texture->GetObjectValue(CSTR("extensions")).NotNull())
			{
				if (!texture->GetObjectObject(CSTR("extensions")).SetTo(extensions)) return INVALID_INDEX;
				if (extensions->GetObjectValue(CSTR("KHR_texture_basisu")).NotNull())
				{
					if (!extensions->GetObjectObject(CSTR("KHR_texture_basisu")).SetTo(basis) ||
						!GLTFUInt(basis, CSTR("source"), INVALID_INDEX, source)) return INVALID_INDEX;
					isKTX2 = true;
				}
			}
			if (!this->GetObject(CSTR("images"), source).SetTo(imageObj)) return INVALID_INDEX;
			NN<Text::String> mime;
			if (imageObj->GetObjectString(CSTR("mimeType")).SetTo(mime) && mime->Equals(CSTR("image/ktx2"))) isKTX2 = true;
			Bool hasURI = imageObj->GetObjectString(CSTR("uri")).SetTo(uri);
			UIntOS viewIndex;
			if (!GLTFUInt(imageObj, CSTR("bufferView"), INVALID_INDEX, viewIndex) ||
				(hasURI == (viewIndex != INVALID_INDEX))) return INVALID_INDEX;
			Bool repeatU = true;
			Bool repeatV = true;
			if (samplerIndex != INVALID_INDEX)
			{
				NN<Text::JSONObject> sampler;
				UIntOS wrapU, wrapV;
				if (!this->GetObject(CSTR("samplers"), samplerIndex).SetTo(sampler) ||
					!GLTFUInt(sampler, CSTR("wrapS"), 10497, wrapU) ||
					!GLTFUInt(sampler, CSTR("wrapT"), 10497, wrapV) ||
					(wrapU != 10497 && wrapU != 33071) || (wrapV != 10497 && wrapV != 33071)) return INVALID_INDEX;
				repeatU = wrapU == 10497;
				repeatV = wrapV == 10497;
			}
			Optional<Media::RasterImage> image = nullptr;
			Math::Model3D::TextureStatus status;
			if (this->parsers.IsNull() && !isKTX2)
				status = Math::Model3D::TextureStatus::NoParser;
			else
			{
				NN<IO::StreamData> stream;
				if (hasURI && uri->StartsWith(UTF8STRC("data:")))
				{
					NN<Data::ByteBuffer> data;
					if (!GLTFDataURI(uri).SetTo(data)) return INVALID_INDEX;
					IO::StmData::MemoryDataRef memory(data->Arr(), data->GetSize());
					memory.SetFullName(uri->StartsWith(UTF8STRC("data:image/png;")) ? CSTR("image.png") : CSTR("image.jpg"));
					image = this->ParseImage(memory, this->parsers);
					data.Delete();
					status = image.NotNull() ? Math::Model3D::TextureStatus::Loaded : Math::Model3D::TextureStatus::DecodeFailed;
				}
				else if (!hasURI)
				{
					Data::ByteArrayR data = this->buffers.GetItemNoCheck(0)->SubArray(0, 0);
					if (!imageObj->GetObjectString(CSTR("mimeType")).SetTo(mime) ||
						(!mime->Equals(CSTR("image/png")) && !mime->Equals(CSTR("image/jpeg")) && !mime->Equals(CSTR("image/ktx2"))) ||
						!this->GetBufferView(viewIndex, data)) return INVALID_INDEX;
					IO::StmData::MemoryDataRef memory(data);
					memory.SetFullName(isKTX2 ? CSTR("image.ktx2") : (mime->Equals(CSTR("image/png")) ? CSTR("image.png") : CSTR("image.jpg")));
					image = this->ParseImage(memory, this->parsers);
					status = image.NotNull() ? Math::Model3D::TextureStatus::Loaded : Math::Model3D::TextureStatus::DecodeFailed;
				}
				else if (!this->OpenURI(uri).SetTo(stream))
					status = Math::Model3D::TextureStatus::NotFound;
				else
				{
					image = this->ParseImage(stream, this->parsers);
					stream.Delete();
					status = image.NotNull() ? Math::Model3D::TextureStatus::Loaded : Math::Model3D::TextureStatus::DecodeFailed;
				}
			}
			Text::CStringNN name = hasURI && !uri->StartsWith(UTF8STRC("data:")) ? uri->ToCString() : CSTR("embedded image");
			result = this->model->AddTexture(name, image, status, repeatU, repeatV);
			this->textureIndices.SetItem(textureIndex, result);
			return result;
		}

		Bool ParseMesh(UIntOS meshIndex, UIntOS nodeIndex, const GLTFMatrix &matrix)
		{
			NN<Text::JSONObject> mesh;
			NN<Text::JSONArray> primitives;
			if (!this->GetObject(CSTR("meshes"), meshIndex).SetTo(mesh) || !mesh->GetObjectArray(CSTR("primitives")).SetTo(primitives) ||
				this->buffers.GetCount() == 0 || nodeIndex > 0xffffffff) return false;
			for (UIntOS i = 0; i < primitives->GetArrayLength(); i++)
			{
				NN<Text::JSONObject> primitive;
				NN<Text::JSONObject> attrs;
				UIntOS mode, positionIndex, uvIndex, indicesIndex, materialIndex;
				if (!primitives->GetArrayObject(i).SetTo(primitive) ||
					!GLTFUInt(primitive, CSTR("mode"), 4, mode) || (mode != 4 && mode != 5 && mode != 6) ||
					!primitive->GetObjectObject(CSTR("attributes")).SetTo(attrs) ||
					!GLTFUInt(attrs, CSTR("POSITION"), INVALID_INDEX, positionIndex) ||
					!GLTFUInt(attrs, CSTR("TEXCOORD_0"), INVALID_INDEX, uvIndex) ||
					!GLTFUInt(primitive, CSTR("indices"), INVALID_INDEX, indicesIndex) ||
					!GLTFUInt(primitive, CSTR("material"), INVALID_INDEX, materialIndex) ||
					primitive->GetObjectValue(CSTR("targets")).NotNull()) return false;
				GLTFAccessor position(this->buffers.GetItemNoCheck(0));
				GLTFAccessor uv(this->buffers.GetItemNoCheck(0));
				GLTFAccessor indices(this->buffers.GetItemNoCheck(0));
				Bool hasUV = uvIndex != INVALID_INDEX;
				Data::ByteBuffer decodedPositions;
				Data::ByteBuffer decodedUV;
				Data::ByteBuffer decodedIndices;
				NN<Text::JSONObject> extensions;
				NN<Text::JSONObject> draco;
				Bool compressed = primitive->GetObjectObject(CSTR("extensions")).SetTo(extensions) &&
					extensions->GetObjectValue(CSTR("KHR_draco_mesh_compression")).NotNull();
				if (compressed)
				{
					NN<Text::JSONObject> attributes;
					UIntOS viewIndex, positionId, uvId;
					Data::ByteArrayR data = this->buffers.GetItemNoCheck(0)->SubArray(0, 0);
					if (mode != 4 || indicesIndex == INVALID_INDEX ||
						!extensions->GetObjectObject(CSTR("KHR_draco_mesh_compression")).SetTo(draco) ||
						!draco->GetObjectObject(CSTR("attributes")).SetTo(attributes) ||
						!GLTFUInt(draco, CSTR("bufferView"), INVALID_INDEX, viewIndex) ||
						!GLTFUInt(attributes, CSTR("POSITION"), INVALID_INDEX, positionId) || positionId > 0xffffffff ||
						!GLTFUInt(attributes, CSTR("TEXCOORD_0"), 0, uvId) || uvId > 0xffffffff ||
						!this->GetBufferView(viewIndex, data) ||
						!Data::Compress::DracoDecoder::DecodeMesh(data, (UInt32)positionId, (UInt32)uvId, hasUV, decodedPositions, decodedUV, decodedIndices) ||
						!this->GetDecodedAccessor(positionIndex, CSTR("VEC3"), 3, decodedPositions, position) ||
						!this->GetDecodedAccessor(indicesIndex, CSTR("SCALAR"), 1, decodedIndices, indices) ||
						(hasUV && !this->GetDecodedAccessor(uvIndex, CSTR("VEC2"), 2, decodedUV, uv))) return false;
				}
				else
				{
					if (!this->GetAccessor(positionIndex, CSTR("VEC3"), 3, position) || position.component != 5126 || position.normalized ||
						(hasUV && (!this->GetAccessor(uvIndex, CSTR("VEC2"), 2, uv) ||
						!((uv.component == 5126 && !uv.normalized) || ((uv.component == 5121 || uv.component == 5123) && uv.normalized)))) ||
						(indicesIndex != INVALID_INDEX && (!this->GetAccessor(indicesIndex, CSTR("SCALAR"), 1, indices) ||
						indices.component == 5126 || indices.normalized))) return false;
				}
				if (hasUV && uv.count != position.count) return false;
				UIntOS count = indicesIndex == INVALID_INDEX ? position.count : indices.count;
				if ((mode == 4 && count % 3 != 0) || (mode != 4 && count < 3)) return false;
				UIntOS textureIndex = INVALID_INDEX;
				if (materialIndex != INVALID_INDEX)
				{
					NN<Text::JSONObject> material;
					NN<Text::JSONObject> pbr;
					NN<Text::JSONObject> tex;
					if (!this->GetObject(CSTR("materials"), materialIndex).SetTo(material)) return false;
					if (material->GetObjectObject(CSTR("pbrMetallicRoughness")).SetTo(pbr) && pbr->GetObjectObject(CSTR("baseColorTexture")).SetTo(tex))
					{
						UIntOS id, coord;
						if (!GLTFUInt(tex, CSTR("index"), INVALID_INDEX, id) || !GLTFUInt(tex, CSTR("texCoord"), 0, coord) || coord != 0 ||
							tex->GetObjectValue(CSTR("extensions")).NotNull() || !hasUV ||
							(textureIndex = this->LoadTexture(id)) == INVALID_INDEX) return false;
					}
				}
				UIntOS triangleCount = mode == 4 ? count / 3 : count - 2;
				for (UIntOS j = 0; j < triangleCount; j++)
				{
					Math::Vector3D points[3];
					Math::Model3D::TriangleTexture triTex = {};
					triTex.textureIndex = textureIndex;
					triTex.hasUV = hasUV;
					for (UIntOS k = 0; k < 3; k++)
					{
						UIntOS offset = mode == 4 ? j * 3 + k : (mode == 6 ? (k == 0 ? 0 : j + k) :
							((j & 1) != 0 && k < 2 ? j + 1 - k : j + k));
						UIntOS index = indicesIndex == INVALID_INDEX ? offset : (UIntOS)this->Component(indices, offset, 0);
						if (index >= position.count) return false;
						Double x = this->Component(position, index, 0), y = this->Component(position, index, 1), z = this->Component(position, index, 2);
						if (Math::IsNAN(x) || Math::IsNAN(y) || Math::IsNAN(z) || Math::IsInfinity(x) || Math::IsInfinity(y) || Math::IsInfinity(z)) return false;
						points[k] = matrix.Transform(x, y, z);
						if (Math::IsNAN(points[k].GetX()) || Math::IsNAN(points[k].GetY()) || Math::IsNAN(points[k].GetZ()) ||
							Math::IsInfinity(points[k].GetX()) || Math::IsInfinity(points[k].GetY()) || Math::IsInfinity(points[k].GetZ())) return false;
						if (hasUV)
						{
							Double u = this->Component(uv, index, 0), v = this->Component(uv, index, 1);
							if (Math::IsNAN(u) || Math::IsNAN(v) || Math::IsInfinity(u) || Math::IsInfinity(v)) return false;
							triTex.uv[k] = Math::Coord2DDbl(u, 1.0 - v);
						}
					}
					this->model->AddTriangle(points[0], points[1], points[2], (UInt32)nodeIndex, triTex);
				}
			}
			return true;
		}

		Bool ParseNode(UIntOS index, const GLTFMatrix &parent)
		{
			NN<Text::JSONObject> node;
			if (!this->GetObject(CSTR("nodes"), index).SetTo(node) || this->activeNodes.IndexOf(index) != INVALID_INDEX || this->activeNodes.GetCount() >= 256 ||
				this->visitedNodes.IndexOf(index) != INVALID_INDEX || node->GetObjectValue(CSTR("skin")).NotNull()) return false;
			this->visitedNodes.Add(index);
			GLTFMatrix local;
			if (node->GetObjectValue(CSTR("matrix")).NotNull())
			{
				if (!GLTFNumberArray(node, CSTR("matrix"), local.v, 16) || node->GetObjectValue(CSTR("translation")).NotNull() ||
					node->GetObjectValue(CSTR("rotation")).NotNull() || node->GetObjectValue(CSTR("scale")).NotNull()) return false;
			}
			else
			{
				Double t[3] = {0, 0, 0}, s[3] = {1, 1, 1}, q[4] = {0, 0, 0, 1};
				if (!GLTFNumberArray(node, CSTR("translation"), t, 3) || !GLTFNumberArray(node, CSTR("scale"), s, 3) ||
					!GLTFNumberArray(node, CSTR("rotation"), q, 4)) return false;
				Double x = q[0], y = q[1], z = q[2], w = q[3];
				local.v[0] = (1 - 2 * (y*y + z*z)) * s[0]; local.v[1] = 2 * (x*y + z*w) * s[0]; local.v[2] = 2 * (x*z - y*w) * s[0];
				local.v[4] = 2 * (x*y - z*w) * s[1]; local.v[5] = (1 - 2 * (x*x + z*z)) * s[1]; local.v[6] = 2 * (y*z + x*w) * s[1];
				local.v[8] = 2 * (x*z + y*w) * s[2]; local.v[9] = 2 * (y*z - x*w) * s[2]; local.v[10] = (1 - 2 * (x*x + y*y)) * s[2];
				local.v[12] = t[0]; local.v[13] = t[1]; local.v[14] = t[2];
			}
			GLTFMatrix world = parent.Multiply(local);
			for (UIntOS i = 0; i < 16; i++)
				if (Math::IsNAN(world.v[i]) || Math::IsInfinity(world.v[i])) return false;
			UIntOS mesh;
			if (!GLTFUInt(node, CSTR("mesh"), INVALID_INDEX, mesh) || (mesh != INVALID_INDEX && !this->ParseMesh(mesh, index, world))) return false;
			this->activeNodes.Add(index);
			NN<Text::JSONArray> children;
			if (node->GetObjectValue(CSTR("children")).NotNull())
			{
				if (!node->GetObjectArray(CSTR("children")).SetTo(children)) return false;
				for (UIntOS i = 0; i < children->GetArrayLength(); i++)
				{
					NN<Text::JSONBase> value;
					Int64 child;
					if (!children->GetArrayValue(i).SetTo(value) || !value->GetAsInt64(child) || child < 0 ||
						(UInt64)child > (UInt64)(UIntOS)-1 || !this->ParseNode((UIntOS)child, world)) return false;
				}
			}
			this->activeNodes.RemoveAt(this->activeNodes.GetCount() - 1);
			return true;
		}

	public:
		GLTFReader(NN<Text::JSONObject> root, NN<Math::Model3D> model, Optional<IO::PackageFile> package, Optional<Parser::ParserList> parsers, Optional<IO::StreamData> binary) : root(root), model(model), package(package), parsers(parsers), binary(binary) {}

		~GLTFReader()
		{
			this->buffers.DeleteAll();
		}

		Bool Parse()
		{
			NN<Text::JSONObject> asset;
			NN<Text::String> version;
			NN<Text::String> minVersion;
			NN<Text::JSONArray> textures;
			NN<Text::JSONArray> scenes;
			NN<Text::JSONArray> extensions;
			UIntOS sceneIndex;
			if (!this->root->GetObjectObject(CSTR("asset")).SetTo(asset) || !asset->GetObjectString(CSTR("version")).SetTo(version) ||
				!version->Equals(CSTR("2.0")) ||
				(asset->GetObjectValue(CSTR("minVersion")).NotNull() &&
				(!asset->GetObjectString(CSTR("minVersion")).SetTo(minVersion) || !minVersion->Equals(CSTR("2.0")))) ||
				!this->root->GetObjectArray(CSTR("scenes")).SetTo(scenes) ||
				!GLTFUInt(this->root, CSTR("scene"), 0, sceneIndex) || sceneIndex >= scenes->GetArrayLength()) return false;
			if (this->root->GetObjectValue(CSTR("extensionsRequired")).NotNull())
			{
				if (!this->root->GetObjectArray(CSTR("extensionsRequired")).SetTo(extensions)) return false;
				for (UIntOS i = 0; i < extensions->GetArrayLength(); i++)
				{
					NN<Text::String> extension;
					if (!extensions->GetArrayString(i).SetTo(extension)) return false;
					// Model3D renders base-color textures without lighting.
					if (!extension->Equals(CSTR("KHR_materials_unlit")) &&
						!extension->Equals(CSTR("KHR_draco_mesh_compression")) && !extension->Equals(CSTR("KHR_texture_basisu")))
					{
						printf("GLTFParser: unsupported required extension: %s\n", extension->v.Ptr());
						return false;
					}
				}
			}
			if (!this->LoadBuffers()) return false;
			if (this->root->GetObjectArray(CSTR("textures")).SetTo(textures))
				for (UIntOS i = 0; i < textures->GetArrayLength(); i++) this->textureIndices.Add(INVALID_INDEX);
			NN<Text::JSONObject> scene;
			NN<Text::JSONArray> nodes;
			if (!scenes->GetArrayObject(sceneIndex).SetTo(scene) || !scene->GetObjectArray(CSTR("nodes")).SetTo(nodes)) return false;
			GLTFMatrix identity;
			// glTF is Y-up; Model3D's viewer uses Z-up coordinates.
			identity.v[5] = 0;
			identity.v[6] = 1;
			identity.v[9] = -1;
			identity.v[10] = 0;
			for (UIntOS i = 0; i < nodes->GetArrayLength(); i++)
			{
				NN<Text::JSONBase> value;
				Int64 nodeIndex;
				if (!nodes->GetArrayValue(i).SetTo(value) || !value->GetAsInt64(nodeIndex) || nodeIndex < 0 ||
					(UInt64)nodeIndex > (UInt64)(UIntOS)-1 || !this->ParseNode((UIntOS)nodeIndex, identity)) return false;
			}
			return this->model->GetCount() != 0;
		}
	};
}

Parser::FileParser::GLTFParser::GLTFParser()
{
	this->parsers = nullptr;
}

Parser::FileParser::GLTFParser::~GLTFParser()
{
}

Int32 Parser::FileParser::GLTFParser::GetName()
{
	return *(Int32*)"GLTF";
}

void Parser::FileParser::GLTFParser::SetParserList(Optional<Parser::ParserList> parsers)
{
	this->parsers = parsers;
}

void Parser::FileParser::GLTFParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::Model3D)
	{
		selector->AddFilter(CSTR("*.gltf"), CSTR("glTF 2.0"));
		selector->AddFilter(CSTR("*.glb"), CSTR("Binary glTF 2.0"));
	}
}

IO::ParserType Parser::FileParser::GLTFParser::GetParserType()
{
	return IO::ParserType::Model3D;
}

Optional<IO::ParsedObject> Parser::FileParser::GLTFParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	Bool isGLB = hdr.GetSize() >= 4 && ReadLUInt32(&hdr[0]) == 0x46546c67;
	if ((targetType != IO::ParserType::Unknown && targetType != IO::ParserType::Model3D) ||
		(!isGLB && !fd->GetFullName()->EndsWithICase(UTF8STRC(".gltf")))) return nullptr;
	UInt64 size = fd->GetDataSize();
	if (size == 0 || size > 536870912) return nullptr;
	Data::ByteBuffer data((UIntOS)size);
	if (fd->GetRealData(0, (UIntOS)size, data) != size) return nullptr;
	UIntOS jsonOffset = 0;
	UIntOS jsonLength = (UIntOS)size;
	UIntOS binOffset = 0;
	UIntOS binLength = 0;
	if (isGLB)
	{
		if (size < 20 || ReadLUInt32(&data[4]) != 2 || ReadLUInt32(&data[8]) != size ||
			ReadLUInt32(&data[16]) != 0x4e4f534a) return nullptr;
		jsonOffset = 20;
		jsonLength = ReadLUInt32(&data[12]);
		if (jsonLength == 0 || jsonLength % 4 != 0 || jsonLength > size - jsonOffset) return nullptr;
		UIntOS offset = jsonOffset + jsonLength;
		while (offset < size)
		{
			if (size - offset < 8) return nullptr;
			UIntOS length = ReadLUInt32(&data[offset]);
			UInt32 type = ReadLUInt32(&data[offset + 4]);
			if (length % 4 != 0 || length > size - offset - 8 || type == 0x4e4f534a) return nullptr;
			if (type == 0x004e4942)
			{
				if (offset != jsonOffset + jsonLength) return nullptr;
				binOffset = offset + 8;
				binLength = length;
			}
			offset += 8 + length;
		}
	}
	IO::StmData::MemoryDataRef binary(data.SubArray(binOffset, binLength));
	NN<Text::JSONBase> json;
	if (!Text::JSONBase::ParseJSONBytesComplete(data.SubArray(jsonOffset, jsonLength)).SetTo(json)) return nullptr;
	if (json->GetType() != Text::JSONType::Object)
	{
		json->EndUse();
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
		GLTFReader reader(NN<Text::JSONObject>::ConvertFrom(json), model, pkgFile, this->parsers, binOffset == 0 ? Optional<IO::StreamData>(nullptr) : binary);
		ok = reader.Parse();
	}
	dirPkg.Delete();
	json->EndUse();
	if (!ok)
	{
		printf("GLTFParser: invalid or unsupported glTF: %s\n", fd->GetFullName()->v.Ptr());
		model.Delete();
		return nullptr;
	}
	return model;
}
