#include "Stdafx.h"
#include "Core/Core.h"
#include "Text/CString.h"
#include "Text/MyString.h"
#include "Text/String.h"
#include "Text/StringBuilderUTF8.h"
#include <type_traits>

static_assert(std::is_base_of<Text::StringBase<const UTF8Char>, Text::CStringNZ>::value, "CStringNZ must be a string base");
static_assert(std::is_base_of<Text::CStringNZ, Text::CStringZ>::value, "CStringZ must be a CStringNZ");
static_assert(!std::is_convertible<Text::CStringNZ, Text::CStringZ>::value, "A bounded string is not necessarily terminated");
static_assert(std::is_same<decltype(CSTR("x")), Text::CStringZ>::value, "String literals are terminated");
static_assert(std::is_same<decltype(CSTR("x").Substring(0)), Text::CStringZ>::value, "A suffix remains terminated");
static_assert(std::is_same<decltype(CSTR("x").SubstringNoZ(0, 1)), Text::CStringNZ>::value, "A bounded substring is not necessarily terminated");

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	const UTF8Char searchRaw[] = {'x', 'A', 'B', 'C'};
	const UTF8Char searchNeedleRaw[] = {'b', 'C', '!'};
	const UTF8Char searchNul[] = {'a', 0, 'B', 'c'};
	const UTF8Char searchNeedleNul[] = {0, 'b'};
	const UTF8Char searchHigh[] = {0xc3, 0x84, 'A'};
	const UTF8Char searchNeedleHigh[] = {0xc3, 0x84, 'a'};
	const UTF8Char searchNeedleUnicodeLower[] = {0xc3, 0xa4, 'a'};
	struct ICaseSearchCase
	{
		Text::CStringNZ text;
		Text::CStringNZ needle;
		UIntOS expected;
	};
	const ICaseSearchCase searchCases[] = {
		{CSTR(""), CSTR(""), 0},
		{CSTR("abc"), CSTR(""), 0},
		{CSTR(""), CSTR("a"), INVALID_INDEX},
		{CSTR("a"), CSTR("ab"), INVALID_INDEX},
		{CSTR("ABC"), CSTR("abc"), 0},
		{CSTR("abc"), CSTR("ABC"), 0},
		{CSTR("aBcDe"), CSTR("BcD"), 1},
		{CSTR("zzAbC"), CSTR("abc"), 2},
		{CSTR("aaaaab"), CSTR("AaAb"), 2},
		{CSTR("ababAB"), CSTR("AbAb"), 0},
		{CSTR("abc"), CSTR("abd"), INVALID_INDEX},
		{CSTR("abc"), CSTR("z"), INVALID_INDEX},
		{CSTR("["), CSTR("{"), INVALID_INDEX},
		{Text::CStringNZ(searchRaw, sizeof(searchRaw)), CSTR("abc"), 1},
		{Text::CStringNZ(searchRaw, 3), CSTR("abc"), INVALID_INDEX},
		{Text::CStringNZ(searchRaw, 0), CSTR("x"), INVALID_INDEX},
		{Text::CStringNZ(searchRaw, sizeof(searchRaw)), Text::CStringNZ(searchNeedleRaw, 2), 2},
		{Text::CStringNZ(searchRaw, sizeof(searchRaw)), Text::CStringNZ(searchNeedleRaw, sizeof(searchNeedleRaw)), INVALID_INDEX},
		{Text::CStringNZ(searchNul, sizeof(searchNul)), CSTR("bc"), 2},
		{Text::CStringNZ(searchNul, sizeof(searchNul)), Text::CStringNZ(searchNeedleNul, sizeof(searchNeedleNul)), 1},
		{Text::CStringNZ(searchNul, 2), Text::CStringNZ(searchNeedleNul, sizeof(searchNeedleNul)), INVALID_INDEX},
		{Text::CStringNZ(searchHigh, sizeof(searchHigh)), Text::CStringNZ(searchNeedleHigh, sizeof(searchNeedleHigh)), 0},
		{Text::CStringNZ(searchHigh, sizeof(searchHigh)), Text::CStringNZ(searchNeedleUnicodeLower, sizeof(searchNeedleUnicodeLower)), INVALID_INDEX}
	};
	for (UIntOS searchIndex = 0; searchIndex < sizeof(searchCases) / sizeof(searchCases[0]); searchIndex++)
	{
		const ICaseSearchCase &testCase = searchCases[searchIndex];
		if (Text::StrIndexOfICaseC(testCase.text.v, testCase.text.leng, testCase.needle.v, testCase.needle.leng) != testCase.expected)
			return 1;
	}
	const UTF8Char hexIntegerRaw[] = {'a', 'F', '0', '1', 'g'};
	const UTF8Char hexIntegerNul[] = {'1', 0, '2'};
	const UTF8Char hexIntegerHigh[] = {'1', 0x80};
	struct HexIntegerCase
	{
		Text::CStringNZ input;
		Bool valid;
		UInt64 value;
	};
	const HexIntegerCase hexIntegerCases[] = {
		{CSTR(""), false, 0},
		{CSTR("0"), true, 0},
		{CSTR("0123"), true, 0x123},
		{CSTR("aBcD"), true, 0xabcd},
		{CSTR("7fff"), true, 0x7fff},
		{CSTR("8000"), true, 0x8000},
		{CSTR("FFFF"), true, 0xffff},
		{CSTR("10000"), true, 0x10000},
		{CSTR("00000"), true, 0},
		{CSTR("7fffffff"), true, 0x7fffffff},
		{CSTR("80000000"), true, 0x80000000},
		{CSTR("fFFFFFFf"), true, 0xffffffff},
		{CSTR("100000000"), true, 0x100000000ULL},
		{CSTR("000000000"), true, 0},
		{CSTR("7fffffffffffffff"), true, 0x7fffffffffffffffULL},
		{CSTR("8000000000000000"), true, 0x8000000000000000ULL},
		{CSTR("fFFFFFFFFFFFFFFf"), true, 0xffffffffffffffffULL},
		{CSTR("10000000000000000"), false, 0},
		{CSTR("00000000000000000"), false, 0},
		{CSTR("0x1"), false, 0},
		{CSTR("-1"), false, 0},
		{CSTR("+1"), false, 0},
		{CSTR(" 1"), false, 0},
		{CSTR("1 "), false, 0},
		{CSTR("1G"), false, 0},
		{CSTR("1g"), false, 0},
		{CSTR("1/"), false, 0},
		{CSTR("1:"), false, 0},
		{Text::CStringNZ(hexIntegerRaw, 4), true, 0xaf01},
		{Text::CStringNZ(hexIntegerRaw, sizeof(hexIntegerRaw)), false, 0},
		{Text::CStringNZ(hexIntegerNul, 1), true, 1},
		{Text::CStringNZ(hexIntegerNul, sizeof(hexIntegerNul)), false, 0},
		{Text::CStringNZ(hexIntegerHigh, sizeof(hexIntegerHigh)), false, 0}
	};
	for (UIntOS hexIntegerIndex = 0; hexIntegerIndex < sizeof(hexIntegerCases) / sizeof(hexIntegerCases[0]); hexIntegerIndex++)
	{
		const HexIntegerCase &testCase = hexIntegerCases[hexIntegerIndex];
		Int16 signed16 = 17;
		UInt16 unsigned16 = 17;
		Int32 signed32 = 17;
		UInt32 unsigned32 = 17;
		Bool valid16 = testCase.valid && testCase.input.leng <= 4;
		Bool valid32 = testCase.valid && testCase.input.leng <= 8;
		if (Text::StrHex2Int16VC(testCase.input.v, testCase.input.leng, signed16) != valid16 ||
			Text::StrHex2UInt16VC(testCase.input.v, testCase.input.leng, unsigned16) != valid16 ||
			signed16 != (valid16 ? (Int16)testCase.value : 17) ||
			unsigned16 != (valid16 ? (UInt16)testCase.value : 17) ||
			Text::StrHex2Int32VC(testCase.input.v, testCase.input.leng, signed32) != valid32 ||
			Text::StrHex2UInt32VC(testCase.input.v, testCase.input.leng, unsigned32) != valid32 ||
			signed32 != (valid32 ? (Int32)testCase.value : 17) ||
			unsigned32 != (valid32 ? (UInt32)testCase.value : 17))
			return 1;
#ifdef HAS_INT64
		Int64 signed64 = 17;
		UInt64 unsigned64 = 17;
		Bool valid64 = testCase.valid && testCase.input.leng <= 16;
		if (Text::StrHex2Int64VC(testCase.input.v, testCase.input.leng, signed64) != valid64 ||
			Text::StrHex2UInt64VC(testCase.input.v, testCase.input.leng, unsigned64) != valid64 ||
			signed64 != (valid64 ? (Int64)testCase.value : 17) ||
			unsigned64 != (valid64 ? testCase.value : 17))
			return 1;
#endif
	}
	const UTF8Char hexByteData[] = {'0', '1', 'a', 'F', '2'};
	UInt8 hexBytes[4] = {0xaa, 0xaa, 0xaa, 0xaa};
	if (Text::StrHex2BytesC(hexByteData, 0, hexBytes) != 0 || hexBytes[0] != 0xaa ||
		Text::StrHex2BytesC(hexByteData, 4, hexBytes) != 2 ||
		hexBytes[0] != 0x01 || hexBytes[1] != 0xaf || hexBytes[2] != 0xaa ||
		Text::StrHex2BytesC(hexByteData, sizeof(hexByteData), hexBytes) != 3 ||
		hexBytes[2] != 0x63 || hexBytes[3] != 0xaa)
		return 1;
	const UTF8Char hexSeparated[] = {':', '0', '1', ':', ':', 'a', 'F', ':'};
	if (Text::StrHex2BytesSC(hexSeparated, sizeof(hexSeparated), hexBytes, ':') != 2 ||
		hexBytes[0] != 0x01 || hexBytes[1] != 0xaf)
		return 1;
	const UTF8Char hexNul[] = {'0', '1', 'a', 0, 'F'};
	hexBytes[1] = 0xaa;
	if (Text::StrHex2BytesC(hexNul, sizeof(hexNul), hexBytes) != 1 || hexBytes[1] != 0xaa)
		return 1;
	const Text::CStringZ hexCompatibility[] = {CSTR(""), CSTR("0"), CSTR("00"), CSTR("A"), CSTR("abcdef"), CSTR(" 00  aF "), CSTR("0 1"), CSTR("00xz"), CSTR("00F"), CSTR(":01::aF:")};
	for (UIntOS hexIndex = 0; hexIndex < sizeof(hexCompatibility) / sizeof(hexCompatibility[0]); hexIndex++)
	{
		Text::CStringZ input = hexCompatibility[hexIndex];
		UInt8 originalBytes[4] = {0xaa, 0xaa, 0xaa, 0xaa};
		UInt8 boundedBytes[4] = {0xaa, 0xaa, 0xaa, 0xaa};
		UTF8Char separator = hexIndex == 9 ? ':' : ' ';
		if (Text::StrHex2BytesS(input.v, originalBytes, separator) !=
			Text::StrHex2BytesSC(input.v, input.leng, boundedBytes, separator))
			return 1;
		for (UIntOS byteIndex = 0; byteIndex < 4; byteIndex++)
		{
			if (originalBytes[byteIndex] != boundedBytes[byteIndex])
				return 1;
		}
	}
	const UTF8Char raw[] = {' ', 'a', 'b', ' '};
	Text::CStringNZ bounded(raw, sizeof(raw));
	Text::CStringNZ trimmed = bounded.TrimNZ();
	if (trimmed.leng != 2 || trimmed.v[0] != 'a' || trimmed.v[1] != 'b')
		return 1;
	Text::CStringNZ tail = bounded.SubstringNoZ(1, (UIntOS)-1);
	if (tail.leng != 3 || tail.v[0] != 'a' || tail.v[2] != ' ')
		return 1;

	Text::CStringZ terminated = CSTR("  abc");
	Text::CStringZ suffix = terminated.LTrim().Substring(1);
	if (suffix.leng != 2 || suffix.v[0] != 'b' || suffix.v[1] != 'c' || suffix.v[2] != 0)
		return 1;
	Text::CStringZ empty = terminated.Substring((UIntOS)-1);
	if (empty.leng != 0 || empty.v[0] != 0)
		return 1;
	Text::CStringZ fromPtr = Text::CStringZ::FromPtr(terminated.v);
	if (fromPtr.leng != terminated.leng)
		return 1;

	const UTF8Char numberData[] = {'1', '2', '3', '4', '5'};
	Text::CStringNZ number(numberData, sizeof(numberData));
	const UTF8Char doubleData[] = {'-', '1', '2', '.', '5', 'e', '+', '2'};
	Double parsedDouble = 17;
	if (!Text::StrToDoubleC(doubleData, sizeof(doubleData), parsedDouble) || parsedDouble != -1250 ||
		!Text::StrToDoubleC(doubleData, 5, parsedDouble) || parsedDouble != -12.5 ||
		!Text::StrToDoubleC(doubleData, 0, parsedDouble) || parsedDouble != 0 ||
		!Text::StrToDoubleC(CSTR(".5").v, 2, parsedDouble) || parsedDouble != 0.5 ||
		!Text::StrToDoubleC(CSTR("1.").v, 2, parsedDouble) || parsedDouble != 1 ||
		!Text::StrToDoubleC(CSTR("1.0e-2").v, 6, parsedDouble) || parsedDouble != 0.01)
		return 1;
	const UTF8Char doubleNullData[] = {'1', 0};
	parsedDouble = 17;
	if (Text::StrToDoubleC(doubleNullData, sizeof(doubleNullData), parsedDouble) || parsedDouble != 17 ||
		Text::StrToDoubleC(CSTR("1e2").v, 3, parsedDouble) || parsedDouble != 17 ||
		Text::StrToDoubleC(CSTR("1.2x").v, 4, parsedDouble) || parsedDouble != 17 ||
		Text::StrToDoubleC(CSTR("1.0e2147483648").v, 14, parsedDouble) || parsedDouble != 17)
		return 1;
	const Text::CStringZ doubleCompatibility[] = {CSTR(""), CSTR("-"), CSTR("."), CSTR("-."), CSTR("1.e"), CSTR("1.e+"), CSTR("1.e-"), CSTR("1.25E3"), CSTR("-0.0"), CSTR("+1"), CSTR("NAN"), CSTR("1.2.3")};
	for (UIntOS doubleIndex = 0; doubleIndex < sizeof(doubleCompatibility) / sizeof(doubleCompatibility[0]); doubleIndex++)
	{
		Text::CStringZ input = doubleCompatibility[doubleIndex];
		Double originalValue = 17;
		Double boundedValue = 17;
		Bool originalValid = Text::StrToDouble(input.v, originalValue);
		Bool boundedValid = Text::StrToDoubleC(input.v, input.leng, boundedValue);
		if (originalValid != boundedValid || originalValue != boundedValue)
			return 1;
	}
	Text::CStringNZ shortNumber(numberData, 2);
	UInt8 boundedU8;
	UInt16 boundedU16;
	Int16 boundedI16;
	UInt32 boundedU32;
	Int32 boundedI32;
	UIntOS boundedUOS;
	IntOS boundedIOS;
	if (number.ToUInt32() != 12345 || number.ToInt32() != 12345 ||
		shortNumber.ToUInt32() != 12 || shortNumber.ToInt32() != 12 ||
		shortNumber.ToIntOS() != 12 || shortNumber.ToUIntOS() != 12 ||
		shortNumber.ToNInt32().IsNull() || shortNumber.ToNInt32().IntVal() != 12 ||
		!shortNumber.ToUInt8(boundedU8) || boundedU8 != 12 ||
		!shortNumber.ToUInt16(boundedU16) || boundedU16 != 12 ||
		!shortNumber.ToInt16(boundedI16) || boundedI16 != 12 ||
		!shortNumber.ToUInt32(boundedU32) || boundedU32 != 12 ||
		!shortNumber.ToInt32(boundedI32) || boundedI32 != 12 ||
		!shortNumber.ToUIntOS(boundedUOS) || boundedUOS != 12 ||
		!shortNumber.ToIntOS(boundedIOS) || boundedIOS != 12)
		return 1;
