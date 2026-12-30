#include "Stdafx.h"
#include "DB/SQL/SQLFunctionValue.h"
#include "DB/SQL/SQLObjectPath.h"
#include "DB/SQL/SQLUtil.h"
#include "DB/SQL/SQLValueBool.h"
#include "DB/SQL/SQLValueF64.h"
#include "DB/SQL/SQLValueI32.h"
#include "DB/SQL/SQLValueI64.h"
#include "DB/SQL/SQLValueNull.h"
#include "DB/SQL/SQLValueString.h"

void DB::SQL::SQLUtil::ParseNextWord(NN<ParseSession> sess, NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType)
{
	sb->ClearStr();
	UIntOS currIndex = sess->currIndex;
	UIntOS startIndex = INVALID_INDEX;
	NN<Text::StringBuilderUTF8> sbBuffer = sess->sbBuffer;
	UTF8Char endChar = 0;
	UTF8Char escChar = 0;
	UTF8Char c;
	Bool isNumber = false;
	while (true)
	{
		if (currIndex >= sbBuffer->leng)
		{
			if (startIndex != INVALID_INDEX)
			{
				sbBuffer->SetSubstr(startIndex);
				startIndex = 0;
				currIndex = sbBuffer->leng;
			}
			else
			{
				sbBuffer->ClearStr();
				currIndex = 0;
			}
			if (!sess->reader->ReadLine(sbBuffer, 4096))
			{
				if (startIndex != INVALID_INDEX)
				{
					sb->AppendC(&sbBuffer->v[startIndex], currIndex - startIndex);
				}
				sess->currIndex = currIndex;
				return;
			}
			sess->reader->GetLastLineBreak(sbBuffer);
		}
		c = sbBuffer->v[currIndex++];
		if (currIndex >= sbBuffer->leng)
		{
			if (sess->reader->ReadLine(sbBuffer, 4096))
			{
				sess->reader->GetLastLineBreak(sbBuffer);
			}
		}
		if (endChar != 0)
		{
			if (c == endChar)
			{
				if (sbBuffer->v[currIndex] == endChar)
				{
					currIndex++;
				}
				else if (startIndex != INVALID_INDEX)
				{
					sb->AppendC(&sbBuffer->v[startIndex], currIndex - startIndex);
					sess->currIndex = currIndex;
					return;
				}
			}
			else if (c == escChar)
			{
				if (currIndex < sbBuffer->leng)
				{
					currIndex++;
				}
			}
		}
		else if (c == ';')
		{
			currIndex--;
			if (startIndex != INVALID_INDEX)
			{
				sb->AppendC(&sbBuffer->v[startIndex], currIndex - startIndex);
			}
			else
			{
				sb->AppendUTF8Char(c);
			}
			sess->currIndex = currIndex;
			return;
		}
		else if (c == ' ' || c == '\t' || c == '\r' || c == '\n')
		{
			if (startIndex != INVALID_INDEX)
			{
				sb->AppendC(&sbBuffer->v[startIndex], currIndex - startIndex - 1);
				sess->currIndex = currIndex;
				return;
			}
		}
		else if (c == '<')
		{
			if (startIndex != INVALID_INDEX)
			{
				sb->AppendC(&sbBuffer->v[startIndex], currIndex - startIndex - 1);
				sess->currIndex = currIndex - 1;
				return;
			}
			else
			{
				sb->AppendUTF8Char(c);
				if (sbBuffer->v[currIndex] == '=' || sbBuffer->v[currIndex] == '>')
				{
					sb->AppendUTF8Char(sbBuffer->v[currIndex++]);
				}
				sess->currIndex = currIndex;
				return;
			}
		}
		else if (c == '>')
		{
			if (startIndex != INVALID_INDEX)
			{
				sb->AppendC(&sbBuffer->v[startIndex], currIndex - startIndex - 1);
				sess->currIndex = currIndex - 1;
				return;
			}
			else
			{
				sb->AppendUTF8Char(c);
				if (sbBuffer->v[currIndex] == '=')
				{
					sb->AppendUTF8Char(sbBuffer->v[currIndex++]);
				}
				sess->currIndex = currIndex;
				return;
			}
		}
		else if (c == '!' && sbBuffer->v[currIndex] == '=')
		{
			if (startIndex != INVALID_INDEX)
			{
				sb->AppendC(&sbBuffer->v[startIndex], currIndex - startIndex - 1);
				sess->currIndex = currIndex - 1;
				return;
			}
			else
			{
				sb->AppendUTF8Char(c);
				sb->AppendUTF8Char(sbBuffer->v[currIndex++]);
				sess->currIndex = currIndex;
				return;
			}
		}
		else if (c == '(' || c == ')' || c == ',' || c == '=')
		{
			if (startIndex != INVALID_INDEX)
			{
				sb->AppendC(&sbBuffer->v[startIndex], currIndex - startIndex - 1);
				sess->currIndex = currIndex - 1;
				return;
			}
			else
			{
				sb->AppendUTF8Char(c);
				sess->currIndex = currIndex;
				return;
			}
		}
		else if (c == '.' && !isNumber)
		{
			if (startIndex != INVALID_INDEX)
			{
				sb->AppendC(&sbBuffer->v[startIndex], currIndex - startIndex - 1);
				sess->currIndex = currIndex - 1;
				return;
			}
			else
			{
				sb->AppendUTF8Char(c);
				sess->currIndex = currIndex;
				return;
			}
		}
		else
		{
			if (startIndex == INVALID_INDEX)
			{
				startIndex = currIndex - 1;
				if (c == '-' && sbBuffer->v[currIndex] >= '0' && sbBuffer->v[currIndex] <= '9')
				{
					isNumber = true;
				}
				else
				{
					isNumber = (c >= '0' && c <= '9');
				}
				if (c == '\'')
				{
					endChar = '\'';
					if (sqlType == DB::SQLType::MySQL)
					{
						escChar = '\\';
					}
				}
				else if (c == '[' && sqlType == DB::SQLType::MSSQL)
				{
					endChar = ']';
				}
				else if (c == '`' && sqlType == DB::SQLType::MySQL)
				{
					endChar = '`';
				}
				else if (c == 'N' && sqlType == DB::SQLType::MSSQL && sbBuffer->v[currIndex] == '\'')
				{
					currIndex++;
					endChar = '\'';
				}
				else if (c == '\"' && sqlType == DB::SQLType::PostgreSQL)
				{
					endChar = '\"';
				}
			}
		}
	}
}

