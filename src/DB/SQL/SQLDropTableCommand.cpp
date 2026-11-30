#include "Stdafx.h"
#include "DB/SQL/SQLDropTableCommand.h"

DB::SQL::SQLDropTableCommand::SQLDropTableCommand(Text::CStringNN tableName, Bool ifExists)
{
	this->tableName = Text::String::New(tableName);
	this->ifExists = ifExists;
}

DB::SQL::SQLDropTableCommand::~SQLDropTableCommand()
{
	this->tableName->Release();
}

DB::SQL::CommandType DB::SQL::SQLDropTableCommand::GetCommandType() const
{
	return DB::SQL::CommandType::DropTable;
}

NN<Text::String> DB::SQL::SQLDropTableCommand::GetTableName() const
{
	return this->tableName;
}

Bool DB::SQL::SQLDropTableCommand::IsIfExists() const
{
	return this->ifExists;
}