#ifdef HAS_INT64
	UInt64 boundedU64;
	Int64 boundedI64;
	if (number.ToUInt64() != 12345 || number.ToInt64() != 12345 ||
		!number.ToUInt64(boundedU64) || boundedU64 != 12345 ||
		!number.ToInt64(boundedI64) || boundedI64 != 12345)
		return 1;
#endif
	const UTF8Char boundedHexData[] = {'0', 'x', '2', 'a', 'x'};
	Text::CStringNZ boundedHex(boundedHexData, 4);
	if (!boundedHex.ToInt32(boundedI32) || boundedI32 != 42 ||
		!boundedHex.ToUInt32(boundedU32) || boundedU32 != 42 ||
		boundedHex.ToNInt32().IsNull() || boundedHex.ToNInt32().IntVal() != 42 ||
		boundedHex.ToUInt32() != 0 || boundedHex.ToInt32() != 0 ||
		CSTR("0x2a").ToInt32() != 0 ||
		!CSTR("0x2a").ToInt32(boundedI32) || boundedI32 != 42)
		return 1;
	UTF8Char mutableNumberData[] = {'1', '2', '3', '4', 0};
	Text::PString mutableNumber(mutableNumberData, 2);
	if (mutableNumber.ToInt32() != 12 || mutableNumber.ToUInt32() != 12 ||
		!mutableNumber.ToInt32(boundedI32) || boundedI32 != 12)
		return 1;
	const UTF8Char embeddedOwnedData[] = {'1', '2', 0, '3'};
	NN<Text::String> ownedNumber = Text::String::New(embeddedOwnedData, sizeof(embeddedOwnedData));
	Bool ownedAccepted = ownedNumber->ToInt32(boundedI32);
	UInt32 ownedValue = ownedNumber->ToUInt32();
	ownedNumber->Release();
	if (ownedAccepted || ownedValue != 0)
		return 1;
	Text::StringBuilderUTF8 integerBuilder;
	integerBuilder.AppendC(embeddedOwnedData, sizeof(embeddedOwnedData));
	if (integerBuilder.ToInt32(boundedI32) || integerBuilder.ToInt32() != 0 ||
		integerBuilder.ToUInt32S(boundedU32, 31) || boundedU32 != 31)
		return 1;
	integerBuilder.ClearStr();
	integerBuilder.Append(CSTR("0x2a"));
	if (!integerBuilder.ToInt32(boundedI32) || boundedI32 != 42 ||
		integerBuilder.ToInt32() != 0)
		return 1;
	Text::CStringNZ boundedInvalid(boundedHexData, sizeof(boundedHexData));
	boundedI32 = 17;
	if (boundedInvalid.ToInt32(boundedI32) || boundedI32 != 17 ||
		!boundedInvalid.ToNInt32().IsNull() ||
		boundedInvalid.ToUInt16S(boundedU16, 23) || boundedU16 != 23 ||
		boundedInvalid.ToUInt32S(boundedU32, 29) || boundedU32 != 29 ||
		!shortNumber.ToUInt16S(boundedU16, 23) || boundedU16 != 12 ||
		!shortNumber.ToUInt32S(boundedU32, 29) || boundedU32 != 12)
		return 1;
	if (Text::StrToUInt32C(number.v, number.leng) != 12345 ||
		Text::StrToUInt32(CSTR("12345").v) != 12345)
		return 1;
	if (Text::StrToUInt32C(number.v, 0) != 0 ||
		Text::StrToUInt32C(number.v, 3) != 123 ||
		Text::StrToUInt32C(CSTR("12x").v, 3) != 0)
		return 1;
	const UTF8Char embeddedNullData[] = {'1', '2', 0, '3'};
	Text::CStringNZ embeddedNullNumber(embeddedNullData, sizeof(embeddedNullData));
	if (Text::StrToUInt32C(embeddedNullNumber.v, embeddedNullNumber.leng) != 0)
		return 1;
	const UTF8Char overflowData[] = {'4', '2', '9', '4', '9', '6', '7', '2', '9', '6'};
	Text::CStringNZ overflowNumber(overflowData, sizeof(overflowData));
	if (Text::StrToUInt32C(overflowNumber.v, overflowNumber.leng) != 0 ||
		Text::StrToUInt32(CSTR("4294967296").v) != Text::StrToUInt32C(CSTR("4294967296").v, 10))
		return 1;
	if (Text::StrToUInt32C(CSTR("/").v, 1) != 0 ||
		Text::StrToUInt32C(CSTR(":").v, 1) != 0 ||
		Text::StrToUInt32C(CSTR("4294967295").v, 10) != 4294967295U)
		return 1;
	const UTF8Char highByteData[] = {'1', 255};
	Text::CStringNZ highByteNumber(highByteData, sizeof(highByteData));
	if (Text::StrToUInt32C(highByteNumber.v, highByteNumber.leng) != 0)
		return 1;

	UInt32 parsedValue = 0;
	if (!Text::StrToUInt32C(number.v, number.leng, parsedValue) || parsedValue != 12345 ||
		!Text::StrToUInt32C(number.v, 3, parsedValue) || parsedValue != 123 ||
		!Text::StrToUInt32C(number.v, 0, parsedValue) || parsedValue != 0 ||
		!Text::StrToUInt32C(CSTR("0").v, 1, parsedValue) || parsedValue != 0 ||
		!Text::StrToUInt32C(CSTR("4294967295").v, 10, parsedValue) || parsedValue != 4294967295U)
		return 1;
	parsedValue = 123;
	if (Text::StrToUInt32C(CSTR("12x").v, 3, parsedValue) || parsedValue != 123 ||
		Text::StrToUInt32C(embeddedNullNumber.v, embeddedNullNumber.leng, parsedValue) || parsedValue != 123 ||
		Text::StrToUInt32C(highByteNumber.v, highByteNumber.leng, parsedValue) || parsedValue != 123 ||
		Text::StrToUInt32C(overflowNumber.v, overflowNumber.leng, parsedValue) || parsedValue != 123)
		return 1;

	UInt8 u8 = 17;
	if (!Text::StrToUInt8C(CSTR("255").v, 3, u8) || u8 != 255 ||
		Text::StrToUInt8C(CSTR("255").v, 3) != 255 ||
		Text::StrToUInt8C(CSTR("256").v, 3, u8) || u8 != 255 ||
		Text::StrToUInt8C(CSTR("256").v, 3) != 0 ||
		!Text::StrToUInt8C(number.v, 0, u8) || u8 != 0)
		return 1;
	UInt16 u16 = 17;
	if (!Text::StrToUInt16C(CSTR("65535").v, 5, u16) || u16 != 65535 ||
		Text::StrToUInt16C(CSTR("65535").v, 5) != 65535 ||
		Text::StrToUInt16C(CSTR("65536").v, 5, u16) || u16 != 65535 ||
		Text::StrToUInt16C(CSTR("65536").v, 5) != 0 ||
		Text::StrToUInt16C(CSTR("-1").v, 2, u16) || u16 != 65535)
		return 1;
	Int16 i16 = 17;
	if (!Text::StrToInt16C(CSTR("32767").v, 5, i16) || i16 != 32767 ||
		!Text::StrToInt16C(CSTR("-32768").v, 6, i16) || i16 != -32768 ||
		Text::StrToInt16C(CSTR("-32768").v, 6) != -32768 ||
		Text::StrToInt16C(CSTR("32768").v, 5, i16) || i16 != -32768 ||
		Text::StrToInt16C(CSTR("-32769").v, 6, i16) || i16 != -32768 ||
		Text::StrToInt16C(CSTR("-32769").v, 6) != 0)
		return 1;
	Int32 i32 = 17;
	if (!Text::StrToInt32C(CSTR("2147483647").v, 10, i32) || i32 != 2147483647 ||
		!Text::StrToInt32C(CSTR("-2147483648").v, 11, i32) || i32 != (-2147483647 - 1) ||
		Text::StrToInt32C(CSTR("-2147483648").v, 11) != (-2147483647 - 1) ||
		Text::StrToInt32C(CSTR("2147483648").v, 10, i32) || i32 != (-2147483647 - 1) ||
		Text::StrToInt32C(CSTR("-2147483649").v, 11, i32) || i32 != (-2147483647 - 1) ||
		Text::StrToInt32C(CSTR("-2147483649").v, 11) != 0)
		return 1;
	const UTF8Char signedData[] = {'-', '1', '2', '3'};
	Text::CStringNZ signedNumber(signedData, sizeof(signedData));
	if (!Text::StrToInt32C(signedNumber.v, signedNumber.leng, i32) || i32 != -123 ||
		!Text::StrToInt32C(CSTR("-0").v, 2, i32) || i32 != 0 ||
		Text::StrToInt32C(number.v, 0, i32) || i32 != 0 ||
		Text::StrToInt32C(CSTR("-").v, 1, i32) || i32 != 0 ||
		Text::StrToInt32C(CSTR("+1").v, 2, i32) || i32 != 0 ||
		Text::StrToInt32C(embeddedNullNumber.v, embeddedNullNumber.leng, i32) || i32 != 0 ||
		Text::StrToUInt16C(number.v, 3) != 123)
		return 1;
	if (!Text::StrToInt32C(CSTR("999999999").v, 9, i32) || i32 != 999999999 ||
		Text::StrToInt32C(CSTR("-999999999").v, 10) != -999999999 ||
		!Text::StrToInt32C(CSTR("0002147483647").v, 13, i32) || i32 != 2147483647 ||
		Text::StrToInt32C(CSTR("-0002147483648").v, 14) != (-2147483647 - 1) ||
		Text::StrToInt32C(CSTR("0002147483648").v, 13, i32) || i32 != 2147483647 ||
		Text::StrToInt32C(CSTR("12345678x").v, 9, i32) || i32 != 2147483647 ||
		Text::StrToInt32C(CSTR("000000000x").v, 10, i32) || i32 != 2147483647 ||
		Text::StrToInt32C(CSTR("99999999999999999999").v, 20) != 0)
		return 1;
