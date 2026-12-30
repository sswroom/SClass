#include "Stdafx.h"
#include "Core/Core.h"
#include "DB/DBReader.h"
#include "DB/ReadingDB.h"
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

	IO::StmData::FileData fd(Text::CStringNZ::FromPtr(argv[1]), false);
	if (fd.IsError())
	{
		console.WriteLine(CSTR("Failed to open SQL file"));
		return 1;
	}

	Parser::FileParser::SQLParser parser;
	NN<IO::ParsedObject> pobj;
	if (!parser.ParseFile(fd, nullptr, IO::ParserType::ReadingDB).SetTo(pobj))
	{
		console.WriteLine(CSTR("SQL parsing failed"));
		return 1;
	}
	console.WriteLine(CSTR("SQL parsing succeeded"));
/*	NN<DB::ReadingDB> rdb = NN<DB::ReadingDB>::ConvertFrom(pobj);
	NN<DB::DBReader> r;
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	if (rdb->QueryTableData(nullptr, CSTR("stp_dc_healthy_status"), nullptr, 0, 0, nullptr, nullptr).SetTo(r))
	{
		if (r->ReadNext())
		{
			console.WriteLine(CSTR("First row of stp_dc_healthy_status:"));
			Text::StringBuilderUTF8 sb;
			UIntOS i = 0;
			UIntOS j = r->ColCount();
			while (i < j)
			{
				sptr = r->GetName(i, sbuff).Or(sbuff);
				sb.ClearStr();
				sb.AppendP(sbuff, sptr);
				sb.Append(CSTR(": "));
				r->GetStr(i, sb);
				console.WriteLine(sb.ToCString());
				i++;
			}
		}
		else
		{
			console.WriteLine(CSTR("Table stp_dc_healthy_status has no data"));
		}
		rdb->CloseReader(r);
	}
	else
	{
		console.WriteLine(CSTR("Table stp_dc_healthy_status not found"));
	}*/

	pobj.Delete();
	return 0;
}
