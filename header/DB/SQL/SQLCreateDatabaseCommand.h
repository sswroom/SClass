#ifndef _SM_DB_SQLCREATEDATABASECOMMAND
#define _SM_DB_SQLCREATEDATABASECOMMAND
#include "DB/TableDef.h"
#include "DB/SQL/SQLCommand.h"

namespace DB
{
	namespace SQL
	{
		class SQLCreateDatabaseCommand : public SQLCommand
		{
		private:
			NN<Text::String> dbName;
		public:
			SQLCreateDatabaseCommand(Text::CStringNZ dbName);
			virtual ~SQLCreateDatabaseCommand();

			virtual CommandType GetCommandType() const;
			NN<Text::String> GetDBName();
		};
	}
}
#endif
