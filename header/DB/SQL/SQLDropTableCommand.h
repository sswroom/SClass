#ifndef _SM_DB_SQLDROPTABLECOMMAND
#define _SM_DB_SQLDROPTABLECOMMAND
#include "DB/SQL/SQLCommand.h"

namespace DB
{
	namespace SQL
	{
		class SQLDropTableCommand : public SQLCommand
		{
		private:
			NN<Text::String> tableName;
			Bool ifExists;
		public:
			SQLDropTableCommand(Text::CStringNN tableName, Bool ifExists);
			virtual ~SQLDropTableCommand();

			virtual CommandType GetCommandType() const;
			NN<Text::String> GetTableName() const;
			Bool IsIfExists() const;
		};
	}
}
#endif
