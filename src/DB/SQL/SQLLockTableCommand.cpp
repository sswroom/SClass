#include "Stdafx.h"
#include "DB/SQL/SQLLockTableCommand.h"

void __stdcall DB::SQL::SQLLockTableCommand::FreeLockInfo(NN<LockInfo> lockInfo)
{
	lockInfo->tableName->Release();
	MemFreeNN(lockInfo);
}

DB::SQL::SQLLockTableCommand::SQLLockTableCommand(Bool multiple)
{
	this->multiple = multiple;
}

DB::SQL::SQLLockTableCommand::~SQLLockTableCommand()
{
	this->tables.FreeAll(FreeLockInfo);
}

DB::SQL::CommandType DB::SQL::SQLLockTableCommand::GetCommandType() const
{
	return CommandType::LockTable;
}

void DB::SQL::SQLLockTableCommand::AddTable(Text::CStringNN tableName, LockType lockType)
{
	NN<LockInfo> lockInfo = MemAllocNN(LockInfo);
	lockInfo->tableName = Text::String::New(tableName);
	lockInfo->lockType = lockType;
	this->tables.Add(lockInfo);
}

Bool DB::SQL::SQLLockTableCommand::IsMultiple() const
{
	return this->multiple;
}

UIntOS DB::SQL::SQLLockTableCommand::GetTableCount() const
{
	return this->tables.GetCount();
}

Optional<DB::SQL::SQLLockTableCommand::LockInfo> DB::SQL::SQLLockTableCommand::GetTable(UIntOS index) const
{
	return this->tables.GetItem(index);
}
