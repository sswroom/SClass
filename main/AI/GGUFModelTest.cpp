#include "Stdafx.h"
#include "AI/GGUFModel.h"
#include "Core/ByteTool_C.h"
#include "Core/Core.h"
#include "IO/StmData/MemoryDataRef.h"
#include "Parser/FileParser/GGUFParser.h"

static void Put32(UInt8 *b, UIntOS &p, UInt32 v)
{
	WriteLUInt32(&b[p], v);
	p += 4;
}

static void Put64(UInt8 *b, UIntOS &p, UInt64 v)
{
	WriteLUInt64(&b[p], v);
	p += 8;
}

static void PutString(UInt8 *b, UIntOS &p, Text::CStringNN s)
{
	Put64(b, p, s.leng);
	MemCopyNO(&b[p], s.v.Ptr(), s.leng);
	p += s.leng;
}

static Bool TestVersion(UInt32 version)
{
	UInt8 b[2048] = {};
	UIntOS p = 0;
	MemCopyNO(b, "GGUF", 4);
	p += 4;
	Put32(b, p, version);
	Put64(b, p, 1);
	Put64(b, p, 4);
	PutString(b, p, CSTR("general.alignment"));
	Put32(b, p, 4);
	UIntOS alignmentPos = p;
	Put32(b, p, 64);
	PutString(b, p, CSTR("general.name"));
	Put32(b, p, 8);
	PutString(b, p, CSTR("Example"));
	PutString(b, p, CSTR("test.values"));
	Put32(b, p, 9);
	Put32(b, p, 4);
	Put64(b, p, 40);
	UIntOS i = 0;
	while (i < 40) { Put32(b, p, (UInt32)i); i++; }
	PutString(b, p, CSTR("test.bool"));
	Put32(b, p, 7);
	UIntOS boolPos = p;
	b[p++] = 1;
	PutString(b, p, CSTR("weight"));
	Put32(b, p, 2);
	Put64(b, p, 2);
	Put64(b, p, 3);
	Put32(b, p, 0);
	UIntOS offsetPos = p;
	Put64(b, p, 0);
	UIntOS dataPos = (p + 63) & ~(UIntOS)63;
	UIntOS len = dataPos + 24;
	IO::StmData::MemoryDataRef data(Data::ByteArrayR(b, len));
	data.SetName(CSTR("example.gguf"));
	Parser::FileParser::GGUFParser parser;
	NN<IO::ParsedObject> parsed;
	if (!parser.ParseFileHdr(data, nullptr, IO::ParserType::Unknown, Data::ByteArrayR(b, len)).SetTo(parsed)) return false;
	NN<AI::GGUFModel> model = NN<AI::GGUFModel>::ConvertFrom(parsed);
	Bool ok = model->GetVersion() == version && model->GetTensorCount() == 1 &&
		model->GetMetadataCount() == 4 && model->GetDataOffset() == dataPos &&
		model->GetMetadata().IndexOf(CSTR("general.name (string): \"Example\"")) != INVALID_INDEX &&
		model->GetMetadata().IndexOf(CSTR("uint32[40] {0, 1")) != INVALID_INDEX &&
		model->GetMetadata().IndexOf(CSTR(", ...}")) != INVALID_INDEX &&
		model->GetTensors().IndexOf(CSTR("weight [2 x 3] type=F32 (0) offset=0")) != INVALID_INDEX;
	model.Delete();
	if (!ok) return false;
	if (parser.ParseFileHdr(data, nullptr, IO::ParserType::ImageList, Data::ByteArrayR(b, len)).NotNull()) return false;
	i = 0;
	while (i <= dataPos)
	{
		IO::StmData::MemoryDataRef truncated(Data::ByteArrayR(b, i));
		if (AI::GGUFModel::Parse(truncated).NotNull()) return false;
		i++;
	}
	WriteLUInt32(&b[alignmentPos], 0);
	if (AI::GGUFModel::Parse(data).NotNull()) return false;
	WriteLUInt32(&b[alignmentPos], 64);
	b[boolPos] = 2;
	if (AI::GGUFModel::Parse(data).NotNull()) return false;
	b[boolPos] = 1;
	WriteLUInt64(&b[offsetPos], 1);
	if (AI::GGUFModel::Parse(data).NotNull()) return false;
	WriteLUInt64(&b[offsetPos], 64);
	if (AI::GGUFModel::Parse(data).NotNull()) return false;
	return true;
}

