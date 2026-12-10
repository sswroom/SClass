#ifndef _SM_DB_SQL_SQLUTIL
#define _SM_DB_SQL_SQLUTIL
#include "DB/DBUtil.h"
#include "DB/SQL/SQLValue.h"
#include "IO/Reader.h"
#include "Text/StringBuilderUTF8.h"

namespace DB
{
	namespace SQL
	{
		struct ParseSession
		{
			NN<IO::Reader> reader;
			Text::StringBuilderUTF8 sbBuffer;
			UIntOS currIndex;
		};

		class SQLUtil
		{
		public:
			static void ParseNextWord(NN<ParseSession> sess, NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType);
			static Optional<SQLValue> ParseNativeValue(Text::CStringNN val, DB::SQLType sqlType);
			static Optional<SQLValue> ParseValueAndNext(NN<ParseSession> sess, NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType);
			static void ParseColumnWord(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType);
			static Bool IsReservedWord(Text::CStringNN word, DB::SQLType sqlType);
		};
	}
}
#endif
