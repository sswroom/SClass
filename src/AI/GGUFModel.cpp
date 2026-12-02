#include "Stdafx.h"
#include "AI/GGUFModel.h"
#include "Core/ByteTool_C.h"
#include "Data/ByteBuffer.h"

namespace
{
	class GGUFReader
	{
	private:
		NN<IO::StreamData> data;
		UInt64 size;
		UInt64 pos;
		UInt64 bufferStart;
		UIntOS bufferSize;
		Data::ByteBuffer buffer;
	public:
		GGUFReader(NN<IO::StreamData> data) : data(data), size(data->GetDataSize()), pos(0), bufferStart(0), bufferSize(0), buffer(65536) {}

		UInt64 Position() const { return this->pos; }
		UInt64 Remaining() const { return this->size - this->pos; }
		Bool Skip(UInt64 n)
		{
			if (n > Remaining()) return false;
			this->pos += n;
			return true;
		}
		Bool Read(UInt8 *out, UIntOS n)
		{
			if (n > Remaining()) return false;
			while (n > 0)
			{
				if (this->pos < this->bufferStart || this->pos - this->bufferStart >= this->bufferSize)
				{
					this->bufferStart = this->pos;
					this->bufferSize = this->data->GetRealData(this->pos, this->buffer.GetSize(), this->buffer);
					if (this->bufferSize == 0) return false;
				}
				UIntOS index = (UIntOS)(this->pos - this->bufferStart);
				UIntOS count = this->bufferSize - index;
				if (count > n) count = n;
				MemCopyNO(out, &this->buffer[index], count);
				out += count;
				n -= count;
				this->pos += count;
			}
			return true;
		}
		Bool U32(UInt32 &v)
		{
			UInt8 b[4];
			if (!Read(b, 4)) return false;
			v = ReadLUInt32(b);
			return true;
		}
		Bool U64(UInt64 &v)
		{
			UInt8 b[8];
			if (!Read(b, 8)) return false;
			v = ReadLUInt64(b);
			return true;
		}
		Bool String(Text::StringBuilderUTF8 &out, UIntOS limit)
		{
			UInt64 len;
			if (!U64(len) || len > Remaining()) return false;
			UIntOS shown = len < limit ? (UIntOS)len : limit;
			UInt8 b[512];
			UIntOS left = shown;
			while (left)
			{
				UIntOS n = left < sizeof(b) ? left : sizeof(b);
				if (!Read(b, n)) return false;
				UIntOS i = 0;
				while (i < n)
				{
					if (b[i] == '\n') out.AppendC(UTF8STRC("\\n"));
					else if (b[i] == '\r') out.AppendC(UTF8STRC("\\r"));
					else if (b[i] == '\t') out.AppendC(UTF8STRC("\\t"));
					else if (b[i] < 32 || b[i] == 127) out.AppendC(UTF8STRC("?"));
					else out.AppendUTF8Char(b[i]);
					i++;
				}
				left -= n;
			}
			if (len > shown) out.AppendC(UTF8STRC("..."));
			return Skip(len - shown);
		}
		Bool SkipString()
		{
			UInt64 len;
			return U64(len) && Skip(len);
		}
	};

	UnsafeArray<const UTF8Char> TypeName(UInt32 type)
	{
		static const UnsafeArray<const UTF8Char> names[] = { U8STR("uint8"), U8STR("int8"), U8STR("uint16"), U8STR("int16"), U8STR("uint32"), U8STR("int32"), U8STR("float32"), U8STR("bool"), U8STR("string"), U8STR("array"), U8STR("uint64"), U8STR("int64"), U8STR("float64") };
		return type < 13 ? names[type] : U8STR("unknown");
	}