static Bool TestMetadataTypes()
{
	UInt8 b[2048] = {};
	UIntOS p = 0;
	MemCopyNO(b, "GGUF", 4);
	p += 4;
	Put32(b, p, 3);
	Put64(b, p, 0);
	Put64(b, p, 13);
	UInt32 type = 0;
	while (type < 13)
	{
		PutString(b, p, CSTR("value"));
		Put32(b, p, type);
		switch (type)
		{
		case 0: b[p++] = 255; break;
		case 1: b[p++] = 255; break;
		case 2: WriteLUInt16(&b[p], 65535); p += 2; break;
		case 3: WriteLInt16(&b[p], -2); p += 2; break;
		case 4: Put32(b, p, 123); break;
		case 5: Put32(b, p, (UInt32)-123); break;
		case 6: WriteLFloat(&b[p], 1.5f); p += 4; break;
		case 7: b[p++] = 0; break;
		case 8: PutString(b, p, CSTR("hello\nworld")); break;
		case 9:
			Put32(b, p, 8);
			Put64(b, p, 33);
			for (UIntOS i = 0; i < 33; i++) PutString(b, p, CSTR("token"));
			break;
		case 10: Put64(b, p, 123456789); break;
		case 11: Put64(b, p, (UInt64)-42); break;
		case 12: WriteLDouble(&b[p], 2.5); p += 8; break;
		}
		type++;
	}
	p = (p + 31) & ~(UIntOS)31;
	IO::StmData::MemoryDataRef data(Data::ByteArrayR(b, p));
	NN<AI::GGUFModel> model;
	if (!AI::GGUFModel::Parse(data).SetTo(model)) return false;
	Text::CStringNN metadata = model->GetMetadata();
	Bool ok = metadata.IndexOf(CSTR("value (uint8): 255")) != INVALID_INDEX &&
		metadata.IndexOf(CSTR("value (int8): -1")) != INVALID_INDEX &&
		metadata.IndexOf(CSTR("value (uint16): 65535")) != INVALID_INDEX &&
		metadata.IndexOf(CSTR("value (int16): -2")) != INVALID_INDEX &&
		metadata.IndexOf(CSTR("value (uint32): 123")) != INVALID_INDEX &&
		metadata.IndexOf(CSTR("value (int32): -123")) != INVALID_INDEX &&
		metadata.IndexOf(CSTR("value (float32): 1.5")) != INVALID_INDEX &&
		metadata.IndexOf(CSTR("value (bool): false")) != INVALID_INDEX &&
		metadata.IndexOf(CSTR("value (string): \"hello\\nworld\"")) != INVALID_INDEX &&
		metadata.IndexOf(CSTR("value (array): string[33] {\"token\"")) != INVALID_INDEX &&
		metadata.IndexOf(CSTR("value (uint64): 123456789")) != INVALID_INDEX &&
		metadata.IndexOf(CSTR("value (int64): -42")) != INVALID_INDEX &&
		metadata.IndexOf(CSTR("value (float64): 2.5")) != INVALID_INDEX;
	model.Delete();
	return ok;
}

static Bool TestLongString()
{
	UInt8 b[70000] = {};
	UIntOS p = 0;
	MemCopyNO(b, "GGUF", 4);
	p += 4;
	Put32(b, p, 3);
	Put64(b, p, 0);
	Put64(b, p, 2);
	PutString(b, p, CSTR("long"));
	Put32(b, p, 8);
	Put64(b, p, 66000);
	MemFillB(&b[p], 66000, 'a');
	p += 66000;
	PutString(b, p, CSTR("after"));
	Put32(b, p, 4);
	Put32(b, p, 99);
	p = (p + 31) & ~(UIntOS)31;
	IO::StmData::MemoryDataRef data(Data::ByteArrayR(b, p));
	NN<AI::GGUFModel> model;
	if (!AI::GGUFModel::Parse(data).SetTo(model)) return false;
	Bool ok = model->GetMetadata().IndexOf(CSTR("...\"")) != INVALID_INDEX &&
		model->GetMetadata().IndexOf(CSTR("after (uint32): 99")) != INVALID_INDEX;
	model.Delete();
	return ok;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	if (!TestVersion(2) || !TestVersion(3) || !TestMetadataTypes() || !TestLongString()) return 1;
	UInt8 b[32] = {};
	MemCopyNO(b, "GGUF", 4);
	WriteLUInt32(&b[4], 1);
	IO::StmData::MemoryDataRef data(Data::ByteArrayR(b, sizeof(b)));
	if (AI::GGUFModel::Parse(data).NotNull()) return 1;
	return 0;
}
