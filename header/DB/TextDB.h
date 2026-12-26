#ifndef _SM_DB_TEXTDB
#define _SM_DB_TEXTDB
#include "Data/ArrayListArr.hpp"
#include "Data/StringMapNN.hpp"
#include "DB/ReadingDB.h"
#include "Text/String.h"

namespace DB
{
	class TextDB : public DB::ReadingDB
	{
	public:
		struct DBData
		{
			NN<Text::String> name;
			Data::ArrayListStringNN colList;
			Data::ArrayListArr<Optional<Text::String>> valList;
		};

	private:
		Data::FastStringMapNN<DBData> dbMap;
		Optional<DBData> currDB;
		Int8 tzQhr;
	public:
		TextDB(Text::CStringNZ sourceName);
		virtual ~TextDB();

		virtual UIntOS QueryTableNames(Text::CString schemaName, NN<Data::ArrayListStringNN> names);
		virtual Optional<DBReader> QueryTableData(Text::CString schemaName, Text::CStringNZ tableName, Optional<Data::ArrayListStringNN> columnNames, UIntOS ofst, UIntOS maxCnt, Text::CString ordering, Optional<Data::QueryConditions> condition);
		virtual Optional<TableDef> GetTableDef(Text::CString schemaName, Text::CStringNZ tableName);
		virtual void CloseReader(NN<DBReader> r);
		virtual void GetLastErrorMsg(NN<Text::StringBuilderUTF8> str);
		virtual void Reconnect();
		virtual Int8 GetTzQhr() const;
		virtual void ForceTzQhr(Int8 tzQhr);

		Bool AddTable(Text::CStringNZ tableName, NN<Data::ArrayListStringNN> colList);
		Bool AddTable(Text::CStringNZ tableName, UnsafeArray<Text::CStringNZ> colArr, UIntOS colCount);
		Bool AddTableData(NN<Data::ArrayListObj<Optional<Text::String>>> valList);
		Bool AddTableData(UnsafeArray<Text::CString> valArr, UIntOS colCount);
	};
}
#endif
