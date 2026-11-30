#include "Stdafx.h"
#include "Core/Core.h"
#include "IO/ConsoleWriter.h"
#include "IO/StmData/FileData.h"
#include "Parser/FileParser/SQLParser.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	IO::ConsoleWriter console;
	UIntOS argc;
	UnsafeArray<UnsafeArray<UTF8Char>> argv = progCtrl->GetCommandLines(progCtrl, argc);
	if (argc != 2)
	{
		console.WriteLine(CSTR("Usage: SQLParserTest <SQL file>"));
		return 1;
	}

	IO::StmData::FileData fd(Text::CStringNN::FromPtr(argv[1]), false);
	if (fd.IsError())
	{
		console.WriteLine(CSTR("Failed to open SQL file"));
		return 1;
	}

	Parser::FileParser::SQLParser parser;
	parser.SetDefaultSQLType(DB::SQLType::MySQL);
	NN<IO::ParsedObject> pobj;
	if (!parser.ParseFile(fd, nullptr, IO::ParserType::SQLFile).SetTo(pobj))
	{
		console.WriteLine(CSTR("SQL parsing failed"));
		return 1;
	}
	pobj.Delete();
	console.WriteLine(CSTR("SQL parsing succeeded"));
	return 0;
}
