#include "Stdafx.h"
#include "Core/Core.h"
#include "DB/PostgreSQLTCPConn.h"

namespace DB
{
	class PostgreSQLTCPConnTest
	{
	public:
		static Bool Check(Text::CStringNN tag, IntOS expected)
		{
			IntOS count;
			return PostgreSQLTCPConn::ParseCommandTag(tag.v, tag.leng + 1, count) && count == expected;
		}

		static Bool Reject(UnsafeArray<const UTF8Char> tag, UIntOS len)
		{
			IntOS count;
			return !PostgreSQLTCPConn::ParseCommandTag(tag, len, count);
		}
	};
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	if (!DB::PostgreSQLTCPConnTest::Check(CSTR("INSERT 0 731"), 731) ||
		!DB::PostgreSQLTCPConnTest::Check(CSTR("INSERT 12345 11"), 11) ||
		!DB::PostgreSQLTCPConnTest::Check(CSTR("INSERT 0 1"), 1) ||
		!DB::PostgreSQLTCPConnTest::Check(CSTR("INSERT 0 0"), 0) ||
		!DB::PostgreSQLTCPConnTest::Check(CSTR("UPDATE 21"), 21) ||
		!DB::PostgreSQLTCPConnTest::Check(CSTR("DELETE 1000"), 1000) ||
		!DB::PostgreSQLTCPConnTest::Check(CSTR("SELECT 31"), 31) ||
		!DB::PostgreSQLTCPConnTest::Check(CSTR("CREATE TABLE"), 0))
		return 1;
#if _OSINT_SIZE == 64
	if (!DB::PostgreSQLTCPConnTest::Check(CSTR("COPY 2147483648"), (IntOS)2147483648LL))
		return 2;
#endif
	const UTF8Char embeddedNull[] = "INSERT 0 1\0x";
	const UTF8Char overflow[] = "INSERT 0 999999999999999999999999999";
	if (!DB::PostgreSQLTCPConnTest::Reject(UTF8STRC("INSERT 0 731")) ||
		!DB::PostgreSQLTCPConnTest::Reject(embeddedNull, sizeof(embeddedNull)) ||
		!DB::PostgreSQLTCPConnTest::Reject(overflow, sizeof(overflow)))
		return 3;
	return 0;
}
