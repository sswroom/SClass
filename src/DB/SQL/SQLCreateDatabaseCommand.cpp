#include "Stdafx.h"
#include "DB/SQL/SQLCreateDatabaseCommand.h"

DB::SQL::SQLCreateDatabaseCommand::SQLCreateDatabaseCommand(Text::CStringNZ dbName)
{
	this->dbName = Text::String::New(dbName);
}

DB::SQL::SQLCreateDatabaseCommand::~SQLCreateDatabaseCommand()
{
	this->dbName->Release();
}

DB::SQL::CommandType DB::SQL::SQLCreateDatabaseCommand::GetCommandType() const
{
	return DB::SQL::CommandType::CreateDatabase;
}

NN<Text::String> DB::SQL::SQLCreateDatabaseCommand::GetDBName()
{
	return this->dbName;
}