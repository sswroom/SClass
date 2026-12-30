#include "Stdafx.h"
#include "MyMemory.h"
#include "DB/SQL/SQLComment.h"
#include "DB/SQL/SQLFile.h"
#include "DB/SQL/SQLFileDB.h"
#include "DB/SQL/SQLInsertCommand.h"
#include "DB/SQL/SQLMetaCommand.h"
#include "IO/StreamDataStream.h"
#include "Parser/FileParser/SQLParser.h"
#include "Text/UTF8Reader.h"

Bool Parser::FileParser::SQLParser::ParseSQLStatement(NN<DB::SQL::SQLFile> sqlFile, NN<Text::StringBuilderUTF8> sb, DB::SQLType sqlType, Bool lazyInsert)
{
	sb->TrimWSCRLF();
	if (sb->GetLength() == 0)
		return true;
	// SQLCommand expects a terminator even for the final statement at EOF.
	sb->AppendUTF8Char(';');
	NN<DB::SQL::SQLCommand> sql;
	if (!DB::SQL::SQLCommand::Parse(sb->ToCString(), sqlType).SetTo(sql))
	{
		printf("SQLParser: Unknown SQL command: %s\r\n", sb->ToPtr());
		return false;
	}
	if (lazyInsert && sql->GetCommandType() == DB::SQL::CommandType::Insert)
	{
		NN<DB::SQL::SQLInsertCommand> insertCmd = NN<DB::SQL::SQLInsertCommand>::ConvertFrom(sql);
		sqlFile->AddLazySQL(insertCmd->GetObjectPath()->GetObjectName(), sb->ToCString());
		sql.Delete();
	}
	else
	{
		sqlFile->AddSQL(sql);
	}
	sb->ClearStr();
	return true;
}

void Parser::FileParser::SQLParser::AddSQLLineComment(NN<DB::SQL::SQLFile> sqlFile, NN<Text::StringBuilderUTF8> comment, DB::SQL::SQLComment::CommentType type, DB::SQLType &sqlType)
{
	comment->RTrim();
	if (type == DB::SQL::SQLComment::CommentType::DoubleDash)
	{
		if (comment->Equals(CSTR(" PostgreSQL database dump")))
		{
			sqlType = DB::SQLType::PostgreSQL;
			sqlFile->SetSQLType(sqlType);
		}
		else if (comment->StartsWith(CSTR(" MySQL dump")))
		{
			sqlType = DB::SQLType::MySQL;
			sqlFile->SetSQLType(sqlType);
		}
		else if (comment->StartsWith(CSTR(" MariaDB dump")))
		{
			sqlType = DB::SQLType::MySQL;
			sqlFile->SetSQLType(sqlType);
		}
	}
	NN<DB::SQL::SQLCommand> sql;
	NEW_CLASSNN(sql, DB::SQL::SQLComment(comment->ToCString(), type));
	sqlFile->AddSQL(sql);
	comment->ClearStr();
}

Parser::FileParser::SQLParser::SQLParser()
{
	this->defSQLType = DB::SQLType::Unknown;
}

Parser::FileParser::SQLParser::~SQLParser()
{
}

Int32 Parser::FileParser::SQLParser::GetName()
{
	return *(Int32*)"SQLP";
}

void Parser::FileParser::SQLParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::SQLFile)
	{
		selector->AddFilter(CSTR("*.sql"), CSTR("SQL File"));
	}
}

IO::ParserType Parser::FileParser::SQLParser::GetParserType()
{
	return IO::ParserType::SQLFile;
}