Optional<DB::SQL::SQLValue> DB::SQL::SQLUtil::ParseNativeValue(Text::CStringNZ val, DB::SQLType sqlType)
{
	NN<SQLValue> item;
	Int32 i32;
	Int64 i64;
	Double dblVal;
	if (val.leng > 1 && val.v[0] == '\'' && val.v[val.leng - 1] == '\'')
	{
		if (sqlType == DB::SQLType::MySQL || sqlType == DB::SQLType::MySQLU8MB4)
		{
			NN<Text::String> s = Text::String::New(val.leng - 2);
			UnsafeArray<const UTF8Char> arr = val.v + 1;
			UIntOS leng = val.leng - 2;
			UnsafeArray<UTF8Char> destPtr = s->v;
			UTF8Char c;
			while (leng-- > 0)
			{
				c = *arr++;
				if (c == '\\' && leng > 0)
				{
					c = *arr++;
					leng--;
					switch (c)
					{
					case '0':
						c = '\0';
						break;
					case 'b':
						c = '\b';
						break;
					case 'n':
						c = '\n';
						break;
					case 'r':
						c = '\r';
						break;
					case 't':
						c = '\t';
						break;
					case 'Z':
						c = 26;
						break;
					case '\\':
						c = '\\';
						break;
					case '\'':
						c = '\'';
						break;
					case '\"':
						c = '\"';
						break;
					default:
						*destPtr++ = '\\';
						break;
					}
					*destPtr++ = c;
				}
				else
				{
					*destPtr++ = c;
				}
			}
			*destPtr = 0;
			s->leng = (UIntOS)(destPtr - s->v);
			NEW_CLASSNN(item, DB::SQL::SQLValueString(s->ToCString()));
			s->Release();
		}
		else
		{
			NEW_CLASSNN(item, DB::SQL::SQLValueString(Text::CStringNZ(val.v + 1, val.leng - 2)));
		}
		return item;
	}
	else if (val.ToInt32(i32))
	{
		NEW_CLASSNN(item, DB::SQL::SQLValueI32(i32));
		return item;
	}
	else if (val.ToInt64(i64))
	{
		NEW_CLASSNN(item, DB::SQL::SQLValueI64(i64));
		return item;
	}
	else if (val.ToDouble(dblVal))
	{
		NEW_CLASSNN(item, DB::SQL::SQLValueF64(dblVal));
		return item;
	}
	else if (val.EqualsICase(UTF8STRC("TRUE")))
	{
		NEW_CLASSNN(item, DB::SQL::SQLValueBool(true));
		return item;
	}
	else if (val.EqualsICase(UTF8STRC("FALSE")))
	{
		NEW_CLASSNN(item, DB::SQL::SQLValueBool(false));
		return item;
	}
	else if (val.EqualsICase(UTF8STRC("NULL")))
	{
		NEW_CLASSNN(item, DB::SQL::SQLValueNull());
		return item;
	}
	else
	{
		return nullptr;
	}
	return nullptr;
}

