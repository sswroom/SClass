#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/Core.h"
#include "Text/TextBinEnc/TextBinEncList.h"

//#define VERBOSE

static Bool CheckDecode(NN<Text::TextBinEnc::TextBinEnc> enc, Text::CStringNZ input, Text::CStringNZ expected)
{
	UInt8 buff[1024];
	MemFillB(buff, sizeof(buff), 0xa5);
	UnsafeArray<UTF8Char> copy = MemAllocArr(UTF8Char, input.leng + (input.leng == 0 ? 1 : 0));
	MemCopyNO(copy.Ptr(), input.v.Ptr(), input.leng);
	Text::CStringNZ bounded(copy, input.leng);
	UIntOS size = enc->CalcBinSize(bounded);
	if (size != expected.leng)
	{
		MemFreeArr(copy);
#ifdef VERBOSE
		printf("Mismatch: CalcBinSize expected length %llu, got %llu (encoder: %s, input: %s)\n", (UInt64)expected.leng, (UInt64)size, enc->GetName().v.Ptr(), input.v.Ptr());
		Text::StringBuilderUTF8 sb;
		sb.Append(CSTR("Input: "));
		sb.AppendHexBuff(input.ToByteArray(), ' ', Text::LineBreakType::None);
		printf("%s\r\n", sb.v.Ptr());			
#endif
		return false;
	}
	size = enc->DecodeBin(bounded, buff);
	MemFreeArr(copy);
	if (size != expected.leng)
	{
#ifdef VERBOSE
		printf("Mismatch: DecodeBin expected length %llu, got %llu (encoder: %s, input: %s)\n", (UInt64)expected.leng, (UInt64)size, enc->GetName().v.Ptr(), input.v.Ptr());
#endif
		return false;
	}
	UIntOS i = 0;
	while (i < expected.leng)
	{
		if (buff[i] != expected.v[i])
		{
			#ifdef VERBOSE
			printf("Mismatch at index %llu: expected %02x, got %02x (encoder: %s, input: %s)\n", (UInt64)i, expected.v[i], buff[i], enc->GetName().v.Ptr(), input.v.Ptr());
			Text::StringBuilderUTF8 sb;
			sb.Append(CSTR("Expected: "));
			sb.AppendHexBuff(expected.ToByteArray(), ' ', Text::LineBreakType::None);
			sb.Append(CSTR(", Decoded: "));
			sb.AppendHexBuff(Data::ByteArray(buff, expected.leng), ' ', Text::LineBreakType::None);
			printf("%s\r\n", sb.v.Ptr());			
			#endif
			return false;
		}
		i++;
	}
	return true;
}