Optional<IO::ParsedObject> Parser::FileParser::SQLParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	if (!fd->GetFullFileName()->EndsWithICase(UTF8STRC(".sql")))
	{
		return nullptr;
	}
	Bool lazyInsert = fd->GetDataSize() > 512 * 1048576;
	NN<DB::SQL::SQLFile> sqlFile;
	NEW_CLASSNN(sqlFile, DB::SQL::SQLFile(fd->GetFullFileName()));
	IO::StreamDataStream stm(fd);
	Text::UTF8Reader reader(stm);
	NN<DB::SQL::SQLCommand> sql;
	DB::SQLType sqlType = this->defSQLType;
	Text::StringBuilderUTF8 sb;
	Text::StringBuilderUTF8 line;
	Text::StringBuilderUTF8 comment;
	Bool inBlockComment = false;
	Bool inLineComment = false;
	Bool inMetaCommand = false;
	DB::SQL::SQLComment::CommentType lineCommentType = DB::SQL::SQLComment::CommentType::DoubleDash;
	UTF8Char quote = 0;
	while (reader.ReadLine(line, 4096))
	{
		UIntOS i = 0;
		while (i < line.GetLength())
		{
			UTF8Char c = line.v[i];
			if (!inLineComment && !inMetaCommand && i + 1 == line.GetLength() && !reader.IsLineBreak() &&
				((inBlockComment && c == '*') ||
				(!inBlockComment && quote == 0 && (c == '/' || c == '-')) ||
				(quote != 0 && (c == quote || (c == '\\' && sqlType == DB::SQLType::MySQL)))))
			{
				UTF32Char next = reader.Peek();
				if ((inBlockComment && c == '*' && next == '/') ||
					(!inBlockComment && quote == 0 && ((c == '/' && next == '*') || (c == '-' && next == '-'))) ||
					(quote != 0 && (next == quote || (c == '\\' && next > 0 && next < 128 && next != '\r' && next != '\n'))))
				{
					line.AppendUTF8Char((UTF8Char)reader.Read());
				}
			}
			if (inLineComment || inMetaCommand)
			{
				comment.AppendC(line.v + i, line.GetLength() - i);
				break;
			}
			else if (inBlockComment)
			{
				if (c == '*' && i + 1 < line.GetLength() && line.v[i + 1] == '/')
				{
					NEW_CLASSNN(sql, DB::SQL::SQLComment(comment.ToCString(), DB::SQL::SQLComment::CommentType::BlockComment));
					sqlFile->AddSQL(sql);
					comment.ClearStr();
					inBlockComment = false;
					i += 2;
				}
				else
				{
					UIntOS start = i++;
					while (i < line.GetLength() && line.v[i] != '*')
					{
						i++;
					}
					comment.AppendC(line.v + start, i - start);
				}
			}
			else if (quote != 0)
			{
				if (c != quote && (c != '\\' || sqlType != DB::SQLType::MySQL))
				{
					UIntOS start = i++;
					while (i < line.GetLength() && line.v[i] != quote &&
						(line.v[i] != '\\' || sqlType != DB::SQLType::MySQL))
					{
						i++;
					}
					sb.AppendC(line.v + start, i - start);
				}
				else
				{
					sb.AppendUTF8Char(c);
					i++;
					if (c == '\\' && sqlType == DB::SQLType::MySQL && i < line.GetLength())
					{
						sb.AppendUTF8Char(line.v[i++]);
					}
					else if (c == quote)
					{
						if (i < line.GetLength() && line.v[i] == quote)
						{
							sb.AppendUTF8Char(line.v[i++]);
						}
						else
						{
							quote = 0;
						}
					}
				}
			}
			else if (c == '/' && i + 1 < line.GetLength() && line.v[i + 1] == '*')
			{
				inBlockComment = true;
				sb.AppendUTF8Char(' ');
				i += 2;
			}
			else if ((c == '-' && i + 1 < line.GetLength() && line.v[i + 1] == '-') ||
				(c == '#' && sqlType == DB::SQLType::MySQL))
			{
				inLineComment = true;
				lineCommentType = c == '#' ? DB::SQL::SQLComment::CommentType::Sharp : DB::SQL::SQLComment::CommentType::DoubleDash;
				i += c == '#' ? 1 : 2;
				sb.AppendUTF8Char(' ');
			}
			else if (c == ';')
			{
				if (!ParseSQLStatement(sqlFile, sb, sqlType, lazyInsert))
				{
					sqlFile.Delete();
					return nullptr;
				}
				i++;
			}
			else if (c == '\\' && sqlType == DB::SQLType::PostgreSQL)
			{
				sb.TrimWSCRLF();
				if (sb.GetLength() == 0)
				{
					inMetaCommand = true;
					i++;
				}
				else
				{
					sb.AppendUTF8Char(c);
					i++;
				}
			}
			else
			{
				UIntOS start = i++;
				if (c == '[' && sqlType == DB::SQLType::MSSQL)
				{
					quote = ']';
				}
				else if (c == '\'' || c == '"' || (c == '`' && sqlType == DB::SQLType::MySQL))
				{
					quote = c;
				}
				if (quote == 0)
				{
					while (i < line.GetLength())
					{
						c = line.v[i];
						if (c == '/' || c == '-' || c == ';' || c == '\'' || c == '"' ||
							(c == '\\' && sqlType == DB::SQLType::PostgreSQL) ||
							((c == '#' || c == '`') && sqlType == DB::SQLType::MySQL) ||
							(c == '[' && sqlType == DB::SQLType::MSSQL))
						{
							break;
						}
						i++;
					}
				}
				sb.AppendC(line.v + start, i - start);
			}
		}
		line.ClearStr();
		if (reader.IsLineBreak())
		{
			if (inBlockComment)
			{
				reader.GetLastLineBreak(comment);
			}
			else if (inLineComment)
			{
				AddSQLLineComment(sqlFile, comment, lineCommentType, sqlType);
				inLineComment = false;
				reader.GetLastLineBreak(sb);
			}
			else if (inMetaCommand)
			{
				comment.RTrim();
				NEW_CLASSNN(sql, DB::SQL::SQLMetaCommand(comment.ToCString()));
				sqlFile->AddSQL(sql);
				comment.ClearStr();
				inMetaCommand = false;
			}
			else
			{
				reader.GetLastLineBreak(sb);
			}
		}
	}
	if (inBlockComment)
	{
		printf("SQLParser: Unterminated block comment\r\n");
		sqlFile.Delete();
		return nullptr;
	}
	if (quote != 0)
	{
		printf("SQLParser: Unterminated quoted value\r\n");
		sqlFile.Delete();
		return nullptr;
	}
	if (inLineComment)
		AddSQLLineComment(sqlFile, comment, lineCommentType, sqlType);
	else if (inMetaCommand)
	{
		comment.RTrim();
		NEW_CLASSNN(sql, DB::SQL::SQLMetaCommand(comment.ToCString()));
		sqlFile->AddSQL(sql);
	}
	if (!ParseSQLStatement(sqlFile, sb, sqlType, lazyInsert))
	{
		sqlFile.Delete();
		return nullptr;
	}
	if (targetType == IO::ParserType::Unknown || targetType == IO::ParserType::ReadingDB)
	{
		NN<DB::SQL::SQLFileDB> sqlFileDB;
		NEW_CLASSNN(sqlFileDB, DB::SQL::SQLFileDB(sqlFile));
		return sqlFileDB;
	}
	return sqlFile;
}

void Parser::FileParser::SQLParser::SetDefaultSQLType(DB::SQLType sqlType)
{
	this->defSQLType = sqlType;
}
