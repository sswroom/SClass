#include "Stdafx.h"
#include "Core/Core.h"
#include "Text/JSON.h"

static Bool CheckResult(Optional<Text::JSONBase> result, Bool expectedSuccess, Text::CStringNZ expected)
{
	NN<Text::JSONBase> json;
	if (!result.SetTo(json))
		return !expectedSuccess;
	Text::StringBuilderUTF8 sb;
	json->ToJSONString(sb);
	json->EndUse();
	return expectedSuccess && sb.ToCString().Equals(expected);
}

static Bool CheckParse(Text::CStringNZ input, Bool prefixSuccess, Bool completeSuccess, Text::CStringNZ expected)
{
	Data::ByteArrayR bytes(input.v, input.leng);
	return CheckResult(Text::JSONBase::ParseJSON(input), prefixSuccess, expected) &&
		CheckResult(Text::JSONBase::ParseJSON(bytes), prefixSuccess, expected) &&
		CheckResult(Text::JSONBase::ParseJSONComplete(input), completeSuccess, expected) &&
		CheckResult(Text::JSONBase::ParseJSONComplete(bytes), completeSuccess, expected);
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	struct TestCase
	{
		Text::CStringNZ input;
		Bool prefixSuccess;
		Bool completeSuccess;
		Text::CStringNZ expected;
	};
	TestCase cases[] = {
		{CSTR("null"), true, true, CSTR("null")},
		{CSTR("true"), true, true, CSTR("true")},
		{CSTR("false"), true, true, CSTR("false")},
		{CSTR("-42"), true, true, CSTR("-42")},
		{CSTR("2147483648"), true, true, CSTR("2147483648")},
		{CSTR("1.5"), true, true, CSTR("1.5")},
		{CSTR("\"hello\\n\\u0041\""), true, true, CSTR("\"hello\\nA\"")},
		{CSTR("\"\\uD83D\\uDE00\""), true, true, CSTR("\"\xF0\x9F\x98\x80\"")},
		{CSTR(" \t\r\n{\"items\":[1.5,true,null,{\"x\":\"ok\"}]} \t\r\n"), true, true, CSTR("{\"items\" : [1.5, true, null, {\"x\" : \"ok\"}]}")},
		{CSTR("{}"), true, true, CSTR("{}")},
		{CSTR("[]"), true, true, CSTR("[]")},
		{CSTR("true false"), true, false, CSTR("true")},
		{CSTR("{}x"), true, false, CSTR("{}")},
		{CSTR("[true] [false]"), true, false, CSTR("[true]")},
		{CSTR("\"ok\"!"), true, false, CSTR("\"ok\"")},
		{CSTR("42x"), true, false, CSTR("42")},
		{CSTR("true\0false"), true, false, CSTR("true")},
		{CSTR(""), false, false, CSTR("")},
		{CSTR(" \t\r\n"), false, false, CSTR("")},
		{CSTR("tru"), false, false, CSTR("")},
		{CSTR("\"unterminated"), false, false, CSTR("")},
		{CSTR("\"\\u12\""), false, false, CSTR("")},
		{CSTR("{\"a\":}"), false, false, CSTR("")},
		{CSTR("[1,]"), false, false, CSTR("")},
		{CSTR("{\"a\" 1}"), false, false, CSTR("")}
	};
	UIntOS i = 0;
	while (i < sizeof(cases) / sizeof(cases[0]))
	{
		if (!CheckParse(cases[i].input, cases[i].prefixSuccess, cases[i].completeSuccess, cases[i].expected))
			return (Int32)(i + 1);
		i++;
	}

	UTF8Char unterminated[] = {'t', 'r', 'u', 'e'};
	if (!CheckParse(Text::CStringNZ(unterminated, sizeof(unterminated)), true, true, CSTR("true")))
		return 100;
	UTF8Char number[] = {'-', '4', '2'};
	if (!CheckParse(Text::CStringNZ(number, sizeof(number)), true, true, CSTR("-42")))
		return 101;
	UTF8Char string[] = {'"', 'o', 'k', '"'};
	if (!CheckParse(Text::CStringNZ(string, sizeof(string)), true, true, CSTR("\"ok\"")) ||
		!CheckParse(Text::CStringNZ(string, 3), false, false, CSTR("")))
		return 102;
	UTF8Char longer[] = {'t', 'r', 'u', 'e', 'f', 'a', 'l', 's', 'e'};
	if (!CheckParse(Text::CStringNZ(longer, 4), true, true, CSTR("true")) ||
		!CheckParse(Text::CStringNZ(longer, sizeof(longer)), true, false, CSTR("true")) ||
		!CheckParse(Text::CStringNZ(longer, 3), false, false, CSTR("")))
		return 103;
	return 0;
}
