#include "Stdafx.h"
#include "Core/Core.h"
#include "DB/SQL/SQLComment.h"
#include "DB/SQL/SQLFile.h"
#include "DB/SQL/SQLInsertCommand.h"
#include "DB/SQL/SQLMetaCommand.h"
#include "DB/SQL/SQLSelectCommand.h"
#include "DB/SQL/SQLValueString.h"
#include "IO/StmData/MemoryDataRef.h"
#include "Parser/FileParser/SQLParser.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Parser::FileParser::SQLParser parser;
	parser.SetDefaultSQLType(DB::SQLType::MySQL);
	IO::StmData::MemoryDataRef data(Data::ByteArrayR(UTF8STRC(
		"/*M!999999\\- sandbox */\n"
		"/* first\nsecond */ SELECT /* inline */ 1;\n"
		"/*!40101 SET NAMES utf8mb4 */;\n"
		"SELECT '/* not a comment */';\n")));
	data.SetFullName(CSTR("test.sql"));
	NN<IO::ParsedObject> obj;
	if (!parser.ParseFile(data, nullptr, IO::ParserType::SQLFile).SetTo(obj))
		return 1;
	NN<DB::SQL::SQLFile> file = NN<DB::SQL::SQLFile>::ConvertFrom(obj);
	NN<DB::SQL::SQLCommand> cmd;
	Bool valid = file->GetCount() == 6 &&
		file->GetSQL(0).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Comment &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentText()->Equals(UTF8STRC("M!999999\\- sandbox ")) &&
		file->GetSQL(1).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Comment &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentText()->Equals(UTF8STRC(" first\nsecond ")) &&
		file->GetSQL(2).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Comment &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentType() == DB::SQL::SQLComment::CommentType::BlockComment &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentText()->Equals(UTF8STRC(" inline ")) &&
		file->GetSQL(3).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Select &&
		file->GetSQL(4).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Comment &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentText()->Equals(UTF8STRC("!40101 SET NAMES utf8mb4 ")) &&
		file->GetSQL(5).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Select;
	obj.Delete();
	if (!valid)
		return 2;

	IO::StmData::MemoryDataRef inlineData(Data::ByteArrayR(UTF8STRC(
		"# /* not a block comment */\n"
		"SELECT /* first */ /* second\nthird */ 1;\n"
		"-- /* not a block comment */\n")));
	inlineData.SetFullName(CSTR("test.sql"));
	if (!parser.ParseFile(inlineData, nullptr, IO::ParserType::SQLFile).SetTo(obj))
		return 3;
	file = NN<DB::SQL::SQLFile>::ConvertFrom(obj);
	valid = file->GetCount() == 5 &&
		file->GetSQL(0).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Comment &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentType() == DB::SQL::SQLComment::CommentType::Sharp &&
		file->GetSQL(2).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Comment &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentText()->Equals(UTF8STRC(" second\nthird ")) &&
		file->GetSQL(3).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Select &&
		file->GetSQL(4).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Comment &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentType() == DB::SQL::SQLComment::CommentType::DoubleDash;
	obj.Delete();
	if (!valid)
		return 4;

	IO::StmData::MemoryDataRef invalid(Data::ByteArrayR(UTF8STRC("/* unterminated\ncomment")));
	invalid.SetFullName(CSTR("test.sql"));
	if (parser.ParseFile(invalid, nullptr, IO::ParserType::SQLFile).SetTo(obj))
	{
		obj.Delete();
		return 5;
	}

	Text::StringBuilderUTF8 longComment;
	longComment.AppendC(UTF8STRC("/*"));
	longComment.AppendChar('x', 4093);
	longComment.AppendC(UTF8STRC("*/\nSELECT 1;\n"));
	IO::StmData::MemoryDataRef boundary(Data::ByteArrayR(longComment.v, longComment.GetLength()));
	boundary.SetFullName(CSTR("test.sql"));
	if (!parser.ParseFile(boundary, nullptr, IO::ParserType::SQLFile).SetTo(obj))
		return 6;
	file = NN<DB::SQL::SQLFile>::ConvertFrom(obj);
	valid = file->GetCount() == 2 && file->GetSQL(0).SetTo(cmd) &&
		cmd->GetCommandType() == DB::SQL::CommandType::Comment &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentText()->leng == 4093;
	obj.Delete();
	if (!valid)
		return 7;

	Text::StringBuilderUTF8 startBoundary;
	startBoundary.AppendChar(' ', 4095);
	startBoundary.AppendC(UTF8STRC("/*split*/\n"));
	IO::StmData::MemoryDataRef startData(Data::ByteArrayR(startBoundary.v, startBoundary.GetLength()));
	startData.SetFullName(CSTR("test.sql"));
	if (!parser.ParseFile(startData, nullptr, IO::ParserType::SQLFile).SetTo(obj))
		return 8;
	file = NN<DB::SQL::SQLFile>::ConvertFrom(obj);
	valid = file->GetCount() == 1 && file->GetSQL(0).SetTo(cmd) &&
		cmd->GetCommandType() == DB::SQL::CommandType::Comment &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentText()->Equals(UTF8STRC("split"));
	obj.Delete();
	if (!valid)
		return 9;

	IO::StmData::MemoryDataRef statements(Data::ByteArrayR(UTF8STRC(
		"; SELECT\n1,\n2; SELECT 'a'';b'; -- ignored ; SELECT 99;\n"
		"INSERT\nINTO t\n(\nid,\nname\n)\nVALUES\n"
		"(1, 'one;two'),\n(2, 'three'); SELECT 3")));
	statements.SetFullName(CSTR("test.sql"));
	if (!parser.ParseFile(statements, nullptr, IO::ParserType::SQLFile).SetTo(obj))
		return 10;
	file = NN<DB::SQL::SQLFile>::ConvertFrom(obj);
	NN<DB::SQL::SQLValue> value;
	valid = file->GetCount() == 5 &&
		file->GetSQL(0).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Select &&
		NN<DB::SQL::SQLSelectCommand>::ConvertFrom(cmd)->GetColumnCount() == 2 &&
		file->GetSQL(1).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Select &&
		NN<DB::SQL::SQLSelectCommand>::ConvertFrom(cmd)->GetColumn(0).SetTo(value) &&
		value->GetValueType() == DB::SQL::SQLValue::ValueType::String &&
		NN<DB::SQL::SQLValueString>::ConvertFrom(value)->GetValue()->Equals(UTF8STRC("a'';b")) &&
		file->GetSQL(2).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Comment &&
		file->GetSQL(3).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Insert &&
		NN<DB::SQL::SQLInsertCommand>::ConvertFrom(cmd)->GetRowCount() == 2 &&
		file->GetSQL(4).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Select;
	obj.Delete();
	if (!valid)
		return 11;

	Text::StringBuilderUTF8 longStatement;
	longStatement.AppendC(UTF8STRC("SELECT '"));
	longStatement.AppendChar('x', 4087);
	longStatement.AppendC(UTF8STRC("'';y'; SELECT 2;"));
	IO::StmData::MemoryDataRef longData(Data::ByteArrayR(longStatement.v, longStatement.GetLength()));
	longData.SetFullName(CSTR("test.sql"));
	if (!parser.ParseFile(longData, nullptr, IO::ParserType::SQLFile).SetTo(obj))
		return 12;
	file = NN<DB::SQL::SQLFile>::ConvertFrom(obj);
	valid = file->GetCount() == 2 && file->GetSQL(0).SetTo(cmd) &&
		cmd->GetCommandType() == DB::SQL::CommandType::Select &&
		NN<DB::SQL::SQLSelectCommand>::ConvertFrom(cmd)->GetColumn(0).SetTo(value) &&
		value->GetValueType() == DB::SQL::SQLValue::ValueType::String &&
		NN<DB::SQL::SQLValueString>::ConvertFrom(value)->GetValue()->leng == 4091;
	obj.Delete();
	if (!valid)
		return 13;

	IO::StmData::MemoryDataRef incomplete(Data::ByteArrayR(UTF8STRC("SELECT 'unfinished;")));
	incomplete.SetFullName(CSTR("test.sql"));
	if (parser.ParseFile(incomplete, nullptr, IO::ParserType::SQLFile).SetTo(obj))
	{
		obj.Delete();
		return 14;
	}

	IO::StmData::MemoryDataRef postgres(Data::ByteArrayR(UTF8STRC(
		"-- PostgreSQL database dump\n\\connect test\nSELECT 1; SELECT 2; -- tail")));
	postgres.SetFullName(CSTR("test.sql"));
	parser.SetDefaultSQLType(DB::SQLType::Unknown);
	if (!parser.ParseFile(postgres, nullptr, IO::ParserType::SQLFile).SetTo(obj))
		return 15;
	file = NN<DB::SQL::SQLFile>::ConvertFrom(obj);
	valid = file->GetCount() == 5 && file->GetSQL(1).SetTo(cmd) &&
		cmd->GetCommandType() == DB::SQL::CommandType::MetaCommand &&
		NN<DB::SQL::SQLMetaCommand>::ConvertFrom(cmd)->GetCommandText()->Equals(UTF8STRC("connect test")) &&
		file->GetSQL(4).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Comment;
	obj.Delete();
	if (!valid)
		return 16;

	parser.SetDefaultSQLType(DB::SQLType::MySQL);
	Text::StringBuilderUTF8 longLineComment;
	longLineComment.AppendC(UTF8STRC("SELECT 'a\\';b'; --"));
	longLineComment.AppendChar('x', 4100);
	longLineComment.AppendC(UTF8STRC("; SELECT 99;\nSELECT 2;"));
	IO::StmData::MemoryDataRef commentData(Data::ByteArrayR(longLineComment.v, longLineComment.GetLength()));
	commentData.SetFullName(CSTR("test.sql"));
	if (!parser.ParseFile(commentData, nullptr, IO::ParserType::SQLFile).SetTo(obj))
		return 17;
	file = NN<DB::SQL::SQLFile>::ConvertFrom(obj);
	valid = file->GetCount() == 3 && file->GetSQL(0).SetTo(cmd) &&
		cmd->GetCommandType() == DB::SQL::CommandType::Select &&
		NN<DB::SQL::SQLSelectCommand>::ConvertFrom(cmd)->GetColumn(0).SetTo(value) &&
		value->GetValueType() == DB::SQL::SQLValue::ValueType::String &&
		NN<DB::SQL::SQLValueString>::ConvertFrom(value)->GetValue()->Equals(UTF8STRC("a';b")) &&
		file->GetSQL(1).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Comment &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentText()->leng == 4112 &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentText()->EndsWith(UTF8STRC("; SELECT 99;")) &&
		file->GetSQL(2).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Select;
	obj.Delete();
	if (!valid)
		return 18;

	Text::StringBuilderUTF8 escapedBoundary;
	escapedBoundary.AppendC(UTF8STRC("SELECT '"));
	escapedBoundary.AppendChar('x', 4087);
	escapedBoundary.AppendC(UTF8STRC("\\';y'; SELECT 2;"));
	IO::StmData::MemoryDataRef escapedData(Data::ByteArrayR(escapedBoundary.v, escapedBoundary.GetLength()));
	escapedData.SetFullName(CSTR("test.sql"));
	if (!parser.ParseFile(escapedData, nullptr, IO::ParserType::SQLFile).SetTo(obj))
		return 19;
	file = NN<DB::SQL::SQLFile>::ConvertFrom(obj);
	valid = file->GetCount() == 2 && file->GetSQL(0).SetTo(cmd) &&
		cmd->GetCommandType() == DB::SQL::CommandType::Select &&
		NN<DB::SQL::SQLSelectCommand>::ConvertFrom(cmd)->GetColumn(0).SetTo(value) &&
		value->GetValueType() == DB::SQL::SQLValue::ValueType::String &&
		NN<DB::SQL::SQLValueString>::ConvertFrom(value)->GetValue()->leng == 4090 &&
		NN<DB::SQL::SQLValueString>::ConvertFrom(value)->GetValue()->EndsWith(UTF8STRC("';y"));
	obj.Delete();
	if (!valid)
		return 20;

	IO::StmData::MemoryDataRef spans(Data::ByteArrayR(UTF8STRC(
		"SELECT 'a/b--c;d', 1/* stars ** inside */+2;# tail\nSELECT 3;")));
	spans.SetFullName(CSTR("test.sql"));
	if (!parser.ParseFile(spans, nullptr, IO::ParserType::SQLFile).SetTo(obj))
		return 21;
	file = NN<DB::SQL::SQLFile>::ConvertFrom(obj);
	valid = file->GetCount() == 4 &&
		file->GetSQL(0).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Comment &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentText()->Equals(UTF8STRC(" stars ** inside ")) &&
		file->GetSQL(1).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Select &&
		NN<DB::SQL::SQLSelectCommand>::ConvertFrom(cmd)->GetColumn(0).SetTo(value) &&
		value->GetValueType() == DB::SQL::SQLValue::ValueType::String &&
		NN<DB::SQL::SQLValueString>::ConvertFrom(value)->GetValue()->Equals(UTF8STRC("a/b--c;d")) &&
		file->GetSQL(2).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Comment &&
		NN<DB::SQL::SQLComment>::ConvertFrom(cmd)->GetCommentText()->Equals(UTF8STRC(" tail")) &&
		file->GetSQL(3).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Select;
	obj.Delete();
	if (!valid)
		return 22;

	IO::StmData::MemoryDataRef mysqlTypes(Data::ByteArrayR(UTF8STRC(
		"CREATE TABLE IF NOT EXISTS enum_types (privileges SET('Select','Insert'), role ENUM('reader','writer'), "
		"generated_value int GENERATED ALWAYS AS ((1 + 1)) VIRTUAL, flag tinyint, config json NULL, PRIMARY KEY (flag DESC)) "
		"STATS_PERSISTENT=0;\n"
		"USE testdb;\n"
		"INSERT IGNORE INTO enum_types VALUES (1, 'reader', 2, 1);\n"
		"LOCK TABLES enum_types WRITE;\n"
		"UNLOCK TABLES;")));
	mysqlTypes.SetFullName(CSTR("test.sql"));
	if (!parser.ParseFile(mysqlTypes, nullptr, IO::ParserType::SQLFile).SetTo(obj))
		return 23;
	file = NN<DB::SQL::SQLFile>::ConvertFrom(obj);
	valid = file->GetCount() == 5 &&
		file->GetSQL(0).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::CreateTable &&
		file->GetSQL(1).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Use &&
		file->GetSQL(2).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::Insert &&
		file->GetSQL(3).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::LockTable &&
		file->GetSQL(4).SetTo(cmd) && cmd->GetCommandType() == DB::SQL::CommandType::UnlockTable;
	obj.Delete();
	if (!valid)
		return 24;

	IO::StmData::MemoryDataRef unknownOption(Data::ByteArrayR(UTF8STRC(
		"CREATE TABLE unknown_option (id int) UNRECOGNIZED_OPTION=1;")));
	unknownOption.SetFullName(CSTR("test.sql"));
	if (parser.ParseFile(unknownOption, nullptr, IO::ParserType::SQLFile).SetTo(obj))
	{
		obj.Delete();
		return 25;
	}
	return 0;
}
