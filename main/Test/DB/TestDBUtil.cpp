#include "Stdafx.h"
#include "Core/Core.h"
#include "DB/DBUtil.h"
#include "Text/MyString.h"

static Bool CheckString(DB::SQLType sqlType, Text::CStringZ input, Text::CStringZ expected)
{
	UTF8Char buff[256];
	buff[0] = '#';
	buff[expected.leng + 2] = '#';
	UnsafeArray<UTF8Char> end = DB::DBUtil::SDBStr(&buff[1], input, sqlType);
	return DB::DBUtil::SDBStrLeng(input, sqlType) == expected.leng &&
		end == &buff[expected.leng + 1] &&
		Text::StrEqualsC(&buff[1], expected.leng, expected.v, expected.leng) &&
		buff[0] == '#' && buff[expected.leng + 1] == 0 && buff[expected.leng + 2] == '#';
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	const DB::SQLType sqlTypes[] = {
		DB::SQLType::Unknown, DB::SQLType::MSSQL, DB::SQLType::MySQL,
		DB::SQLType::MySQLU8MB4, DB::SQLType::Oracle, DB::SQLType::Access,
		DB::SQLType::SQLite, DB::SQLType::WBEM, DB::SQLType::MDBTools,
		DB::SQLType::PostgreSQL
	};
	UIntOS i;
	for (i = 0; i < sizeof(sqlTypes) / sizeof(sqlTypes[0]); i++)
	{
		Text::CStringZ empty = sqlTypes[i] == DB::SQLType::MSSQL ? CSTR("N''") : CSTR("''");
		Text::CStringZ plain = sqlTypes[i] == DB::SQLType::MSSQL ? CSTR("N'hello'") : CSTR("'hello'");
		if (!CheckString(sqlTypes[i], CSTR(""), empty) ||
			!CheckString(sqlTypes[i], CSTR("hello"), plain))
			return 1;
	}

	Text::CStringZ escaped = CSTR("'a\\\\\\'\\\"\\r\\n\\t\\b\\0\\Zz'");
	if (!CheckString(DB::SQLType::MySQL, CSTR("a\\'\"\r\n\t\b\0\x1a" "z"), escaped) ||
		!CheckString(DB::SQLType::MySQLU8MB4, CSTR("a\\'\"\r\n\t\b\0\x1a" "z"), escaped))
		return 2;

	if (!CheckString(DB::SQLType::SQLite, CSTR("a'b\0c"), CSTR("'a''b?c'")) ||
		!CheckString(DB::SQLType::Access, CSTR("a'b\0c"), CSTR("'a''b?c'")) ||
		!CheckString(DB::SQLType::PostgreSQL, CSTR("a'b\0c"), CSTR("'a''b?c'")) ||
		!CheckString(DB::SQLType::Unknown, CSTR("a'b\0c"), CSTR("'a\\'b?c'")) ||
		!CheckString(DB::SQLType::MSSQL, CSTR("a\0b"), CSTR("N'a?b'")) ||
		!CheckString(DB::SQLType::MSSQL, CSTR("'"), CSTR("N''''")) ||
		!CheckString(DB::SQLType::MSSQL, CSTR("'a''b\\'"), CSTR("N'''a''''b\\'''")) ||
		!CheckString(DB::SQLType::MSSQL, CSTR("\xc3\xa9'\0x"), CSTR("N'\xc3\xa9''?x'")))
		return 3;

	if (!CheckString(DB::SQLType::MySQL, CSTR("\xc3\xa9\xe4\xb8\xad\xf0\x9f\x98\x80"), CSTR("'\xc3\xa9\xe4\xb8\xad?'")) ||
		!CheckString(DB::SQLType::MySQLU8MB4, CSTR("\xc3\xa9\xe4\xb8\xad\xf0\x9f\x98\x80"), CSTR("'\xc3\xa9\xe4\xb8\xad\xf0\x9f\x98\x80'")) ||
		!CheckString(DB::SQLType::SQLite, CSTR("\xc3\xa9\xe4\xb8\xad\xf0\x9f\x98\x80"), CSTR("'\xc3\xa9\xe4\xb8\xad\xf0\x9f\x98\x80'")) ||
		!CheckString(DB::SQLType::MSSQL, CSTR("\xc3\xa9\xe4\xb8\xad\xf0\x9f\x98\x80"), CSTR("N'\xc3\xa9\xe4\xb8\xad\xf0\x9f\x98\x80'")))
		return 4;

	if (!CheckString(DB::SQLType::MySQL, CSTR("\xe2\x82"), CSTR("'?" "?'")) ||
		!CheckString(DB::SQLType::MySQLU8MB4, CSTR("\xf0\x9f\x98"), CSTR("'??" "?'")) ||
		!CheckString(DB::SQLType::PostgreSQL, CSTR("\xc3"), CSTR("'?'")))
		return 5;
	return 0;
}
