#ifndef _SM_DB_SQLCOMMAND
#define _SM_DB_SQLCOMMAND
#include "DB/DBUtil.h"
#include "DB/SQL/SQLUtil.h"
#include "Text/StringBuilderUTF8.h"

namespace DB
{
	namespace SQL
	{
		enum class CommandType
		{
			CreateTable,
			ShowDatabases,
			Use,
			Comment,
			MetaCommand,
			SetConfig,
			Select,
			Insert,
			DropTable,
			LockTable,
			UnlockTable,
			CreateDatabase
		};
		class SQLCommand
		{
		private:
			static Bool IsPunctuation(UnsafeArray<const UTF8Char> s);
			static void ParseColumnName(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType);
			static Bool NextValue(NN<ParseSession> sess, NN<Text::StringBuilderUTF8> sbOut, NN<Text::StringBuilderUTF8> sbNext, DB::SQLType sqlType);
			static Optional<SQLCommand> ParseInner(NN<ParseSession> sess, DB::SQLType sqlType);
		public:
			virtual ~SQLCommand() {};

			virtual CommandType GetCommandType() const = 0;

			static Optional<SQLCommand> Parse(Text::CStringNZ sql, DB::SQLType sqlType);
		};
	}
}
#endif