#ifdef HAS_INT64
	UInt64 u64 = 17;
	if (!Text::StrToUInt64C(CSTR("18446744073709551615").v, 20, u64) || u64 != (UInt64)-1 ||
		Text::StrToUInt64C(CSTR("18446744073709551615").v, 20) != (UInt64)-1 ||
		Text::StrToUInt64C(CSTR("18446744073709551616").v, 20, u64) || u64 != (UInt64)-1 ||
		Text::StrToUInt64C(CSTR("18446744073709551616").v, 20) != 0 ||
		Text::StrToUInt64C(CSTR("99999999999999999999").v, 20, u64) || u64 != (UInt64)-1)
		return 1;
	Int64 i64 = 17;
	if (!Text::StrToInt64C(CSTR("9223372036854775807").v, 19, i64) || i64 != 9223372036854775807LL ||
		!Text::StrToInt64C(CSTR("-9223372036854775808").v, 20, i64) || i64 != (-9223372036854775807LL - 1) ||
		Text::StrToInt64C(CSTR("-9223372036854775808").v, 20) != (-9223372036854775807LL - 1) ||
		Text::StrToInt64C(CSTR("9223372036854775808").v, 19, i64) || i64 != (-9223372036854775807LL - 1) ||
		Text::StrToInt64C(CSTR("-9223372036854775809").v, 20, i64) || i64 != (-9223372036854775807LL - 1) ||
		Text::StrToInt64C(CSTR("-9223372036854775809").v, 20) != 0)
		return 1;
