#ifndef _SM_DB_SQLFILE
#define _SM_DB_SQLFILE
#include "Data/ArrayListStringNN.h"
#include "Data/FastStringMapNN.hpp"
#include "DB/SQL/SQLCommand.h"
#include "IO/ParsedObject.h"

namespace DB
{
	namespace SQL
	{
		class SQLFile : public IO::ParsedObject
		{
		private:
			Data::ArrayListNN<SQLCommand> sqlList;
			Data::FastStringMapNN<Data::ArrayListStringNN> lazySQLs;
			SQLType sqlType;
		public:
			SQLFile(NN<Text::String> sourceName);
			SQLFile(const Text::CStringNN &sourceName);
			virtual ~SQLFile();
			
			virtual IO::ParserType GetParserType() const;
			void SetSQLType(SQLType sqlType);
			void AddSQL(NN<SQLCommand> sql);
			SQLType GetSQLType() const;
			UIntOS GetCount() const;
			Optional<SQLCommand> GetSQL(UIntOS index) const;
			void AddLazySQL(NN<Text::String> table, Text::CStringNN sql);
			Optional<const Data::ArrayListStringNN> GetLazySQLs(Text::CStringNN table) const;
		};
	}
}
#endif