Optional<DB::SQL::SQLValue> DB::SQL::SQLUtil::ParseValueAndNext(NN<ParseSession> sess, NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType)
{
	ParseNextWord(sess, sb, sqlType);
	if (sb->GetLength() == 0)
		return nullptr;
	NN<SQLValue> val;
	if (ParseNativeValue(sb->ToCString(), sqlType).SetTo(val))
	{
		return val;
	}
	NN<SQLObjectPath> objPath;
	NN<SQLObjectPath> childPath;
	NEW_CLASSNN(objPath, SQLObjectPath(sb->ToCString(), nullptr));
	while (true)
	{
		ParseNextWord(sess, sb, sqlType);
		if (sb->GetLength() == 0)
		{
			objPath.Delete();
			return nullptr;
		}
		if (sb->Equals(UTF8STRC(".")))
		{
			ParseNextWord(sess, sb, sqlType);
			if (sb->GetLength() == 0)
			{
				objPath.Delete();
				return nullptr;
			}
			NEW_CLASSNN(childPath, SQLObjectPath(sb->ToCString(), objPath));
			objPath = childPath;
		}
		else if (sb->Equals(UTF8STRC("(")))
		{
			NN<SQLFunctionValue> func;
			NN<SQLValue> param;
			NEW_CLASSNN(func, SQLFunctionValue(objPath));
			if (!ParseValueAndNext(sess, sb, sqlType).SetTo(param))
			{
				ParseNextWord(sess, sb, sqlType);
				if (!sb->Equals(UTF8STRC(")")))
				{
					func.Delete();
					return nullptr;
				}
				return func;
			}
			func->AddParam(param);
			while (true)
			{
				ParseNextWord(sess, sb, sqlType);
				if (sb->Equals(UTF8STRC(")")))
				{
					return func;
				}
				else if (!sb->Equals(UTF8STRC(",")))
				{
					func.Delete();
					return nullptr;
				}
				if (!ParseValueAndNext(sess, sb, sqlType).SetTo(param))
				{
					func.Delete();
					return nullptr;
				}
				func->AddParam(param);
			}
			return nullptr;
		}
		else
		{
			if (sess->currIndex < sb->leng)
			{
				sess->sbBuffer.AllocLeng(sb->leng);
				MemCopyO(&sess->sbBuffer.v[sess->currIndex + sb->leng], &sess->sbBuffer.v[sess->currIndex], sess->sbBuffer.leng - sess->currIndex);
				sess->currIndex += sb->leng;
			}
			MemCopyNO(&sess->sbBuffer.v[sess->currIndex - sb->leng], &sb->v[0], sb->leng);
			sess->currIndex -= sb->leng;
			return objPath;
		}
	}
	return nullptr;
}

void DB::SQL::SQLUtil::ParseColumnWord(NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType)
{
	if (sqlType == DB::SQLType::MSSQL)
	{
		if (sb->StartsWith('[') && sb->EndsWith(']'))
		{
			sb->RemoveChars(1);
			sb->SetSubstr(1);
		}
	}
	else if (sqlType == DB::SQLType::MySQL)
	{
		if (sb->StartsWith('`') && sb->EndsWith('`'))
		{
			sb->RemoveChars(1);
			sb->SetSubstr(1);
		}
	}
	else if (sqlType == DB::SQLType::PostgreSQL || sqlType == DB::SQLType::SQLite)
	{
		if (sb->StartsWith('\"') && sb->EndsWith('\"'))
		{
			sb->RemoveChars(1);
			sb->SetSubstr(1);
		}
	}
}