#endif
	UIntOS uos = 17;
	IntOS ios = 17;
#if _OSINT_SIZE == 64
	Text::CStringZ unsignedLimit = CSTR("18446744073709551615");
	Text::CStringZ unsignedOverflow = CSTR("18446744073709551616");
	Text::CStringZ signedLimit = CSTR("-9223372036854775808");
	Text::CStringZ signedOverflow = CSTR("-9223372036854775809");
#elif _OSINT_SIZE == 32
	Text::CStringZ unsignedLimit = CSTR("4294967295");
	Text::CStringZ unsignedOverflow = CSTR("4294967296");
	Text::CStringZ signedLimit = CSTR("-2147483648");
	Text::CStringZ signedOverflow = CSTR("-2147483649");
#else
	Text::CStringZ unsignedLimit = CSTR("65535");
	Text::CStringZ unsignedOverflow = CSTR("65536");
	Text::CStringZ signedLimit = CSTR("-32768");
	Text::CStringZ signedOverflow = CSTR("-32769");
#endif
	IntOS minOS = -(IntOS)((UIntOS)-1 >> 1) - 1;
	if (!Text::StrToUIntOSC(unsignedLimit.v, unsignedLimit.leng, uos) || uos != (UIntOS)-1 ||
		Text::StrToUIntOSC(unsignedLimit.v, unsignedLimit.leng) != (UIntOS)-1 ||
		Text::StrToUIntOSC(unsignedOverflow.v, unsignedOverflow.leng, uos) || uos != (UIntOS)-1 ||
		Text::StrToUIntOSC(unsignedOverflow.v, unsignedOverflow.leng) != 0 ||
		!Text::StrToIntOSC(signedLimit.v, signedLimit.leng, ios) || ios != minOS ||
		Text::StrToIntOSC(signedLimit.v, signedLimit.leng) != minOS ||
		Text::StrToIntOSC(signedOverflow.v, signedOverflow.leng, ios) || ios != minOS ||
		Text::StrToIntOSC(signedOverflow.v, signedOverflow.leng) != 0)
		return 1;

	const UTF8Char hexData[] = {'0', 'x', 'f', 'F', 'g'};
	Text::CStringNZ hexNumber(hexData, sizeof(hexData));
	if (!Text::StrToUInt8C(hexNumber.v, 4, u8) || u8 != 255 ||
		Text::StrToUInt8C(hexNumber.v, hexNumber.leng, u8) || u8 != 255 ||
		Text::StrToUInt8C(CSTR("0x100").v, 5, u8) || u8 != 255 ||
		!Text::StrToUInt16C(CSTR("0xFfFf").v, 6, u16) || u16 != 65535 ||
		Text::StrToUInt16C(CSTR("0x10000").v, 7, u16) || u16 != 65535 ||
		!Text::StrToUInt32C(CSTR("0xffffffff").v, 10, parsedValue) || parsedValue != 4294967295U ||
		Text::StrToUInt32C(CSTR("0x100000000").v, 11, parsedValue) || parsedValue != 4294967295U)
		return 1;
	if (!Text::StrToInt16C(CSTR("0x7fff").v, 6, i16) || i16 != 32767 ||
		!Text::StrToInt16C(CSTR("-0x8000").v, 7, i16) || i16 != -32768 ||
		Text::StrToInt16C(CSTR("0x8000").v, 6, i16) || i16 != -32768 ||
		Text::StrToInt16C(CSTR("-0x8001").v, 7, i16) || i16 != -32768 ||
		!Text::StrToInt32C(CSTR("-0x80000000").v, 11, i32) || i32 != (-2147483647 - 1) ||
		Text::StrToInt32C(CSTR("0x80000000").v, 10, i32) || i32 != (-2147483647 - 1))
		return 1;
	const UTF8Char hexNullData[] = {'0', 'x', '1', 0};
	Text::CStringNZ hexNullNumber(hexNullData, sizeof(hexNullData));
	if (Text::StrToUInt8C(CSTR("0x").v, 2, u8) || u8 != 255 ||
		Text::StrToUInt8C(CSTR("0Xff").v, 4, u8) || u8 != 255 ||
		Text::StrToUInt8C(CSTR("0x:").v, 3, u8) || u8 != 255 ||
		Text::StrToUInt8C(CSTR("0xg").v, 3, u8) || u8 != 255 ||
		Text::StrToUInt8C(hexNullNumber.v, hexNullNumber.leng, u8) || u8 != 255 ||
		Text::StrToInt16C(CSTR("-0x").v, 3, i16) || i16 != -32768)
		return 1;
