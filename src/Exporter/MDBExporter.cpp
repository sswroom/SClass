#include "Stdafx.h"
#include "MyMemory.h"
#include "DB/ColDef.h"
#include "DB/DBTool.h"
#include "DB/MDBFileConn.h"
#include "DB/ReadingDB.h"
#include "DB/SQLGenerator.h"
#include "Exporter/MDBExporter.h"
#include "IO/FileStream.h"
#include "IO/Path.h"
#include "Text/StringBuilderUTF8.h"
#include "Text/UTF8Writer.h"

Exporter::MDBExporter::MDBExporter()
{
}

Exporter::MDBExporter::~MDBExporter()
{
}

Int32 Exporter::MDBExporter::GetName()
{
	return *(Int32*)"MDBE";
}

IO::FileExporter::SupportType Exporter::MDBExporter::IsObjectSupported(NN<IO::ParsedObject> pobj)
{
#if defined(_WIN32_WCE)
	return IO::FileExporter::SupportType::NotSupported;
#else
	if (pobj->GetParserType() != IO::ParserType::ReadingDB && pobj->GetParserType() != IO::ParserType::MapLayer)
	{
		return IO::FileExporter::SupportType::NotSupported;
	}
	return IO::FileExporter::SupportType::PathOnly;
#endif
}

Bool Exporter::MDBExporter::GetOutputName(UIntOS index, UnsafeArray<UTF8Char> nameBuff, UnsafeArray<UTF8Char> fileNameBuff)
{
	if (index == 0)
	{
		Text::StrConcatC(nameBuff, UTF8STRC("Access File"));
		Text::StrConcatC(fileNameBuff, UTF8STRC("*.mdb"));
		return true;
	}
	return false;
}

Bool Exporter::MDBExporter::ExportFile(NN<IO::SeekableStream> stm, Text::CStringNZ fileName, NN<IO::ParsedObject> pobj, Optional<ParamData> param)
{
#if defined(_WIN32_WCE)
	return false;
#else
	if (pobj->GetParserType() != IO::ParserType::ReadingDB)
	{
		return false;
	}
	Text::StringBuilderUTF8 path;
	path.Append(fileName);
	IO::Path::DeleteFile(path.ToCString());
	if (!DB::MDBFileConn::CreateMDBFile(fileName))
	{
		return false;
	}
	NN<DB::DBTool> mdb;
	IO::LogTool log;
	NN<DB::ReadingDB> srcDB;
	NN<DB::DBReader> r;
	NN<DB::ColDef> colDef;
	Data::ArrayListStringNN tables;
	UIntOS k;
	UIntOS l;
	if (!DB::MDBFileConn::CreateDBTool(fileName, log, CSTR("DB: ")).SetTo(mdb))
		return false;
	Bool succ = true;
	DB::SQLBuilder sql(mdb);
	Text::StringBuilderUTF8 sb;
	srcDB = NN<DB::ReadingDB>::ConvertFrom(pobj);
	srcDB->QueryTableNames(nullptr, tables);
	Data::ArrayIterator<NN<Text::String>> it = tables.Iterator();
	NN<Text::String> tabName;
	while (it.HasNext())
	{
		tabName = it.Next();
		if (srcDB->QueryTableData(nullptr, tabName->ToCString(), nullptr, 0, 0, nullptr, nullptr).SetTo(r))
		{
			DB::TableDef tabDef(nullptr, tabName->ToCString());
			k = 0;
			l = r->ColCount();
			while (k < l)
			{
				NEW_CLASSNN(colDef, DB::ColDef(Text::String::NewEmpty()));
				r->GetColDef(k, colDef);
				tabDef.AddCol(colDef);
				k++;
			}
			sql.Clear();
			DB::SQLGenerator::GenCreateTableCmd(sql, nullptr, tabName->ToCString(), tabDef, false);
			if (mdb->ExecuteNonQuery(sql.ToCString()) <= -2)
			{
/*				NN<IO::FileStream> debugFS;
				NN<Text::UTF8Writer> debugWriter;
				NEW_CLASSNN(debugFS, IO::FileStream(CSTR("I:\\ProgTest\\Debug.txt"), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal));
				NEW_CLASSNN(debugWriter, Text::UTF8Writer(debugFS));
				debugWriter->WriteLineW(sql.ToString());
				debugWriter.Delete();
				debugFS.Delete();*/
				succ = false;
				break;
			}
			///////////////////////////////////
			while (r->ReadNext())
			{
				sql.Clear();
				DB::SQLGenerator::GenInsertCmd(sql, nullptr, tabName->ToCString(), r);
				if (mdb->ExecuteNonQuery(sql.ToCString()) <= 0)
				{
					sb.ClearStr();
					mdb->GetLastErrorMsg(sb);
					succ = false;
					break;
				}
			}
			srcDB->CloseReader(r);
		}
	}
	tables.FreeAll();
	mdb.Delete();
	return succ;
#endif
}