	UnsafeArray<const UTF8Char> TensorTypeName(UInt32 type)
	{
		switch (type)
		{
		case 0: return U8STR("F32");
		case 1: return U8STR("F16");
		case 2: return U8STR("Q4_0");
		case 3: return U8STR("Q4_1");
		case 6: return U8STR("Q5_0");
		case 7: return U8STR("Q5_1");
		case 8: return U8STR("Q8_0");
		case 9: return U8STR("Q8_1");
		case 10: return U8STR("Q2_K");
		case 11: return U8STR("Q3_K");
		case 12: return U8STR("Q4_K");
		case 13: return U8STR("Q5_K");
		case 14: return U8STR("Q6_K");
		case 15: return U8STR("Q8_K");
		default: return U8STR("unknown");
		}
	}

	Bool ReadValue(GGUFReader &r, UInt32 type, Text::StringBuilderUTF8 &out, UInt64 *uintValue)
	{
		UInt8 b[8];
		UIntOS size;
		switch (type)
		{
		case 0: case 1: case 7: size = 1; break;
		case 2: case 3: size = 2; break;
		case 4: case 5: case 6: size = 4; break;
		case 10: case 11: case 12: size = 8; break;
		case 8:
			out.AppendUTF8Char('"');
			if (!r.String(out, 512)) return false;
			out.AppendUTF8Char('"');
			return true;
		default: return false;
		}
		if (!r.Read(b, size)) return false;
		switch (type)
		{
		case 0: out.AppendU32(b[0]); break;
		case 1: out.AppendI32((Int8)b[0]); break;
		case 2: out.AppendU32(ReadLUInt16(b)); break;
		case 3: out.AppendI32(ReadLInt16(b)); break;
		case 4:
			if (uintValue) *uintValue = ReadLUInt32(b);
			out.AppendU32(ReadLUInt32(b));
			break;
		case 5: out.AppendI32(ReadLInt32(b)); break;
		case 6: out.AppendDouble(ReadLFloat(b)); break;
		case 7:
			if (b[0] > 1) return false;
			if (b[0]) out.AppendC(UTF8STRC("true")); else out.AppendC(UTF8STRC("false"));
			break;
		case 10: out.AppendU64(ReadLUInt64(b)); break;
		case 11: out.AppendI64(ReadLInt64(b)); break;
		case 12: out.AppendDouble(ReadLDouble(b)); break;
		default: return false;
		}
		return true;
	}
}

AI::GGUFModel::GGUFModel(NN<Text::String> sourceName) : IO::ParsedObject(sourceName), version(0), tensorCount(0), metadataCount(0), dataOffset(0)
{
}

AI::GGUFModel::~GGUFModel()
{
}

IO::ParserType AI::GGUFModel::GetParserType() const
{
	return IO::ParserType::GGUFModel;
}

