#include "Stdafx.h"
#include "Core/Core.h"
#include "DB/ReadingDB.h"
#include "IO/ConsoleWriter.h"
#include "IO/DirectoryPackage.h"
#include "IO/Path.h"
#include "IO/StmData/FileData.h"
#include "Parser/FullParserList.h"
#include "Text/EncodingFactory.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	IO::ConsoleWriter console;
	UIntOS argc;
	UnsafeArray<UnsafeArray<UTF8Char>> argv = progCtrl->GetCommandLines(progCtrl, argc);
	if (argc != 2)
	{
		console.WriteLine(CSTR("Usage: DBParserTest <file or directory>"));
		return 1;
	}

	Text::CStringNN path = Text::CStringNN::FromPtr(argv[1]);
	Text::EncodingFactory encFact;
	Parser::FullParserList parsers;
	parsers.SetEncFactory(&encFact);
	Optional<IO::ParsedObject> parsed = nullptr;
	IO::Path::PathType pathType = IO::Path::GetPathType(path);
	if (pathType == IO::Path::PathType::File)
	{
		IO::StmData::FileData fd(path, false);
		if (fd.IsError())
		{
			console.WriteLine(CSTR("Failed to open file"));
			return 1;
		}
		parsed = parsers.ParseFileType(fd, IO::ParserType::ReadingDB);
	}
	else if (pathType == IO::Path::PathType::Directory)
	{
		IO::DirectoryPackage pkg(path);
		parsed = parsers.ParseObjectType(pkg, IO::ParserType::ReadingDB);
	}
	else
	{
		console.WriteLine(CSTR("Path is not a file or directory"));
		return 1;
	}

	NN<IO::ParsedObject> obj;
	if (!parsed.SetTo(obj))
	{
		console.WriteLine(CSTR("Failed to parse as a database"));
		return 1;
	}
	if (!DB::ReadingDB::IsDBObj(obj))
	{
		console.WriteLine(CSTR("Parser did not return a database"));
		obj.Delete();
		return 1;
	}

	NN<DB::ReadingDB> db = NN<DB::ReadingDB>::ConvertFrom(obj);
	Data::ArrayListStringNN schemaNames;
	Data::ArrayListStringNN tableNames;
	db->QuerySchemaNames(schemaNames);
	UIntOS schemaCount = schemaNames.GetCount();
	UIntOS i = 0;
	while (i < schemaCount || (schemaCount == 0 && i == 0))
	{
		Text::CString schemaName = nullptr;
		if (schemaCount != 0)
		{
			schemaName = schemaNames.GetItemNoCheck(i)->ToCString();
		}
		Text::StringBuilderUTF8 sb;
		sb.Append(CSTR("Schema: "));
		if (schemaName.leng != 0)
		{
			sb.Append(schemaName.OrEmpty());
		}
		else
		{
			sb.Append(CSTR("(default)"));
		}
		console.WriteLine(sb.ToCString());
		db->QueryTableNames(schemaName, tableNames);
		UIntOS j = 0;
		while (j < tableNames.GetCount())
		{
			sb.ClearStr();
			sb.Append(CSTR("  Table: "));
			sb.Append(tableNames.GetItemNoCheck(j));
			console.WriteLine(sb.ToCString());
			j++;
		}
		tableNames.FreeAll();
		i++;
	}
	schemaNames.FreeAll();
	obj.Delete();
	return 0;
}