#ifdef HAS_INT64
	if (!Text::StrToUInt64C(CSTR("0xffffffffffffffff").v, 18, u64) || u64 != (UInt64)-1 ||
		Text::StrToUInt64C(CSTR("0x10000000000000000").v, 19, u64) || u64 != (UInt64)-1 ||
		!Text::StrToInt64C(CSTR("-0x8000000000000000").v, 19, i64) || i64 != (-9223372036854775807LL - 1) ||
		Text::StrToInt64C(CSTR("0x8000000000000000").v, 18, i64) || i64 != (-9223372036854775807LL - 1) ||
		Text::StrToUInt64C(CSTR("0xff").v, 4) != 0 ||
		Text::StrToInt64C(CSTR("-0xff").v, 5) != 0)
		return 1;
#endif
	if (!Text::StrToUIntOSC(hexNumber.v, 4, uos) || uos != 255 ||
		!Text::StrToIntOSC(CSTR("-0xff").v, 5, ios) || ios != -255 ||
		Text::StrToUInt8C(hexNumber.v, 4) != 0 ||
		Text::StrToUInt16C(hexNumber.v, 4) != 0 ||
		Text::StrToUInt32C(hexNumber.v, 4) != 0 ||
		Text::StrToInt16C(CSTR("-0xff").v, 5) != 0 ||
		Text::StrToInt32C(CSTR("-0xff").v, 5) != 0 ||
		Text::StrToUIntOSC(hexNumber.v, 4) != 0 ||
		Text::StrToIntOSC(CSTR("-0xff").v, 5) != 0)
		return 1;

//	UTF8Char sbuff[64];
//	UnsafeArray<UTF8Char> sptr;
	UIntOS i;
	i = Text::StrCharCnt((const UTF8Char*)"aBcDeFgHiJklmnopqrstuvwxyz");
	if (i != 26)
	{
		return 1;
	}

	i = Text::StrIndexOfChar((const UTF8Char*)"aBcDeFgHiJklmnopqrstuvwxyz", 'z');
	if (i != 25)
	{
		return 1;
	}

	i = Text::StrIndexOfChar((const UTF8Char*)"aBcDeFgHiJklmnopqrstuvwxyz", 'Z');
	if (i != INVALID_INDEX)
	{
		return 1;
	}

	i = Text::StrIndexOfCharC(UTF8STRC("aBcDeFgHiJklmnopqrstuvwxyz"), 'z');
	if (i != 25)
	{
		return 1;
	}

	i = Text::StrIndexOfCharC(UTF8STRC("aBcDeFgHiJklmnopqrstuvwxyz"), 'Z');
	if (i != INVALID_INDEX)
	{
		return 1;
	}


	return 0;
}