Optional<AI::GGUFModel> AI::GGUFModel::Parse(NN<IO::StreamData> data)
{
	GGUFReader r(data);
	UInt8 magic[4];
	UInt32 version;
	UInt64 tensorCount;
	UInt64 metadataCount;
	if (!r.Read(magic, 4) || magic[0] != 'G' || magic[1] != 'G' || magic[2] != 'U' || magic[3] != 'F' ||
		!r.U32(version) || (version != 2 && version != 3) || !r.U64(tensorCount) || !r.U64(metadataCount) ||
		metadataCount > r.Remaining() / 12 || tensorCount > r.Remaining() / 24)
		return nullptr;
	NN<AI::GGUFModel> model;
	NEW_CLASSNN(model, AI::GGUFModel(data->GetFullFileName()));
	model->version = version;
	model->tensorCount = tensorCount;
	model->metadataCount = metadataCount;
	UInt64 alignment = 32;
	UInt64 maxOffset = 0;
	Bool valid = true;
	Bool metadataTruncated = false;
	Bool tensorTruncated = false;
	UInt64 i = 0;
	while (i < metadataCount && valid)
	{
		Text::StringBuilderUTF8 key;
		Text::StringBuilderUTF8 value;
		UInt32 type;
		UInt64 intValue = 0;
		if (!r.String(key, 1024) || !r.U32(type) || type > 12)
		{
			valid = false;
			break;
		}
		if (type == 9)
		{
			UInt32 elementType;
			UInt64 count;
			if (!r.U32(elementType) || elementType > 12 || elementType == 9 || !r.U64(count))
			{
				valid = false;
				break;
			}
			UInt64 minSize = elementType == 8 ? 8 : (elementType == 0 || elementType == 1 || elementType == 7 ? 1 : (elementType == 2 || elementType == 3 ? 2 : (elementType == 4 || elementType == 5 || elementType == 6 ? 4 : 8)));
			if (count > r.Remaining() / minSize) { valid = false; break; }
			value.AppendSlow(TypeName(elementType));
			value.AppendC(UTF8STRC("["))->AppendU64(count)->AppendC(UTF8STRC("] {"));
			UInt64 j = 0;
			while (j < count && valid)
			{
				if (j < 32)
				{
					if (j) value.AppendC(UTF8STRC(", "));
					valid = ReadValue(r, elementType, value, nullptr);
				}
				else if (elementType != 8 && elementType != 7)
				{
					valid = r.Skip((count - j) * minSize);
					break;
				}
				else if (elementType == 8)
				{
					valid = r.SkipString();
				}
				else
				{
					Text::StringBuilderUTF8 ignored;
					valid = ReadValue(r, elementType, ignored, nullptr);
				}
				j++;
			}
			if (count > 32) value.AppendC(UTF8STRC(", ..."));
			value.AppendUTF8Char('}');
		}
		else
		{
			valid = ReadValue(r, type, value, &intValue);
		}
		if (key.ToCString().Equals(CSTR("general.alignment")))
		{
			if (type != 4 || intValue == 0) valid = false;
			else alignment = intValue;
		}
		if (model->metadata.GetLength() < 8 * 1024 * 1024)
		{
			model->metadata.Append(key.ToCString())->AppendC(UTF8STRC(" ("))->AppendSlow(TypeName(type))->AppendC(UTF8STRC("): "))->Append(value.ToCString())->AppendC(UTF8STRC("\r\n"));
		}
		else if (!metadataTruncated)
		{
			model->metadata.AppendC(UTF8STRC("[Additional metadata omitted]\r\n"));
			metadataTruncated = true;
		}
		i++;
	}
	i = 0;
	while (i < tensorCount && valid)
	{
		Text::StringBuilderUTF8 line;
		UInt32 dims;
		UInt32 type;
		UInt64 offset;
		if (!r.String(line, 1024) || !r.U32(dims) || dims == 0 || dims > 4)
		{
			valid = false;
			break;
		}
		line.AppendC(UTF8STRC(" ["));
		UInt32 j = 0;
		while (j < dims)
		{
			UInt64 dim;
			if (!r.U64(dim) || dim == 0) { valid = false; break; }
			if (j) line.AppendC(UTF8STRC(" x "));
			line.AppendU64(dim);
			j++;
		}
		if (!valid || !r.U32(type) || !r.U64(offset) || offset % alignment != 0)
		{
			valid = false;
			break;
		}
		if (offset > maxOffset) maxOffset = offset;
		line.AppendC(UTF8STRC("] type="))->AppendSlow(TensorTypeName(type))->AppendC(UTF8STRC(" ("))->AppendU32(type)->AppendC(UTF8STRC(") offset="))->AppendU64(offset)->AppendC(UTF8STRC("\r\n"));
		if (model->tensors.GetLength() < 8 * 1024 * 1024) model->tensors.Append(line.ToCString());
		else if (!tensorTruncated)
		{
			model->tensors.AppendC(UTF8STRC("[Additional tensors omitted]\r\n"));
			tensorTruncated = true;
		}
		i++;
	}
	if (valid)
	{
		UInt64 padding = (alignment - r.Position() % alignment) % alignment;
		if (!r.Skip(padding) || (tensorCount > 0 && maxOffset >= r.Remaining())) valid = false;
		else model->dataOffset = r.Position();
	}
	if (!valid)
	{
		model.Delete();
		return nullptr;
	}
	return model;
}