Bool DB::SQL::SQLUtil::IsReservedWord(Text::CStringNZ word, DB::SQLType sqlType)
{
	UnsafeArray<Text::CStringZ> reservedWords;
	UIntOS wordCount;
	if (sqlType == DB::SQLType::MSSQL)
	{
		// SQL Server 17 (2025)
		static Text::CStringZ mssqlReservedWords[] = {
			CSTR("ADD"), CSTR("ALL"), CSTR("ALTER"), CSTR("AND"), CSTR("ANY"),
			CSTR("AS"), CSTR("ASC"), CSTR("AUTHORIZATION"), CSTR("BACKUP"), CSTR("BEGIN"),
			CSTR("BETWEEN"), CSTR("BREAK"), CSTR("BROWSE"), CSTR("BULK"), CSTR("BY"),
			CSTR("CASCADE"), CSTR("CASE"), CSTR("CHECK"), CSTR("CHECKPOINT"), CSTR("CLOSE"),
			CSTR("CLUSTERED"), CSTR("COALESCE"), CSTR("COLLATE"), CSTR("COLUMN"), CSTR("COMMIT"),
			CSTR("COMPUTE"), CSTR("CONSTRAINT"), CSTR("CONTAINS"), CSTR("CONTAINSTABLE"), CSTR("CONTINUE"),
			CSTR("CONVERT"), CSTR("CREATE"), CSTR("CROSS"), CSTR("CURRENT"), CSTR("CURRENT_DATE"),
			CSTR("CURRENT_TIME"), CSTR("CURRENT_TIMESTAMP"), CSTR("CURRENT_USER"), CSTR("CURSOR"), CSTR("DATABASE"),
			CSTR("DBCC"), CSTR("DEALLOCATE"), CSTR("DECLARE"), CSTR("DEFAULT"), CSTR("DELETE"),
			CSTR("DENY"), CSTR("DESC"), CSTR("DISK"), CSTR("DISTINCT"), CSTR("DISTRIBUTED"),
			CSTR("DOUBLE"), CSTR("DROP"), CSTR("DUMP"), CSTR("ELSE"), CSTR("END"),
			CSTR("ERRLVL"), CSTR("ESCAPE"), CSTR("EXCEPT"), CSTR("EXEC"), CSTR("EXECUTE"),
			CSTR("EXISTS"), CSTR("EXIT"), CSTR("EXTERNAL"), CSTR("FETCH"), CSTR("FILE"),
			CSTR("FILLFACTOR"), CSTR("FOR"), CSTR("FOREIGN"), CSTR("FREETEXT"), CSTR("FREETEXTTABLE"),
			CSTR("FROM"), CSTR("FULL"), CSTR("FUNCTION"), CSTR("GOTO"), CSTR("GRANT"),
			CSTR("GROUP"), CSTR("HAVING"), CSTR("HOLDLOCK"), CSTR("IDENTITY"), CSTR("IDENTITYCOL"),
			CSTR("IDENTITY_INSERT"), CSTR("IF"), CSTR("IN"), CSTR("INDEX"), CSTR("INNER"),
			CSTR("INSERT"), CSTR("INTERSECT"), CSTR("INTO"), CSTR("IS"), CSTR("JOIN"),
			CSTR("KEY"), CSTR("KILL"), CSTR("LEFT"), CSTR("LIKE"), CSTR("LINENO"),
			CSTR("LOAD"), CSTR("MERGE"), CSTR("NATIONAL"), CSTR("NOCHECK"), CSTR("NONCLUSTERED"),
			CSTR("NOT"), CSTR("NULL"), CSTR("NULLIF"), CSTR("OF"), CSTR("OFF"),
			CSTR("OFFSETS"), CSTR("ON"), CSTR("OPEN"), CSTR("OPENDATASOURCE"), CSTR("OPENQUERY"),
			CSTR("OPENROWSET"), CSTR("OPENXML"), CSTR("OPTION"), CSTR("OR"), CSTR("ORDER"),
			CSTR("OUTER"), CSTR("OVER"), CSTR("PERCENT"), CSTR("PIVOT"), CSTR("PLAN"),
			CSTR("PRECISION"), CSTR("PRIMARY"), CSTR("PRINT"), CSTR("PROC"), CSTR("PROCEDURE"),
			CSTR("PUBLIC"), CSTR("RAISERROR"), CSTR("READ"), CSTR("READTEXT"), CSTR("RECONFIGURE"),
			CSTR("REFERENCES"), CSTR("REPLICATION"), CSTR("RESTORE"), CSTR("RESTRICT"), CSTR("RETURN"),
			CSTR("REVERT"), CSTR("REVOKE"), CSTR("RIGHT"), CSTR("ROLLBACK"), CSTR("ROWCOUNT"),
			CSTR("ROWGUIDCOL"), CSTR("RULE"), CSTR("SAVE"), CSTR("SCHEMA"), CSTR("SECURITYAUDIT"),
			CSTR("SELECT"), CSTR("SEMANTICKEYPHRASETABLE"), CSTR("SEMANTICSIMILARITYDETAILSTABLE"), CSTR("SEMANTICSIMILARITYTABLE"), CSTR("SESSION_USER"),
			CSTR("SET"), CSTR("SETUSER"), CSTR("SHUTDOWN"), CSTR("SOME"), CSTR("STATISTICS"),
			CSTR("SYSTEM_USER"), CSTR("TABLE"), CSTR("TABLESAMPLE"), CSTR("TEXTSIZE"), CSTR("THEN"),
			CSTR("TO"), CSTR("TOP"), CSTR("TRAN"), CSTR("TRANSACTION"), CSTR("TRIGGER"),
			CSTR("TRUNCATE"), CSTR("TRY_CONVERT"), CSTR("TSEQUAL"), CSTR("UNION"), CSTR("UNIQUE"),
			CSTR("UNPIVOT"), CSTR("UPDATE"), CSTR("UPDATETEXT"), CSTR("USE"), CSTR("USER"),
			CSTR("VALUES"), CSTR("VARYING"), CSTR("VIEW"), CSTR("WAITFOR"), CSTR("WHEN"),
			CSTR("WHERE"), CSTR("WHILE"), CSTR("WITH"), CSTR("WITHIN GROUP"), CSTR("WRITETEXT")
		};
		wordCount = sizeof(mssqlReservedWords) / sizeof(mssqlReservedWords[0]);
		reservedWords = mssqlReservedWords;
	}
	else if (sqlType == DB::SQLType::MySQL)
	{
		// MySQL 9.7 reserved keywords: https://dev.mysql.com/doc/refman/9.7/en/keywords.html
		static Text::CStringZ mysqlReservedWords[] = {
			CSTR("ACCESSIBLE"), CSTR("ADD"), CSTR("ALL"),
			CSTR("ALTER"), CSTR("ANALYZE"), CSTR("AND"),
			CSTR("AS"), CSTR("ASC"), CSTR("ASENSITIVE"),
			CSTR("BEFORE"), CSTR("BETWEEN"), CSTR("BIGINT"),
			CSTR("BINARY"), CSTR("BLOB"), CSTR("BOTH"),
			CSTR("BY"), CSTR("CALL"), CSTR("CASCADE"),
			CSTR("CASE"), CSTR("CHANGE"), CSTR("CHAR"),
			CSTR("CHARACTER"), CSTR("CHECK"), CSTR("COLLATE"),
			CSTR("COLUMN"), CSTR("CONDITION"), CSTR("CONSTRAINT"),
			CSTR("CONTINUE"), CSTR("CONVERT"), CSTR("CREATE"),
			CSTR("CROSS"), CSTR("CUBE"), CSTR("CUME_DIST"),
			CSTR("CURRENT_DATE"), CSTR("CURRENT_TIME"), CSTR("CURRENT_TIMESTAMP"),
			CSTR("CURRENT_USER"), CSTR("CURSOR"), CSTR("DATABASE"),
			CSTR("DATABASES"), CSTR("DAY_HOUR"), CSTR("DAY_MICROSECOND"),
			CSTR("DAY_MINUTE"), CSTR("DAY_SECOND"), CSTR("DEC"),
			CSTR("DECIMAL"), CSTR("DECLARE"), CSTR("DEFAULT"),
			CSTR("DELAYED"), CSTR("DELETE"), CSTR("DENSE_RANK"),
			CSTR("DESC"), CSTR("DESCRIBE"), CSTR("DETERMINISTIC"),
			CSTR("DISTINCT"), CSTR("DISTINCTROW"), CSTR("DIV"),
			CSTR("DOUBLE"), CSTR("DROP"), CSTR("DUAL"),
			CSTR("EACH"), CSTR("ELSE"), CSTR("ELSEIF"),
			CSTR("EMPTY"), CSTR("ENCLOSED"), CSTR("ESCAPED"),
			CSTR("EXCEPT"), CSTR("EXISTS"), CSTR("EXIT"),
			CSTR("EXPLAIN"), CSTR("EXTERNAL"), CSTR("FALSE"),
			CSTR("FETCH"), CSTR("FIRST_VALUE"), CSTR("FLOAT"),
			CSTR("FLOAT4"), CSTR("FLOAT8"), CSTR("FOR"),
			CSTR("FORCE"), CSTR("FOREIGN"), CSTR("FROM"),
			CSTR("FULLTEXT"), CSTR("FUNCTION"), CSTR("GENERATED"),
			CSTR("GET"), CSTR("GRANT"), CSTR("GROUP"),
			CSTR("GROUPING"), CSTR("GROUPS"), CSTR("HAVING"),
			CSTR("HIGH_PRIORITY"), CSTR("HOUR_MICROSECOND"), CSTR("HOUR_MINUTE"),
			CSTR("HOUR_SECOND"), CSTR("IF"), CSTR("IGNORE"),
			CSTR("IN"), CSTR("INDEX"), CSTR("INFILE"),
			CSTR("INNER"), CSTR("INOUT"), CSTR("INSENSITIVE"),
			CSTR("INSERT"), CSTR("INT"), CSTR("INT1"),
			CSTR("INT2"), CSTR("INT3"), CSTR("INT4"),
			CSTR("INT8"), CSTR("INTEGER"), CSTR("INTERSECT"),
			CSTR("INTERVAL"), CSTR("INTO"), CSTR("IO_AFTER_GTIDS"),
			CSTR("IO_BEFORE_GTIDS"), CSTR("IS"), CSTR("ITERATE"),
			CSTR("JOIN"), CSTR("JSON_TABLE"), CSTR("KEY"),
			CSTR("KEYS"), CSTR("KILL"), CSTR("LAG"),
			CSTR("LAST_VALUE"), CSTR("LATERAL"), CSTR("LEAD"),
			CSTR("LEADING"), CSTR("LEAVE"), CSTR("LEFT"),
			CSTR("LIBRARY"), CSTR("LIKE"), CSTR("LIMIT"),
			CSTR("LINEAR"), CSTR("LINES"), CSTR("LOAD"),
			CSTR("LOCALTIME"), CSTR("LOCALTIMESTAMP"), CSTR("LOCK"),
			CSTR("LONG"), CSTR("LONGBLOB"), CSTR("LONGTEXT"),
			CSTR("LOOP"), CSTR("LOW_PRIORITY"), CSTR("MATCH"),
			CSTR("MAXVALUE"), CSTR("MEDIUMBLOB"), CSTR("MEDIUMINT"),
			CSTR("MEDIUMTEXT"), CSTR("MIDDLEINT"), CSTR("MINUTE_MICROSECOND"),
			CSTR("MINUTE_SECOND"), CSTR("MOD"), CSTR("MODIFIES"),
			CSTR("NATURAL"), CSTR("NOT"), CSTR("NO_WRITE_TO_BINLOG"),
			CSTR("NTH_VALUE"), CSTR("NTILE"), CSTR("NULL"),
			CSTR("NUMERIC"), CSTR("OF"), CSTR("ON"),
			CSTR("OPTIMIZE"), CSTR("OPTIMIZER_COSTS"), CSTR("OPTION"),
			CSTR("OPTIONALLY"), CSTR("OR"), CSTR("ORDER"),
			CSTR("OUT"), CSTR("OUTER"), CSTR("OUTFILE"),
			CSTR("OVER"), CSTR("PARTITION"), CSTR("PERCENT_RANK"),
			CSTR("PRECISION"), CSTR("PRIMARY"), CSTR("PROCEDURE"),
			CSTR("PURGE"), CSTR("QUALIFY"), CSTR("RANGE"),
			CSTR("RANK"), CSTR("READ"), CSTR("READS"),
			CSTR("READ_WRITE"), CSTR("REAL"), CSTR("RECURSIVE"),
			CSTR("REFERENCES"), CSTR("REGEXP"), CSTR("RELEASE"),
			CSTR("RENAME"), CSTR("REPEAT"), CSTR("REPLACE"),
			CSTR("REQUIRE"), CSTR("RESIGNAL"), CSTR("RESTRICT"),
			CSTR("RETURN"), CSTR("REVOKE"), CSTR("RIGHT"),
			CSTR("RLIKE"), CSTR("ROW"), CSTR("ROWS"),
			CSTR("ROW_NUMBER"), CSTR("SCHEMA"), CSTR("SCHEMAS"),
			CSTR("SECOND_MICROSECOND"), CSTR("SELECT"), CSTR("SENSITIVE"),
			CSTR("SEPARATOR"), CSTR("SET"), CSTR("SHOW"),
			CSTR("SIGNAL"), CSTR("SMALLINT"), CSTR("SPATIAL"),
			CSTR("SPECIFIC"), CSTR("SQL"), CSTR("SQLEXCEPTION"),
			CSTR("SQLSTATE"), CSTR("SQLWARNING"), CSTR("SQL_BIG_RESULT"),
			CSTR("SQL_CALC_FOUND_ROWS"), CSTR("SQL_SMALL_RESULT"), CSTR("SSL"),
			CSTR("STARTING"), CSTR("STORED"), CSTR("STRAIGHT_JOIN"),
			CSTR("SYSTEM"), CSTR("TABLE"), CSTR("TABLESAMPLE"),
			CSTR("TERMINATED"), CSTR("THEN"), CSTR("TINYBLOB"),
			CSTR("TINYINT"), CSTR("TINYTEXT"), CSTR("TO"),
			CSTR("TRAILING"), CSTR("TRIGGER"), CSTR("TRUE"),
			CSTR("UNDO"), CSTR("UNION"), CSTR("UNIQUE"),
			CSTR("UNLOCK"), CSTR("UNSIGNED"), CSTR("UPDATE"),
			CSTR("USAGE"), CSTR("USE"), CSTR("USING"),
			CSTR("UTC_DATE"), CSTR("UTC_TIME"), CSTR("UTC_TIMESTAMP"),
			CSTR("VALUES"), CSTR("VARBINARY"), CSTR("VARCHAR"),
			CSTR("VARCHARACTER"), CSTR("VARYING"), CSTR("VIRTUAL"),
			CSTR("WHEN"), CSTR("WHERE"), CSTR("WHILE"),
			CSTR("WINDOW"), CSTR("WITH"), CSTR("WRITE"),
			CSTR("XOR"), CSTR("YEAR_MONTH"), CSTR("ZEROFILL"),
			CSTR("_FILENAME")
		};
		wordCount = sizeof(mysqlReservedWords) / sizeof(mysqlReservedWords[0]);
		reservedWords = mysqlReservedWords;
	}
	else if (sqlType == DB::SQLType::PostgreSQL)
	{
		// PostgreSQL 19 keywords: https://www.postgresql.org/docs/current/sql-keywords-appendix.html
		static Text::CStringZ postgresqlReservedWords[] = {
			CSTR("ALL"), CSTR("ANALYSE"), CSTR("ANALYZE"),
			CSTR("AND"), CSTR("ANY"), CSTR("ARRAY"),
			CSTR("AS"), CSTR("ASC"), CSTR("ASYMMETRIC"),
			CSTR("AUTHORIZATION"), CSTR("BINARY"), CSTR("BOTH"),
			CSTR("CASE"), CSTR("CAST"), CSTR("CHECK"),
			CSTR("COLLATE"), CSTR("COLLATION"), CSTR("COLUMN"),
			CSTR("CONCURRENTLY"), CSTR("CONSTRAINT"), CSTR("CREATE"),
			CSTR("CROSS"), CSTR("CURRENT_CATALOG"), CSTR("CURRENT_DATE"),
			CSTR("CURRENT_ROLE"), CSTR("CURRENT_SCHEMA"), CSTR("CURRENT_TIME"),
			CSTR("CURRENT_TIMESTAMP"), CSTR("CURRENT_USER"), CSTR("DEFAULT"),
			CSTR("DEFERRABLE"), CSTR("DESC"), CSTR("DISTINCT"),
			CSTR("DO"), CSTR("ELSE"), CSTR("END"),
			CSTR("EXCEPT"), CSTR("FALSE"), CSTR("FETCH"),
			CSTR("FOR"), CSTR("FOREIGN"), CSTR("FREEZE"),
			CSTR("FROM"), CSTR("FULL"), CSTR("GRANT"),
			CSTR("GROUP"), CSTR("HAVING"), CSTR("ILIKE"),
			CSTR("IN"), CSTR("INITIALLY"), CSTR("INNER"),
			CSTR("INTERSECT"), CSTR("INTO"), CSTR("IS"),
			CSTR("ISNULL"), CSTR("JOIN"), CSTR("LATERAL"),
			CSTR("LEADING"), CSTR("LEFT"), CSTR("LIKE"),
			CSTR("LIMIT"), CSTR("LOCALTIME"), CSTR("LOCALTIMESTAMP"),
			CSTR("NATURAL"), CSTR("NOT"), CSTR("NOTNULL"),
			CSTR("NULL"), CSTR("OFFSET"), CSTR("ON"),
			CSTR("ONLY"), CSTR("OR"), CSTR("ORDER"),
			CSTR("OUTER"), CSTR("OVERLAPS"), CSTR("PLACING"),
			CSTR("PRIMARY"), CSTR("REFERENCES"), CSTR("RETURNING"),
			CSTR("RIGHT"), CSTR("SELECT"), CSTR("SESSION_USER"),
			CSTR("SIMILAR"), CSTR("SOME"), CSTR("SYMMETRIC"),
			CSTR("SYSTEM_USER"), CSTR("TABLE"), CSTR("TABLESAMPLE"),
			CSTR("THEN"), CSTR("TO"), CSTR("TRAILING"),
			CSTR("TRUE"), CSTR("UNION"), CSTR("UNIQUE"),
			CSTR("USER"), CSTR("USING"), CSTR("VARIADIC"),
			CSTR("VERBOSE"), CSTR("WHEN"), CSTR("WHERE"),
			CSTR("WINDOW"), CSTR("WITH")
		};
		wordCount = sizeof(postgresqlReservedWords) / sizeof(postgresqlReservedWords[0]);
		reservedWords = postgresqlReservedWords;
	}
	else
	{
		static Text::CStringZ generalReservedWords[] = {
			CSTR("ALL"), CSTR("AND"), CSTR("AS"), CSTR("ASC"),
			CSTR("CASE"), CSTR("CHECK"), CSTR("COLLATE"), CSTR("COLUMN"),
			CSTR("CONSTRAINT"), CSTR("CREATE"), CSTR("CROSS"), CSTR("CURRENT_DATE"),
			CSTR("CURRENT_TIME"), CSTR("CURRENT_TIMESTAMP"), CSTR("CURRENT_USER"), CSTR("DEFAULT"),
			CSTR("DESC"), CSTR("DISTINCT"), CSTR("ELSE"), CSTR("EXCEPT"),
			CSTR("FETCH"), CSTR("FOR"), CSTR("FOREIGN"), CSTR("FROM"),
			CSTR("GRANT"), CSTR("GROUP"), CSTR("HAVING"), CSTR("IN"),
			CSTR("INNER"), CSTR("INTERSECT"), CSTR("INTO"), CSTR("IS"),
			CSTR("JOIN"), CSTR("LEFT"), CSTR("LIKE"), CSTR("NOT"),
			CSTR("NULL"), CSTR("ON"), CSTR("OR"), CSTR("ORDER"),
			CSTR("OUTER"), CSTR("PRIMARY"), CSTR("REFERENCES"), CSTR("RIGHT"),
			CSTR("SELECT"), CSTR("TABLE"), CSTR("TABLESAMPLE"), CSTR("THEN"),
			CSTR("TO"), CSTR("UNION"), CSTR("UNIQUE"), CSTR("WHEN"),
			CSTR("WHERE"), CSTR("WITH")
		};
		wordCount = sizeof(generalReservedWords) / sizeof(generalReservedWords[0]);
		reservedWords = generalReservedWords;
	}
	UIntOS i = 0;
	while (i < wordCount)
	{
		if (word.EqualsICase(reservedWords[i]))
		{
			return true;
		}
		i++;
	}
	return false;
}
