#include "Stdafx.h"
#include "DB/SQL/SQLFile.h"

DB::SQL::SQLFile::SQLFile(NN<Text::String> sourceName) : IO::ParsedObject(sourceName)
{
	this->sqlType = DB::SQLType::Unknown;
}

DB::SQL::SQLFile::SQLFile(const Text::CStringNN &sourceName) : IO::ParsedObject(sourceName)
{
	this->sqlType = DB::SQLType::Unknown;
}

DB::SQL::SQLFile::~SQLFile()
{
	this->sqlList.DeleteAll();
	UIntOS i = this->lazySQLs.GetCount();
	while (i-- > 0)
	{
		this->lazySQLs.GetItemNoCheck(i)->FreeAll();
	}
	this->lazySQLs.DeleteAll();
}

IO::ParserType DB::SQL::SQLFile::GetParserType() const
{
	return IO::ParserType::SQLFile;
}

void DB::SQL::SQLFile::SetSQLType(SQLType sqlType)
{
	this->sqlType = sqlType;
}

void DB::SQL::SQLFile::AddSQL(NN<SQLCommand> sql)
{
	this->sqlList.Add(sql);
}

DB::SQLType DB::SQL::SQLFile::GetSQLType() const
{
	return this->sqlType;
}

UIntOS DB::SQL::SQLFile::GetCount() const
{
	return this->sqlList.GetCount();
}

Optional<DB::SQL::SQLCommand> DB::SQL::SQLFile::GetSQL(UIntOS index) const
{
	return this->sqlList.GetItem(index);
}
void DB::SQL::SQLFile::AddLazySQL(NN<Text::String> table, Text::CStringNN sql)
{
	NN<Data::ArrayListStringNN> arr;
	if (!this->lazySQLs.GetNN(table).SetTo(arr))
	{
		NEW_CLASSNN(arr, Data::ArrayListStringNN());
		this->lazySQLs.PutNN(table, arr);
	}
	arr->Add(Text::String::New(sql));
}

Optional<const Data::ArrayListStringNN> DB::SQL::SQLFile::GetLazySQLs(Text::CStringNN table) const
{
	return this->lazySQLs.GetC(table);
}