static Bool CheckEncode(NN<Text::TextBinEnc::TextBinEnc> enc, Text::CStringNZ input, Text::CStringNZ expected)
{
	UnsafeArray<UInt8> copy = MemAllocArr(UInt8, input.leng + (input.leng == 0 ? 1 : 0));
	MemCopyNO(copy.Ptr(), input.v.Ptr(), input.leng);
	Text::StringBuilderUTF8 sb;
	enc->EncodeBin(sb, copy, input.leng);
	MemFreeArr(copy);
	return sb.ToCString().Equals(expected.v, expected.leng);
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Text::TextBinEnc::TextBinEncList list;
	NN<Data::ArrayListNN<Text::TextBinEnc::TextBinEnc>> enc = list.GetEncList();
	UIntOS i = 0;
	while (i < enc->GetCount())
	{
		if (!CheckDecode(enc->GetItemNoCheck(i), CSTR(""), CSTR("")))
			return 1;
		i++;
	}
	Text::CStringNZ binary = CSTR("A\0B");
	if (enc->GetCount() != 17 ||
		!CheckDecode(enc->GetItemNoCheck(0), CSTR("QQ!").SubstringNoZ(0, 2), CSTR("A")) ||
		!CheckDecode(enc->GetItemNoCheck(1), binary, binary) ||
		!CheckDecode(enc->GetItemNoCheck(2), binary, binary) ||
		!CheckDecode(enc->GetItemNoCheck(3), binary, binary) ||
		!CheckDecode(enc->GetItemNoCheck(4), binary, binary) ||
		!CheckDecode(enc->GetItemNoCheck(5), CSTR("0x41,66!").SubstringNoZ(0, 7), CSTR("AB")) ||
		!CheckDecode(enc->GetItemNoCheck(6), CSTR("\"A\\0B\"!").SubstringNoZ(0, 6), binary) ||
		!CheckDecode(enc->GetItemNoCheck(7), CSTR("410042!").SubstringNoZ(0, 6), binary) ||
		!CheckDecode(enc->GetItemNoCheck(8), CSTR("A=00B!").SubstringNoZ(0, 5), binary) ||
		!CheckDecode(enc->GetItemNoCheck(9), CSTR("A!").SubstringNoZ(0, 1), CSTR("A\0")) ||
		!CheckDecode(enc->GetItemNoCheck(10), CSTR("A!").SubstringNoZ(0, 1), CSTR("\0A")) ||
		!CheckDecode(enc->GetItemNoCheck(11), CSTR("1.2!").SubstringNoZ(0, 3), CSTR("*")) ||
		!CheckDecode(enc->GetItemNoCheck(12), CSTR("A%00B!").SubstringNoZ(0, 5), binary) ||
		!CheckDecode(enc->GetItemNoCheck(13), CSTR("A%00B!").SubstringNoZ(0, 5), binary) ||
		!CheckDecode(enc->GetItemNoCheck(14), binary, binary) ||
		!CheckDecode(enc->GetItemNoCheck(15), CSTR("65!").SubstringNoZ(0, 2), CSTR("A")) ||
		!CheckDecode(enc->GetItemNoCheck(16), CSTR("z!").SubstringNoZ(0, 1), CSTR("\0\0\0\0")))
		return 2;
	if (!CheckDecode(enc->GetItemNoCheck(5), CSTR("123!").SubstringNoZ(0, 3), CSTR("{")) ||
		!CheckDecode(enc->GetItemNoCheck(6), CSTR(""), CSTR("")) ||
		!CheckDecode(enc->GetItemNoCheck(8), CSTR("=X").SubstringNoZ(0, 1), CSTR("")) ||
		!CheckDecode(enc->GetItemNoCheck(9), CSTR("\xf0\x9f\x98\x80"), CSTR("\x3d\xd8\x00\xde")) ||
		!CheckDecode(enc->GetItemNoCheck(10), CSTR("\xf0\x9f\x98\x80"), CSTR("\xd8\x3d\xde\x00")) ||
		!CheckDecode(enc->GetItemNoCheck(9), CSTR("\xe4"), CSTR("")) ||
		!CheckDecode(enc->GetItemNoCheck(10), CSTR("\xe4"), CSTR("")) ||
		!CheckDecode(enc->GetItemNoCheck(11), CSTR("1\0.2"), CSTR("")) ||
		!CheckDecode(enc->GetItemNoCheck(11), CSTR("1.2.a"), CSTR("")) ||
		!CheckDecode(enc->GetItemNoCheck(11), CSTR("1.2.840.113549"), CSTR("\x2a\x86\x48\x86\xf7\x0d")) ||
		!CheckDecode(enc->GetItemNoCheck(14), CSTR("xn--bcher-kva!").SubstringNoZ(0, 13), CSTR("bücher")) ||
		!CheckDecode(enc->GetItemNoCheck(14), CSTR("xn--z"), CSTR("\xc2\x99")) ||
		!CheckDecode(enc->GetItemNoCheck(16), CSTR("87uuu"), CSTR("H")) ||
		!CheckDecode(enc->GetItemNoCheck(16), CSTR("!u!!!"), CSTR("\x03\x13\x25\xc4")))
		return 3;
	UTF8Char longInput[300];
	i = 0;
	while (i < sizeof(longInput))
		longInput[i++] = 'a';
	Text::CStringNZ longString(longInput, sizeof(longInput));
	if (!CheckDecode(enc->GetItemNoCheck(14), longString, longString))
		return 4;
	if (!CheckEncode(enc->GetItemNoCheck(1), binary, binary) ||
		!CheckEncode(enc->GetItemNoCheck(2), binary, binary) ||
		!CheckEncode(enc->GetItemNoCheck(3), binary, CSTR("a\0b")) ||
		!CheckEncode(enc->GetItemNoCheck(4), binary, binary) ||
		!CheckEncode(enc->GetItemNoCheck(5), binary, CSTR("0x41, 0x00, 0x42")) ||
		!CheckEncode(enc->GetItemNoCheck(6), binary, CSTR("\"A\\0B\"")) ||
		!CheckEncode(enc->GetItemNoCheck(8), binary, CSTR("A=00B")) ||
		!CheckEncode(enc->GetItemNoCheck(9), CSTR("A\0\0\0B\0"), binary) ||
		!CheckEncode(enc->GetItemNoCheck(10), CSTR("\0A\0\0\0B"), binary) ||
		!CheckEncode(enc->GetItemNoCheck(12), binary, CSTR("A%00B")) ||
		!CheckEncode(enc->GetItemNoCheck(13), binary, CSTR("A%00B")) ||
		!CheckEncode(enc->GetItemNoCheck(14), binary, binary) ||
		!CheckEncode(enc->GetItemNoCheck(16), CSTR("\0\0\0\0"), CSTR("z")))
		return 5;
	UnsafeArray<UInt8> data = MemAllocArr(UInt8, 76);
	MemFillB(data.Ptr(), 76, 'A');
	Text::StringBuilderUTF8 sb;
	enc->GetItemNoCheck(8)->EncodeBin(sb, data, 76);
	MemFreeArr(data);
	data = MemAllocArr(UInt8, 1);
	data[0] = 0xf0;
	sb.ClearStr();
	enc->GetItemNoCheck(6)->EncodeBin(sb, data, 1);
	MemFreeArr(data);
	if (!sb.ToCString().Equals(CSTR("\"\"")))
		return 6;
	return 0;
}
