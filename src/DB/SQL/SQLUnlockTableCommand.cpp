#include "Stdafx.h"
#include "DB/SQL/SQLUnlockTableCommand.h"

DB::SQL::SQLUnlockTableCommand::SQLUnlockTableCommand(Bool multiple)
{
	this->multiple = multiple;
}

DB::SQL::SQLUnlockTableCommand::~SQLUnlockTableCommand()
{
}

DB::SQL::CommandType DB::SQL::SQLUnlockTableCommand::GetCommandType() const
{
	return CommandType::UnlockTable;
}

Bool DB::SQL::SQLUnlockTableCommand::IsMultiple() const
{
	return this->multiple;
}
