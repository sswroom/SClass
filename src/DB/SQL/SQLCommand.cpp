#include "Stdafx.h"
#include "MyMemory.h"
#include "DB/SQL/SQLCommand.h"
#include "DB/SQL/SQLCreateTableCommand.h"
#include "DB/SQL/SQLDropTableCommand.h"
#include "DB/SQL/SQLInsertCommand.h"
#include "DB/SQL/SQLLockTableCommand.h"
#include "DB/SQL/SQLSelectCommand.h"
#include "DB/SQL/SQLSetConfigCommand.h"
#include "DB/SQL/SQLShowDatabasesCommand.h"
#include "DB/SQL/SQLUnlockTableCommand.h"
#include "DB/SQL/SQLUseCommand.h"
#include "DB/SQL/SQLUtil.h"
#include "Text/CharUtil.h"
#include "Text/StringBuilderUTF8.h"

//#define VERBOSE
#include <stdio.h>

Bool DB::SQL::SQLCommand::IsPunctuation(UnsafeArray<const UTF8Char> s)
{
	return Text::CharUtil::IsPunctuation(s[0]) && s[1] == 0;
}

void DB::SQL::SQLCommand::ParseColumnName(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType)
{
	UTF8Char c = sb->v[0];
	if (c == '\"' && sqlType == DB::SQLType::PostgreSQL && sb->EndsWith('\"') && sb->leng > 1)
	{
		sb->RemoveChars(1);
		sb->SetSubstr(1);
	}
}

Bool DB::SQL::SQLCommand::NextValue(InOutParam<UnsafeArray<const UTF8Char>> sqlStr, NN<Text::StringBuilderUTF8> sbOut, NN<Text::StringBuilderUTF8> sbNext, DB::SQLType sqlType)
{
	UnsafeArray<const UTF8Char> sql = sqlStr.Get();
	Bool err = false;
	sql = SQLUtil::ParseNextWord(sql, sbNext, sqlType);
	if (sbNext->Equals(UTF8STRC("(")))
	{
		sbOut->ClearStr();
		UIntOS brkCnt = 1;
		while (true)
		{
			sql = SQLUtil::ParseNextWord(sql, sbNext, sqlType);
			if (sbNext->GetLength() == 0)
			{
				printf("SQLCommand: Unexpected next value: %s\r\n", sbNext->ToPtr());
				err = true;
				break;
			}
			if (sbNext->Equals(UTF8STRC("(")))
			{
				sbOut->AppendUTF8Char('(');
				brkCnt++;
			}
			else if (sbNext->Equals(UTF8STRC(")")))
			{
				if (brkCnt == 1)
				{
					break;
				}
				sbOut->AppendUTF8Char(')');
				brkCnt--;
			}
			else
			{
				sbOut->Append(sbNext->ToCString());
			}
		}
		if (err)
		{
			sqlStr.Set(sql);
			return true;
		}
		sql = SQLUtil::ParseNextWord(sql, sbNext, sqlType);
	}
	else if (sbNext->GetLength() == 0 || IsPunctuation(sbNext->ToString()))
	{
		printf("SQLCommand: Unexpected next value: %s\r\n", sbNext->ToPtr());
		return true;
	}
	else
	{
		sbOut->Append(sbNext->ToCString());
		sql = SQLUtil::ParseNextWord(sql, sbNext, sqlType);
		if (sbNext->Equals(UTF8STRC("(")))
		{
			sbOut->AppendUTF8Char('('); 
			UIntOS brkCnt = 1;
			while (true)
			{
				sql = SQLUtil::ParseNextWord(sql, sbNext, sqlType);
				if (sbNext->GetLength() == 0)
				{
					printf("SQLCommand: Unexpected next value: %s\r\n", sbNext->ToPtr());
					err = true;
					break;
				}
				if (sbNext->Equals(UTF8STRC("(")))
				{
					sbOut->AppendUTF8Char('(');
					brkCnt++;
				}
				else if (sbNext->Equals(UTF8STRC(")")))
				{
					sbOut->AppendUTF8Char(')');
					if (brkCnt == 1)
					{
						break;
					}
					brkCnt--;
				}
				else
				{
					sbOut->Append(sbNext->ToCString());
				}
			}
			if (err)
			{
				sqlStr.Set(sql);
				return true;
			}
			sql = SQLUtil::ParseNextWord(sql, sbNext, sqlType);
		}
	}
	sqlStr.Set(sql);
	return false;
}

Optional<DB::SQL::SQLCommand> DB::SQL::SQLCommand::Parse(UnsafeArray<const UTF8Char> sql, DB::SQLType sqlType)
{
#if defined(VERBOSE)
	printf("SQLCommand: Cmd: %s\r\n", sql);
#endif
	Optional<DB::SQL::SQLCommand> cmd = nullptr;
	NN<DB::SQL::SQLCommand> nncmd;
	Text::StringBuilderUTF8 sb;
	sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
	if (sb.EqualsICase(UTF8STRC("CREATE")))
	{
//		Bool isVirtual = false;
		sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		if (sb.EqualsICase(UTF8STRC("VIRTUAL")))
		{
//			isVirtual = true;
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		}
		if (sb.EqualsICase(UTF8STRC("TABLE")))
		{
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
			if (sb.GetLength() == 0)
			{
				printf("SQLCommand: Missing table name\r\n");
			}
			else if (IsPunctuation(sb.ToString()))
			{
				printf("SQLCommand: Expect tableName, now is %s\r\n", sb.ToPtr());
			}
			else
			{
				NN<DB::TableDef> tab;
				Bool tabUsed = false;
				
				SQLUtil::ParseColumnWord(sb, sqlType);
				NEW_CLASSNN(tab, DB::TableDef(nullptr, sb.ToCString()));
				sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
				if (sb.Equals(UTF8STRC("(")))
				{
					while (true)
					{
						sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
						if (sb.GetLength() == 0)
						{
							printf("SQLCommand: Expected column name\r\n");
							break;
						}
						else if (IsPunctuation(sb.ToString()))
						{
							printf("SQLCommand: Expected column name, now is %s\r\n", sb.ToPtr());
							break;
						}
						if (sb.EqualsICase(UTF8STRC("PRIMARY")) && (sqlType == DB::SQLType::SQLite || sqlType == DB::SQLType::MySQL))
						{
							sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
							if (!sb.EqualsICase(UTF8STRC("KEY")))
							{
								printf("SQLCommand: Expected key after primary, now is %s\r\n", sb.ToPtr());
								break;
							}
							sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
							if (!sb.Equals(UTF8STRC("(")))
							{
								printf("SQLCommand: Expected '(' after primary key, now is %s\r\n", sb.ToPtr());
								break;
							}
							sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
							Bool err = false;
							Data::ArrayIterator<NN<DB::ColDef>> it;
							while (true)
							{
								if (sb.GetLength() == 0 || IsPunctuation(sb.ToString()))
								{
									printf("SQLCommand: Expected column name in primary key list, now is %s\r\n", sb.ToPtr());
									err = true;
									break;
								}
								it = tab->ColIterator();
								while (it.HasNext())
								{
									NN<DB::ColDef> col;
									col = it.Next();
									if (sb.Equals(col->GetColName()))
									{
										col->SetPK(true);
										break;
									}
								}
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (sb.Equals(UTF8STRC(",")))
								{
									sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								}
								else if (sb.Equals(UTF8STRC(")")))
								{
									sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									break;
								}
								else
								{
									printf("SQLCommand: Unexpected word in primary key list: %s\r\n", sb.ToPtr());
									err = true;
									break;
								}
							}
							if (err)
							{
								break;
							}
							if (sb.Equals(UTF8STRC("USING")))
							{
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (sb.EqualsICase(UTF8STRC("BTREE")) || sb.EqualsICase(UTF8STRC("HASH")))
								{
									sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								}
								else
								{
									printf("SQLCommand: Expected 'BTREE' or 'HASH' after 'USING', now is %s\r\n", sb.ToPtr());
									break;
								}
							}
							if (sb.Equals(UTF8STRC(",")))
							{
							}
							else if (sb.Equals(UTF8STRC(")")))
							{
								NEW_CLASSOPT(cmd, DB::SQL::SQLCreateTableCommand(tab, true));
								tabUsed = true;
								break;
							}
							else
							{
								printf("SQLCommand: Unknown word found: %s (After primary key)\r\n", sb.ToPtr());
								break;
							}
						}
						else if ((sb.EqualsICase(UTF8STRC("UNIQUE")) || sb.EqualsICase(UTF8STRC("KEY")) || sb.EqualsICase(UTF8STRC("INDEX"))) && sqlType == DB::SQLType::MySQL)
						{
							if (sb.EqualsICase(UTF8STRC("UNIQUE")))
							{
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (!sb.EqualsICase(UTF8STRC("KEY")) && !sb.EqualsICase(UTF8STRC("INDEX")))
								{
									printf("SQLCommand: Expected 'KEY' or 'INDEX' after 'UNIQUE', now is %s\r\n", sb.ToPtr());
									break;
								}
							}
							sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
							if (SQLUtil::IsReservedWord(sb.ToCString(), sqlType))
							{
								printf("SQLCommand: CREATE TABLE: Unexpected reserved word afeter UNIQUE: %s\r\n", sb.ToPtr());
								break;
							}
							if (sb.leng == 0)
							{
								printf("SQLCommand: Expected name after UNIQUE KEY/INDEX, now is %s\r\n", sb.ToPtr());
								break;
							}
							sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
							if (sb.EqualsICase(UTF8STRC("USING")))
							{
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (sb.EqualsICase(UTF8STRC("BTREE")) || sb.EqualsICase(UTF8STRC("HASH")))
								{
									sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								}
								else
								{
									printf("SQLCommand: Expected 'BTREE' or 'HASH' after 'USING', now is %s\r\n", sb.ToPtr());
									break;
								}
							}
							if (!sb.Equals(UTF8STRC("(")))
							{
								printf("SQLCommand: Expected '(' after UNIQUE KEY/INDEX name, now is %s\r\n", sb.ToPtr());
								break;
							}
							Bool err = false;
							while (true)
							{
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (IsPunctuation(sb.ToString()))
								{
									printf("SQLCommand: Unexpected punctuation in UNIQUE KEY/INDEX column list: %s\r\n", sb.ToPtr());
									err = true;
									break;
								}
								if (SQLUtil::IsReservedWord(sb.ToCString(), sqlType))
								{
									printf("SQLCommand: Unexpected reserved word in UNIQUE KEY/INDEX column list: %s\r\n", sb.ToPtr());
									err = true;
									break;
								}
								if (sb.leng == 0)
								{
									printf("SQLCommand: Expected column name in UNIQUE KEY/INDEX column list, now is %s\r\n", sb.ToPtr());
									err = true;
									break;
								}
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (sb.Equals(UTF8STRC("(")))
								{
									UIntOS val;
									sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									if (!sb.ToUIntOS(val))
									{
										printf("SQLCommand: Expected numeric value in UNIQUE KEY/INDEX column list, now is %s\r\n", sb.ToPtr());
										err = true;
										break;
									}
									sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									if (!sb.Equals(UTF8STRC(")")))
									{
										printf("SQLCommand: Expected ')' after numeric value in UNIQUE KEY/INDEX column list, now is %s\r\n", sb.ToPtr());
										err = true;
										break;
									}
									sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								}
								if (sb.Equals(UTF8STRC(",")))
								{
								}
								else if (sb.Equals(UTF8STRC(")")))
								{
									break;
								}
								else
								{
									printf("SQLCommand: Unexpected word in UNIQUE KEY/INDEX column list: %s\r\n", sb.ToPtr());
									err = true;
									break;
								}
							}
							if (err)
							{
								break;
							}
							sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
							if (sb.EqualsICase(UTF8STRC("USING")))
							{
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (!sb.EqualsICase(UTF8STRC("BTREE")) && !sb.EqualsICase(UTF8STRC("HASH")))
								{
									printf("SQLCommand: Expected index type after USING, now is %s\r\n", sb.ToPtr());
									err = true;
									break;
								}
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
							}
							if (sb.Equals(UTF8STRC(")")))
							{
								NEW_CLASSOPT(cmd, DB::SQL::SQLCreateTableCommand(tab, true));
								tabUsed = true;
								break;
							}
							if (!sb.Equals(UTF8STRC(",")))
							{
								printf("SQLCommand: Unexpected word after UNIQUE KEY/INDEX column list: %s\r\n", sb.ToPtr());
								break;
							}
						}
						else if (sb.EqualsICase(UTF8STRC("CONSTRAINT")) && (sqlType == DB::SQLType::SQLite || sqlType == DB::SQLType::MySQL))
						{
							///////////////////////////////
							UIntOS brkCnt = 0;
							while (true)
							{
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (sb.Equals(UTF8STRC(",")) && brkCnt == 0)
								{
									break;
								}
								else if (sb.Equals(UTF8STRC("(")))
								{
									brkCnt++;
								}
								else if (sb.Equals(UTF8STRC(")")))
								{
									if (brkCnt == 0)
									{
										NEW_CLASSOPT(cmd, DB::SQL::SQLCreateTableCommand(tab, true));
										tabUsed = true;
										break;
									}
									brkCnt--;
								}
								if (*sql == 0)
								{
									break;
								}
							}
							if (tabUsed)
							{
								break;
							}
						}
						else if (SQLUtil::IsReservedWord(sb.ToCString(), sqlType))
						{
							printf("SQLCommand: CREATE TABLE: Unexpected reserved word: %s\r\n", sb.ToPtr());
							break;
						}
						else
						{
							UIntOS colSize;
							UIntOS colDP;
							NN<DB::ColDef> col;
							SQLUtil::ParseColumnWord(sb, sqlType);
							NEW_CLASSNN(col, DB::ColDef(sb.ToCString()));
							sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
							if (sqlType == DB::SQLType::SQLite && (sb.Equals(UTF8STRC(",")) || sb.Equals(UTF8STRC(")"))))
							{

							}
							else if (sb.GetLength() == 0 || IsPunctuation(sb.ToString()))
							{
								printf("SQLCommand: Expected column type, now is %s\r\n", sb.ToPtr());
								col.Delete();
								break;
							}
							else
							{
								Text::StringBuilderUTF8 sb2;
								sb2.Append(sb);
								if (sqlType == DB::SQLType::MySQL && sb.EqualsICase(CSTR("unsigned")))
								{
									sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									if (sb.EqualsICase(CSTR("int")) || sb.EqualsICase(CSTR("bigint")) || sb.EqualsICase(CSTR("smallint")) || sb.EqualsICase(CSTR("tinyint")))
									{
										sb2.AppendUTF8Char(' ');
										sb2.Append(sb);
									}
									else
									{
										printf("SQLCommand: Unexpected word after 'unsigned': %s\r\n", sb.ToPtr());
										col.Delete();
										break;
									}
								}
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (sb.Equals(UTF8STRC("(")))
								{
									sb2.AppendUTF8Char('(');
									sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									if (!sb.ToUIntOS(colSize))
									{
										printf("SQLCommand: Unexpected column size: %s\r\n", sb.ToPtr());
										col.Delete();
										break;
									}
									sb2.Append(sb);
									sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									if (sb.Equals(UTF8STRC(",")))
									{
										sb2.AppendUTF8Char(',');
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
										if (!sb.ToUIntOS(colSize))
										{
											printf("SQLCommand: Unexpected column dp: %s\r\n", sb.ToPtr());
											col.Delete();
											break;
										}
										sb2.Append(sb);
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									}
									if (!sb.Equals(UTF8STRC(")")))
									{
										printf("SQLCommand: Unexpected word %s, expected ')'\r\n", sb.ToPtr());
										col.Delete();
										break;
									}
									sb2.AppendUTF8Char(')');
									sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								}

								if (sb.EqualsICase(UTF8STRC("UNSIGNED")))
								{
									sb2.AppendUTF8Char(' ');
									sb2.Append(sb);
									sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								}

								colSize = 0;
								colDP = 0;
								col->SetNativeType(sb2.ToCString());
								DB::DBUtil::ColType colType = DB::DBUtil::ParseColType(sqlType, sb2.ToString(), colSize, colDP);
								if (colType == DB::DBUtil::CT_Unknown)
								{
									printf("SQLCommand: Unsupported column type: %s\r\n", sb2.ToPtr());
									col.Delete();
									break;
								}
								col->SetColType(colType);
								col->SetColSize(colSize);
								col->SetColDP(colDP);

								Bool err = false;
								while (true)
								{
									if (sb.EqualsICase(UTF8STRC("CONSTRAINT")))
									{
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
										if (sb.GetLength() == 0 || IsPunctuation(sb.ToString()))
										{
											printf("SQLCommand: Unexpected constraint name: %s\r\n", sb.ToPtr());
											err = true;
											break;
										}
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									}
									else if (sb.EqualsICase(UTF8STRC("PRIMARY")))
									{
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
										if (sb.EqualsICase(UTF8STRC("KEY")))
										{
											col->SetPK(true);
											sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
											if (sb.EqualsICase(UTF8STRC("ASC")))
											{
												sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
											}
											else if (sb.EqualsICase(UTF8STRC("DESC")))
											{
												sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
											}
										}
										else
										{
											printf("SQLCommand: Expected 'key' after primary, now is %s\r\n", sb.ToPtr());
											err = true;
											break;
										}
									}
									else if (sb.EqualsICase(UTF8STRC("AUTO_INCREMENT")) && sqlType == DB::SQLType::MySQL)
									{
										col->SetAutoInc(DB::ColDef::AutoIncType::Default, 1, 1);
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									}
									else if (sb.EqualsICase(UTF8STRC("autoincrement")))
									{
										col->SetAutoInc(DB::ColDef::AutoIncType::Default, 1, 1);
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									}
									else if (sb.EqualsICase(UTF8STRC("UNIQUE")))
									{
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									}
									else if (sb.EqualsICase(UTF8STRC("CHARACTER")))
									{
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
										if (sb.EqualsICase(UTF8STRC("SET")))
										{
											sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
										}
										else
										{
											printf("SQLCommand: Expected 'SET' after CHARACTER, now is %s\r\n", sb.ToPtr());
											err = true;
											break;
										}
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									}
									else if (sb.EqualsICase(UTF8STRC("COLLATE")))
									{
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
										if (sb.GetLength() == 0)
										{
											printf("SQLCommand: Unexpected COLLATE value: %s\r\n", sb.ToPtr());
											err = true;
											break;
										}
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									}
									else if (sb.EqualsICase(UTF8STRC("NOT")))
									{
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
										if (sb.EqualsICase(UTF8STRC("NULL")))
										{
											col->SetNotNull(true);
											sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
										}
										else
										{
											printf("SQLCommand: Expected 'NULL' after NOT, now is %s\r\n", sb.ToPtr());
											err = true;
											break;
										}
									}
									else if (sb.EqualsICase(UTF8STRC("COMMENT")))
									{
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
										if (sb.GetLength() == 0)
										{
											printf("SQLCommand: Unexpected comment value: %s\r\n", sb.ToPtr());
											err = true;
											break;
										}
										if (sb.StartsWith('\''))
										{
											sb.RemoveChars(1);
											col->SetComment(sb.ToCString().Substring(1));
										}
										else
										{
											col->SetComment(sb.ToCString());
										}
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
									}
									else if (sb.EqualsICase(UTF8STRC("default")))
									{
										Text::StringBuilderUTF8 sbDef;
										err = NextValue(sql, sbDef, sb, sqlType);
										if (err)
										{
											break;
										}
										else
										{
											col->SetDefVal(sbDef.ToCString());
										}
									}
									else if (sb.EqualsICase(UTF8STRC("ON")))
									{
										sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
										if (!sb.EqualsICase(UTF8STRC("UPDATE")))
										{
											printf("SQLCommand: Expected 'UPDATE' after 'ON', now is %s\r\n", sb.ToPtr());
											err = true;
											break;
										}
										Text::StringBuilderUTF8 sbOnUpdate;
										err = NextValue(sql, sbOnUpdate, sb, sqlType);
										if (err)
										{
											break;
										}
										else
										{
											col->SetOnUpdate(sbOnUpdate.ToCString());
										}
									}
									else if (sb.Equals(UTF8STRC(",")))
									{
										tab->AddCol(col);
										break;
									}
									else if (sb.Equals(UTF8STRC(")")))
									{
										tab->AddCol(col);
										NEW_CLASSOPT(cmd, DB::SQL::SQLCreateTableCommand(tab, true));
										tabUsed = true;
										break;
									}
									else
									{
										printf("SQLCommand: Unknown word found: %s (Column %s)\r\n", sb.ToPtr(), col->GetColName()->v.Ptr());
										err = true;
										break;
									}
								}
								if (err)
								{
									col.Delete();
									break;
								}
								else if (tabUsed)
								{
									break;
								}
							}
						}
					}
					if (cmd.SetTo(nncmd))
					{
						while (true)
						{
							sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
							if (sb.GetLength() == 0 || sb.Equals(UTF8STRC(";")))
							{
								break;
							}
							if (sqlType != SQLType::MySQL)
							{
								printf("SQLCommand: Unexpected word after CREATE TABLE: %s\r\n", sb.ToPtr());
								cmd.Delete();
								break;
							}
							if (sb.EqualsICase(UTF8STRC("ENGINE")))
							{
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (!sb.Equals(UTF8STRC("=")))
								{
									printf("SQLCommand: Expected '=' after ENGINE, now is %s\r\n", sb.ToPtr());
									cmd.Delete();
									break;
								}
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (sb.GetLength() == 0 || sb.Equals(UTF8STRC(";")))
								{
									printf("SQLCommand: Expected engine name after ENGINE =\r\n");
									cmd.Delete();
									break;
								}
								NN<DB::SQL::SQLCreateTableCommand>::ConvertFrom(nncmd)->GetTableDef()->SetEngine(sb.ToCString());
							}
							else if (sb.EqualsICase(UTF8STRC("DEFAULT")))
							{
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (!sb.EqualsICase(UTF8STRC("CHARSET")))
								{
									printf("SQLCommand: Expected 'CHARSET' after 'DEFAULT', now is %s\r\n", sb.ToPtr());
									cmd.Delete();
									break;
								}
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (!sb.Equals(UTF8STRC("=")))
								{
									printf("SQLCommand: Expected '=' after 'DEFAULT CHARSET', now is %s\r\n", sb.ToPtr());
									cmd.Delete();
									break;
								}
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (sb.GetLength() == 0 || sb.Equals(UTF8STRC(";")))
								{
									printf("SQLCommand: Expected charset name after 'DEFAULT CHARSET ='\r\n");
									cmd.Delete();
									break;
								}
								NN<DB::SQL::SQLCreateTableCommand>::ConvertFrom(nncmd)->GetTableDef()->SetCharset(sb.ToCString());
							}
							else if (sb.EqualsICase(UTF8STRC("COLLATE")))
							{
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (!sb.Equals(UTF8STRC("=")))
								{
									printf("SQLCommand: Expected '=' after 'COLLATE', now is %s\r\n", sb.ToPtr());
									cmd.Delete();
									break;
								}
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (sb.GetLength() == 0 || sb.Equals(UTF8STRC(";")))
								{
									printf("SQLCommand: Expected collation name after 'COLLATE ='\r\n");
									cmd.Delete();
									break;
								}
								//NN<DB::SQL::SQLCreateTableCommand>::ConvertFrom(nncmd)->GetTableDef()->SetCollate(sb.ToCString());
							}
							else if (sb.EqualsICase(UTF8STRC("ROW_FORMAT")))
							{
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (!sb.Equals(UTF8STRC("=")))
								{
									printf("SQLCommand: Expected '=' after 'ROW_FORMAT', now is %s\r\n", sb.ToPtr());
									cmd.Delete();
									break;
								}
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (sb.GetLength() == 0 || sb.Equals(UTF8STRC(";")))
								{
									printf("SQLCommand: Expected row format name after 'ROW_FORMAT ='\r\n");
									cmd.Delete();
									break;
								}
								//NN<DB::SQL::SQLCreateTableCommand>::ConvertFrom(nncmd)->GetTableDef()->SetRowFormat(sb.ToCString());
							}
							else if (sb.EqualsICase(UTF8STRC("AUTO_INCREMENT")))
							{
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (!sb.Equals(UTF8STRC("=")))
								{
									printf("SQLCommand: Expected '=' after 'AUTO_INCREMENT', now is %s\r\n", sb.ToPtr());
									cmd.Delete();
									break;
								}
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (sb.GetLength() == 0 || sb.Equals(UTF8STRC(";")))
								{
									printf("SQLCommand: Expected value after 'AUTO_INCREMENT ='\r\n");
									cmd.Delete();
									break;
								}
								Int64 autoInc;
								if (!sb.ToInt64(autoInc))
								{
									printf("SQLCommand: Invalid value for 'AUTO_INCREMENT ='\r\n");
									cmd.Delete();
									break;
								}
								NN<DB::TableDef> tabDef = NN<DB::SQL::SQLCreateTableCommand>::ConvertFrom(nncmd)->GetTableDef();
								Bool found = false;
								UIntOS i = 0;
								UIntOS colCnt = tabDef->GetColCnt();
								NN<DB::ColDef> colDef;
								while (i < colCnt)
								{
									if (tabDef->GetCol(i).SetTo(colDef))
									{
										if (colDef->IsAutoInc())
										{
											found = true;
											colDef->SetAutoInc(DB::ColDef::AutoIncType::Default, autoInc, 1);
											break;
										}
									}
									i++;
								}
								if (!found)
								{
									printf("SQLCommand: No auto-increment column found\r\n");
									cmd.Delete();
									break;
								}
							}
							else if (sb.EqualsICase(UTF8STRC("COMMENT")))
							{
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (!sb.Equals(UTF8STRC("=")))
								{
									printf("SQLCommand: Expected '=' after 'COMMENT', now is %s\r\n", sb.ToPtr());
									cmd.Delete();
									break;
								}
								sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
								if (sb.GetLength() == 0 || sb.Equals(UTF8STRC(";")))
								{
									printf("SQLCommand: Expected comment text after 'COMMENT ='\r\n");
									cmd.Delete();
									break;
								}
								NN<DB::SQL::SQLCreateTableCommand>::ConvertFrom(nncmd)->GetTableDef()->SetComments(sb.ToString());
							}
							else
							{
								printf("SQLCommand: Unexpected word after CREATE TABLE (MySQL): %s\r\n", sb.ToPtr());
								cmd.Delete();
								break;
							}
						}
					}
				}
				if (!tabUsed)
				{
					tab.Delete();
				}
			}
			return cmd;
		}
		else
		{
			printf("SQLCommand: Unknown word after create: %s\r\n", sb.ToPtr());
		}
	}
	else if (sb.EqualsICase(UTF8STRC("DROP")))
	{
		sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		if (sb.EqualsICase(UTF8STRC("TABLE")))
		{
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
			Bool ifExists = false;
			if (sb.EqualsICase(UTF8STRC("IF")))
			{
				sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
				if (sb.EqualsICase(UTF8STRC("EXISTS")))
				{
					ifExists = true;
					sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
				}
				else
				{
					printf("SQLCommand: Expected 'EXISTS' after 'IF', now is %s\r\n", sb.ToPtr());
					return nullptr;
				}
			}
			if (SQLUtil::IsReservedWord(sb.ToCString(), sqlType))
			{
				printf("SQLCommand: Unexpected reserved word: %s\r\n", sb.ToPtr());
				return nullptr;
			}
			SQLUtil::ParseColumnWord(sb, sqlType);
			NN<SQLDropTableCommand> dropCmd;
			NEW_CLASSNN(dropCmd, SQLDropTableCommand(sb.ToCString(), ifExists));
			return dropCmd;
		}
		else
		{
			printf("SQLCommand: Expected 'TABLE' after 'DROP', now is %s\r\n", sb.ToPtr());
			return nullptr;
		}
	}
	else if (sb.EqualsICase(UTF8STRC("INSERT")))
	{
		sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		if (!sb.EqualsICase(UTF8STRC("INTO")))
		{
			printf("SQLCommand: Expected 'INTO' after INSERT, now is %s\r\n", sb.ToPtr());
			return nullptr;
		}
		sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		if (sb.GetLength() == 0)
		{
			printf("SQLCommand: Missing table name after INSERT\r\n");
			return nullptr;
		}
		NN<DB::SQL::SQLObjectPath> objPath;
		NN<DB::SQL::SQLObjectPath> childPath;
		NEW_CLASSNN(objPath, DB::SQL::SQLObjectPath(sb.ToCString(), nullptr));
		while (true)
		{
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
			if (sb.Equals(UTF8STRC(".")))
			{
				sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
				if (sb.GetLength() == 0)
				{
					objPath.Delete();
					return nullptr;
				}
				NEW_CLASSNN(childPath, SQLObjectPath(sb.ToCString(), objPath));
				objPath = childPath;
			}
			else if (sb.Equals(UTF8STRC("(")))
			{
				break;
			}
			else if (sb.EqualsICase(UTF8STRC("VALUES")))
			{
				break;
			}
			else
			{
				printf("SQLCommand: Unknown word after table name: %s\r\n", sb.ToPtr());
				objPath.Delete();
				return nullptr;
			}
		}

		NN<SQLInsertCommand> insCmd;
		NEW_CLASSNN(insCmd, DB::SQL::SQLInsertCommand(objPath));
		cmd = insCmd;
		if (sb.EqualsICase(UTF8STRC("(")))
		{
			while (true)
			{
				sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
				if (sb.GetLength() == 0)
				{
					printf("SQLCommand: Missing table name\r\n");
					cmd.Delete();
					return nullptr;
				}
				ParseColumnName(sb, sqlType);
				insCmd->AddColumn(sb.ToCString());
				sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
				if (sb.Equals(UTF8STRC(",")))
				{
				}
				else if (sb.Equals(UTF8STRC(")")))
				{
					break;
				}
				else
				{
					printf("SQLCommand: Unknown word after column name: %s\r\n", sb.ToPtr());
					cmd.Delete();
					return nullptr;
				}
			}
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		}
		if (!sb.EqualsICase(UTF8STRC("VALUES")))
		{
			printf("SQLCommand: Expected 'VALUES' after column list, now is %s\r\n", sb.ToPtr());
			cmd.Delete();
			return nullptr;
		}
		Data::ArrayListNN<SQLValue> row;
		while (true)
		{
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
			if (!sb.Equals(UTF8STRC("(")))
			{
				printf("SQLCommand: Expected '(' for value list, now is %s\r\n", sb.ToPtr());
				cmd.Delete();
				return nullptr;
			}
			while (true)
			{
				NN<SQLValue> val;
				if (!SQLUtil::ParseValueAndNext(sql, sb, sqlType).SetTo(val))
				{
					printf("SQLCommand: Value list is not supported\r\n");
					cmd.Delete();
					row.DeleteAll();
					return nullptr;
				}
				row.Add(val);
				sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
				if (sb.Equals(UTF8STRC(",")))
				{
				}
				else if (sb.Equals(UTF8STRC(")")))
				{
					break;
				}
				else
				{
					sb.AppendS(sql, 150);
					printf("SQLCommand: INSERT: Unknown word after value: %s\r\n", sb.ToPtr());
					cmd.Delete();
					row.DeleteAll();
					return nullptr;
				}
			}
			if (insCmd->GetColumnCount() != 0 && row.GetCount() != insCmd->GetColumnCount())
			{
				printf("SQLCommand: Value count %d not match column count %d\r\n", (UInt32)row.GetCount(), (UInt32)insCmd->GetColumnCount());
				cmd.Delete();
				row.DeleteAll();
				return nullptr;
			}
			insCmd->AddRow(row);
			row.Clear();
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
			if (sb.Equals(UTF8STRC(",")))
			{
			}
			else if (sb.Equals(UTF8STRC(";")))
			{
				return insCmd;
			}
			else
			{
				printf("SQLCommand: Unknown word after value list: %s\r\n", sb.ToPtr());
				cmd.Delete();
				return nullptr;
			}
		}
	}
	else if (sb.EqualsICase(UTF8STRC("LOCK")) && sqlType == DB::SQLType::MySQL)
	{
		sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		if (!sb.EqualsICase(UTF8STRC("TABLE")) && !sb.EqualsICase(UTF8STRC("TABLES")))
		{
			printf("SQLCommand: Expected 'TABLE' after LOCK, now is %s\r\n", sb.ToPtr());
			cmd.Delete();
			return nullptr;
		}
		Bool multiple = sb.EqualsICase(UTF8STRC("TABLES"));
		Text::StringBuilderUTF8 sbTable;
		NN<SQLLockTableCommand> lockCmd;
		NEW_CLASSNN(lockCmd, DB::SQL::SQLLockTableCommand(multiple));
		while (true)
		{
			sql = SQLUtil::ParseNextWord(sql, sbTable, sqlType);
			if (sbTable.GetLength() == 0)
			{
				printf("SQLCommand: Missing table name for LOCK\r\n");
				cmd.Delete();
				return nullptr;
			}
			if (SQLUtil::IsReservedWord(sbTable.ToCString(), sqlType))
			{
				printf("SQLCommand: Table name cannot be a reserved word: %s\r\n", sbTable.ToPtr());
				cmd.Delete();
				return nullptr;
			}
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
			if (sb.EqualsICase(CSTR("READ")))
			{
				sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
				if (sb.EqualsICase(CSTR("LOCAL")))
				{
					sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
					lockCmd->AddTable(sbTable.ToCString(), SQLLockTableCommand::LockType::LocalRead);
				}
				else
				{
					lockCmd->AddTable(sbTable.ToCString(), SQLLockTableCommand::LockType::Read);
				}
			}
			else if (sb.EqualsICase(CSTR("WRITE")))
			{
				sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
				lockCmd->AddTable(sbTable.ToCString(), SQLLockTableCommand::LockType::Write);
			}
			else
			{
				printf("SQLCommand: Unknown lock type: %s\r\n", sb.ToPtr());
				cmd.Delete();
				return nullptr;
			}
			if (sb.leng == 0 || sb.Equals(UTF8STRC(";")))
			{
				return lockCmd;
			}
			if (!sb.Equals(UTF8STRC(",")))
			{
				printf("SQLCommand: Expected ',' between table names, now is %s\r\n", sb.ToPtr());
				cmd.Delete();
				return nullptr;
			}
			else if (!multiple)
			{
				printf("SQLCommand: Multiple table lock not allowed\r\n");
				cmd.Delete();
				return nullptr;
			}
		}
	}
	else if (sb.EqualsICase(UTF8STRC("SELECT")))
	{
		NN<SQLSelectCommand> selCmd;
		NEW_CLASSNN(selCmd, DB::SQL::SQLSelectCommand());
		cmd = selCmd;
		NN<SQLValue> val;
		while (true)
		{
			if (!SQLUtil::ParseValueAndNext(sql, sb, sqlType).SetTo(val))
			{
				printf("SQLCommand: Select list is not supported\r\n");
				cmd.Delete();
				return nullptr;
			}
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
			if (sb.Equals(UTF8STRC(",")))
			{
				selCmd->AddColumn(val, nullptr);
			}
			else if (sb.EqualsICase(UTF8STRC("FROM")) || sb.EqualsICase(UTF8STRC("WHERE")) || sb.EqualsICase(UTF8STRC("GROUP")) || sb.EqualsICase(UTF8STRC("ORDER")) || sb.EqualsICase(UTF8STRC("LIMIT")))
			{
				selCmd->AddColumn(val, nullptr);
				break;
			}
			else if (sb.Equals(UTF8STRC(";")) || sb.Equals(UTF8STRC(")")))
			{
				selCmd->AddColumn(val, nullptr);
				return selCmd;
			}
			else
			{
				if (sb.EqualsICase(UTF8STRC("AS")))
				{
					sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
				}
				if (sb.GetLength() == 0)
				{
					printf("SQLCommand: Missing column alias\r\n");
					cmd.Delete();
					val.Delete();
					return nullptr;
				}
				else if (IsPunctuation(sb.ToString()))
				{
					printf("SQLCommand: Expect column alias, now is %s\r\n", sb.ToPtr());
					cmd.Delete();
					val.Delete();
					return nullptr;
				}
				else
				{
					selCmd->AddColumn(val, sb.ToCString());
				}
			}
		}
		printf("SQLCommand: Not support select command after select list: %s\r\n", sb.v.Ptr());
		cmd.Delete();
		return nullptr;
	}
	else if (sb.EqualsICase(UTF8STRC("SET")))
	{
		sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		if (sb.GetLength() == 0)
		{
			printf("SQLCommand: Missing database name\r\n");
			return nullptr;
		}
		DB::SQL::SQLSetConfigCommand::ConfigLife cfgLife = DB::SQL::SQLSetConfigCommand::ConfigLife::Default;
		if (sb.EqualsICase(UTF8STRC("SESSION")))
		{
			cfgLife = DB::SQL::SQLSetConfigCommand::ConfigLife::Session;
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		}
		else if (sb.EqualsICase(UTF8STRC("LOCAL")))
		{
			cfgLife = DB::SQL::SQLSetConfigCommand::ConfigLife::Local;
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		}
		if (sb.GetLength() == 0)
		{
			printf("SQLCommand: Missing config name\r\n");
			return nullptr;
		}
		NN<Text::String> cfgName = Text::String::New(sb.ToCString());
		sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		if (!sb.Equals(UTF8STRC("=")) && !sb.EqualsICase(UTF8STRC("TO")))
		{
			printf("SQLCommand: Expected '=' or 'TO', now is %s\r\n", sb.ToPtr());
			cfgName->Release();
			return nullptr;
		}
		Text::CString cfgVal = nullptr;
		sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		if (sb.GetLength() == 0)
		{
			printf("SQLCommand: Missing config value\r\n");
			cfgName->Release();
			return nullptr;
		}
		else if (sb.EqualsICase(UTF8STRC("DEFAULT")))
		{
		}
		else
		{
			cfgVal = sb.ToCString();
		}
		NEW_CLASSOPT(cmd, DB::SQL::SQLSetConfigCommand(cfgLife, cfgName, cfgVal));
		cfgName->Release();
	}
	else if (sb.EqualsICase(UTF8STRC("SHOW")) && sqlType == DB::SQLType::MySQL)
	{
		sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		if (sb.EqualsICase(UTF8STRC("DATABASES")))
		{
			NEW_CLASSOPT(cmd, DB::SQL::SQLShowDatabasesCommand());
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
			if (sb.leng == 0)
			{
			}
			else
			{
				printf("SQLCommand: Unknown word after show database: %s\r\n", sb.ToPtr());
			}
		}
		else
		{
			printf("SQLCommand: Unknown word after show: %s\r\n", sb.ToPtr());
		}
	}
	else if (sb.EqualsICase(UTF8STRC("UNLOCK")) && sqlType == DB::SQLType::MySQL)
	{
		sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		Bool multiple = false;
		if (sb.EqualsICase(UTF8STRC("TABLES")))
		{
			multiple = true;
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		}
		else if (sb.EqualsICase(UTF8STRC("TABLE")))
		{
			multiple = false;
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		}
		else
		{
			printf("SQLCommand: Expected 'TABLE' or 'TABLES' after 'UNLOCK', now is %s\r\n", sb.ToPtr());
			return nullptr;
		}
		if (sb.GetLength() != 0 && !sb.Equals(UTF8STRC(";")))
		{
			printf("SQLCommand: Unknown word after unlock table(s): %s\r\n", sb.ToPtr());
			return nullptr;
		}
		NEW_CLASSOPT(cmd, DB::SQL::SQLUnlockTableCommand(multiple));
		return cmd;
	}
	else if (sb.EqualsICase(UTF8STRC("USE")))
	{
		sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
		if (sb.GetLength() == 0)
		{
			printf("SQLCommand: Missing database name\r\n");
		}
		else if (IsPunctuation(sb.ToString()))
		{
			printf("SQLCommand: Expect database name, now is %s\r\n", sb.ToPtr());
		}
		else
		{
			SQLUtil::ParseColumnWord(sb, sqlType);
			NEW_CLASSOPT(cmd, DB::SQL::SQLUseCommand(sb.ToCString()));
			sql = SQLUtil::ParseNextWord(sql, sb, sqlType);
			if (sb.leng == 0)
			{
			}
			else
			{
				printf("SQLCommand: Unknown word after use: %s\r\n", sb.ToPtr());
			}
		}
	}
	else
	{
		printf("SQLCommand: Unknown word: %s\r\n", sb.ToPtr());
	}
	return cmd;
}
