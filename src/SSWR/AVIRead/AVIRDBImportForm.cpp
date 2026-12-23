#include "Stdafx.h"
#include "DB/SQLGenerator.h"
#include "DB/SQL/SQLCreateTableCommand.h"
#include "Data/Sort/ArtificialQuickSort.h"
#include "IO/DirectoryPackage.h"
#include "IO/Path.h"
#include "IO/StmData/FileData.h"
#include "SSWR/AVIRead/AVIRDBImportForm.h"
#include "Text/StringBuilderUTF8.h"

SSWR::AVIRead::AVIRDBImportForm::SourceTables::~SourceTables()
{
	this->names.FreeAll();
}

void __stdcall SSWR::AVIRead::AVIRDBImportForm::OnDropFiles(AnyType userObj, Data::DataArray<NN<Text::String>> files)
{
	userObj.GetNN<SSWR::AVIRead::AVIRDBImportForm>()->SelectFiles(files);
}

void __stdcall SSWR::AVIRead::AVIRDBImportForm::OnImportClicked(AnyType userObj)
{
	userObj.GetNN<SSWR::AVIRead::AVIRDBImportForm>()->ImportFiles();
}

void __stdcall SSWR::AVIRead::AVIRDBImportForm::OnSourceSelChanged(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRDBImportForm> me = userObj.GetNN<SSWR::AVIRead::AVIRDBImportForm>();
	if (me->updatingSchema)
	{
		return;
	}
	UIntOS index = me->sourceRows.IndexOf(me->lvSource->GetSelectedIndex());
	me->updatingSchema = true;
	if (index == INVALID_INDEX)
	{
		me->txtSchema->SetText(CSTR(""));
		me->txtSchema->SetEnabled(false);
	}
	else
	{
		me->txtSchema->SetText(me->sourceSchemas.GetItemNoCheck(index)->ToCString());
		me->txtSchema->SetEnabled(true);
	}
	if (index != me->tableSourceIndex)
	{
		me->SaveTableSelection();
		me->tableSourceIndex = index;
		me->lbTables->ClearItems();
		NN<SourceTables> tables;
		if (me->sourceTables.GetItem(index).SetTo(tables))
		{
			UIntOS i = 0;
			while (i < tables->names.GetCount())
			{
				UIntOS row = me->lbTables->AddItem(tables->names.GetItemNoCheck(i), 0);
				me->lbTables->SetItemChecked(row, tables->checked.GetItem(i));
				i++;
			}
		}
		Bool hasTables = me->lbTables->GetCount() > 0;
		me->btnCheckAll->SetEnabled(hasTables);
		me->btnUncheckAll->SetEnabled(hasTables);
	}
	me->updatingSchema = false;
}

void __stdcall SSWR::AVIRead::AVIRDBImportForm::OnSchemaChanged(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRDBImportForm> me = userObj.GetNN<SSWR::AVIRead::AVIRDBImportForm>();
	if (me->updatingSchema)
	{
		return;
	}
	UIntOS row = me->lvSource->GetSelectedIndex();
	UIntOS index = me->sourceRows.IndexOf(row);
	if (index != INVALID_INDEX)
	{
		Text::StringBuilderUTF8 schema;
		me->txtSchema->GetText(schema);
		NN<Text::String> oldSchema = me->sourceSchemas.GetItemNoCheck(index);
		me->sourceSchemas.SetItem(index, Text::String::New(schema.ToCString()));
		oldSchema->Release();
		me->updatingSchema = true;
		me->lvSource->SetSubItem(row, 2, schema.ToCString());
		me->updatingSchema = false;
	}
}

void __stdcall SSWR::AVIRead::AVIRDBImportForm::OnCheckAllClicked(AnyType userObj)
{
	userObj.GetNN<SSWR::AVIRead::AVIRDBImportForm>()->SetAllTablesChecked(true);
}

void __stdcall SSWR::AVIRead::AVIRDBImportForm::OnUncheckAllClicked(AnyType userObj)
{
	userObj.GetNN<SSWR::AVIRead::AVIRDBImportForm>()->SetAllTablesChecked(false);
}

Bool SSWR::AVIRead::AVIRDBImportForm::ExtractSchemaNameFromPath(Text::CStringNN path, NN<Text::StringBuilderUTF8> sb)
{
	UIntOS end = path.leng;
	while (end > 0 && (path.v[end - 1] == '/' || path.v[end - 1] == '\\'))
	{
		end--;
	}
	UIntOS start = 0;
	UIntOS i = end;
	while (i > 0)
	{
		UTF8Char c = path.v[i - 1];
		if (c == '/' || c == '\\')
		{
			start = i;
			break;
		}
		i--;
	}
	UIntOS dot = end;
	i = end;
	while (i > start)
	{
		if (path.v[i - 1] == '.')
		{
			if (i - 1 > start)
			{
				dot = i - 1;
			}
			break;
		}
		i--;
	}
	if (dot <= start)
	{
		return false;
	}
	Text::CStringNN name(path.v + start, dot - start);
	name = name.TrimNZ();
	if (name.EndsWith(CSTR("_FGDB")))
	{
		name.leng -= CSTR("_FGDB").leng;
	}
	else if (name.EndsWith(CSTR("_SHP")))
	{
		name.leng -= CSTR("_SHP").leng;
	}
	else if (name.EndsWith(CSTR("_GEOPACKAGE")))
	{
		name.leng -= CSTR("_GEOPACKAGE").leng;
	}
	if (name.EndsWith(CSTR("_Fullset_Seamless")))
	{
		name.leng -= CSTR("_Fullset_Seamless").leng;
	}
	sb->AppendC(name.v, name.leng);
	sb->Trim();
	return sb->GetLength() > 0;
}

void SSWR::AVIRead::AVIRDBImportForm::DetectTargetSchema(Text::CStringNN sourcePath, NN<DB::ReadingDB> srcDB, NN<Text::StringBuilderUTF8> sb)
{
	sb->ClearStr();
	Data::ArrayListStringNN srcSchemas;
	srcDB->QuerySchemaNames(srcSchemas);
	Optional<Text::String> singleSchema = nullptr;
	UIntOS nonEmptyCnt = 0;
	UIntOS i = 0;
	UIntOS j = srcSchemas.GetCount();
	while (i < j)
	{
		NN<Text::String> s = srcSchemas.GetItemNoCheck(i);
		if (s->leng > 0)
		{
			singleSchema = s;
			nonEmptyCnt++;
		}
		i++;
	}
	NN<Text::String> nnSchema;
	if (nonEmptyCnt == 1 && singleSchema.SetTo(nnSchema))
	{
		sb->Append(nnSchema);
		sb->Trim();
	}
	srcSchemas.FreeAll();
	if (sb->GetLength() > 0)
	{
		return;
	}
	if (!ExtractSchemaNameFromPath(srcDB->GetSourceNameObj()->ToCString(), sb))
	{
		sb->ClearStr();
		ExtractSchemaNameFromPath(sourcePath, sb);
	}
}

Optional<DB::ReadingDB> SSWR::AVIRead::AVIRDBImportForm::OpenSource(NN<Text::String> filePath)
{
	if (IO::Path::GetPathType(filePath->ToCString()) == IO::Path::PathType::Directory)
	{
		IO::DirectoryPackage dpkg(filePath);
		return Optional<DB::ReadingDB>::ConvertFrom(this->core->GetParserList()->ParseObjectType(dpkg, IO::ParserType::ReadingDB));
	}
	IO::StmData::FileData fd(filePath, false);
	return Optional<DB::ReadingDB>::ConvertFrom(this->core->GetParserList()->ParseFileType(fd, IO::ParserType::ReadingDB));
}

void SSWR::AVIRead::AVIRDBImportForm::SaveTableSelection()
{
	NN<SourceTables> tables;
	if (this->sourceTables.GetItem(this->tableSourceIndex).SetTo(tables))
	{
		UIntOS i = 0;
		while (i < tables->checked.GetCount())
		{
			tables->checked.SetItem(i, this->lbTables->GetItemChecked(i));
			i++;
		}
	}
}

void SSWR::AVIRead::AVIRDBImportForm::SetAllTablesChecked(Bool checked)
{
	UIntOS i = 0;
	while (i < this->lbTables->GetCount())
	{
		this->lbTables->SetItemChecked(i, checked);
		i++;
	}
}

void SSWR::AVIRead::AVIRDBImportForm::SelectFiles(Data::DataArray<NN<Text::String>> files)
{
	if (files.GetCount() == 0)
	{
		return;
	}
	this->updatingSchema = true;
	this->lvSource->ClearItems();
	this->sourceFiles.FreeAll();
	this->sourceSchemas.FreeAll();
	this->sourceRows.Clear();
	this->lbTables->ClearItems();
	this->btnCheckAll->SetEnabled(false);
	this->btnUncheckAll->SetEnabled(false);
	this->sourceTables.DeleteAll();
	this->tableSourceIndex = INVALID_INDEX;
	this->lvResult->ClearItems();
	this->resultSchemas.FreeAll();
	this->resultTables.FreeAll();
	this->btnImport->SetEnabled(false);
	this->txtSchema->SetText(CSTR(""));
	this->txtSchema->SetEnabled(false);
	Text::StringBuilderUTF8 detectedSchema;
	Bool hasErrors = false;
	UIntOS i = 0;
	while (i < files.GetCount())
	{
		NN<Text::String> filePath = files[i];
		UIntOS row = this->lvSource->AddItem(filePath, 0);
		NN<DB::ReadingDB> srcDB;
		if (this->OpenSource(filePath).SetTo(srcDB))
		{
			DetectTargetSchema(filePath->ToCString(), srcDB, detectedSchema);
			this->lvSource->SetSubItem(row, 1, detectedSchema.ToCString());
			this->lvSource->SetSubItem(row, 2, detectedSchema.ToCString());
			this->sourceFiles.Add(filePath->Clone());
			this->sourceSchemas.Add(Text::String::New(detectedSchema.ToCString()));
			this->sourceRows.Add(row);
			NN<SourceTables> tables;
			NEW_CLASSNN(tables, SourceTables());
			srcDB->QueryTableNames(nullptr, tables->names);
			while (tables->checked.GetCount() < tables->names.GetCount())
			{
				tables->checked.Add(true);
			}
			this->sourceTables.Add(tables);
			srcDB.Delete();
		}
		else
		{
			this->lvSource->SetSubItem(row, 1, CSTR("Error: unable to parse database"));
			hasErrors = true;
		}
		i++;
	}
	this->updatingSchema = false;
	if (this->sourceRows.GetCount() > 0)
	{
		this->lvSource->SetSelectedIndex(this->sourceRows.GetItem(0));
	}
	this->btnImport->SetEnabled(this->sourceFiles.GetCount() > 0);
	if (hasErrors)
	{
		this->txtStatus->SetText(CSTR("Some sources could not be parsed. Select a valid source to choose its tables and schema."));
	}
	else
	{
		this->txtStatus->SetText(CSTR("Select a source to choose its tables and edit its schema, then click Import."));
	}
}

void SSWR::AVIRead::AVIRDBImportForm::ImportFiles()
{
	if (this->sourceFiles.GetCount() == 0)
	{
		return;
	}
	this->SaveTableSelection();
	UIntOS fileCnt = this->sourceTables.GetCount();
	UIntOS fileIdx = 0;
	while (fileIdx < fileCnt && this->sourceTables.GetItemNoCheck(fileIdx)->checked.IndexOf(true) == INVALID_INDEX)
	{
		fileIdx++;
	}
	if (fileIdx == fileCnt)
	{
		this->ui->ShowMsgOK(CSTR("No tables are selected for import."), CSTR("Import Database"), this);
		return;
	}
	Text::StringBuilderUTF8 sqlGroupText;
	this->txtSQLGroup->GetText(sqlGroupText);
	UIntOS sqlGroup = 0;
	if (!sqlGroupText.ToUIntOS(sqlGroup) || sqlGroup == 0)
	{
		this->ui->ShowMsgOK(CSTR("Please enter a positive integer for SQL Group."), CSTR("Import Database"), this);
		return;
	}
	Bool skipGDB = this->chkSkipGDB->IsChecked();

	Text::StringBuilderUTF8 errMsg;

	this->txtStatus->SetText(CSTR("Importing..."));
	this->lvResult->ClearItems();
	this->resultSchemas.FreeAll();
	this->resultTables.FreeAll();
	UIntOS totalInserted = 0;
	UIntOS totalFailed = 0;
	while (fileIdx < fileCnt)
	{
		NN<SourceTables> tables = this->sourceTables.GetItemNoCheck(fileIdx);
		if (tables->checked.IndexOf(true) == INVALID_INDEX)
		{
			fileIdx++;
			continue;
		}
		NN<Text::String> filePath = this->sourceFiles.GetItemNoCheck(fileIdx);
		Text::StringBuilderUTF8 schemaText;
		schemaText.Append(this->sourceSchemas.GetItemNoCheck(fileIdx));
		schemaText.Trim();
		Text::CString targetSchema = (schemaText.GetLength() > 0) ? Text::CString(schemaText.ToCString()) : Text::CString(nullptr);
		NN<DB::ReadingDB> srcDB;
		if (!this->OpenSource(filePath).SetTo(srcDB))
		{
			this->AddResultRow(filePath->ToCString(), targetSchema, CSTR(""), CSTR("Error"), 0, 0, CSTR("Error in parsing file as database"));
		}
		else
		{
			errMsg.ClearStr();
			if (targetSchema.leng > 0 && !this->EnsureSchema(targetSchema, errMsg))
			{
				this->AddResultRow(filePath->ToCString(), targetSchema, CSTR(""), CSTR("Error"), 0, 0, errMsg.ToCString());
			}
			else
			{
				UIntOS fileInserted = 0;
				UIntOS fileFailed = 0;
				this->ImportDatabase(filePath->ToCString(), srcDB, tables, targetSchema, sqlGroup, skipGDB, fileInserted, fileFailed);
				totalInserted += fileInserted;
				totalFailed += fileFailed;
			}
			srcDB.Delete();
		}
		fileIdx++;
	}

	Text::StringBuilderUTF8 status;
	status.Append(CSTR("Import finished: "));
	status.AppendUIntOS(totalInserted);
	status.Append(CSTR(" rows inserted, "));
	status.AppendUIntOS(totalFailed);
	status.Append(CSTR(" rows failed."));
	this->txtStatus->SetText(status.ToCString());
}

Bool SSWR::AVIRead::AVIRDBImportForm::EnsureSchema(Text::CString targetSchema, NN<Text::StringBuilderUTF8> errMsg)
{
	Text::CStringNN nnSchema;
	if (!targetSchema.SetTo(nnSchema))
	{
		return true;
	}
	Data::ArrayListStringNN schemaNames;
	this->db->QuerySchemaNames(schemaNames);
	Bool found = false;
	UIntOS i = 0;
	UIntOS j = schemaNames.GetCount();
	while (i < j)
	{
		if (schemaNames.GetItemNoCheck(i)->Equals(nnSchema))
		{
			found = true;
			break;
		}
		i++;
	}
	schemaNames.FreeAll();
	if (!found)
	{
		if (!this->db->CreateSchema(nnSchema))
		{
			errMsg->ClearStr();
			errMsg->Append(CSTR("Failed to create schema "));
			errMsg->Append(nnSchema);
			errMsg->Append(CSTR(": "));
			this->db->GetLastErrorMsg(errMsg);
			return false;
		}
	}
	return true;
}

void SSWR::AVIRead::AVIRDBImportForm::ImportDatabase(Text::CStringNN sourcePath, NN<DB::ReadingDB> srcDB, NN<SourceTables> tables, Text::CString targetSchema, UIntOS sqlGroup, Bool skipGDB, OutParam<UIntOS> totalInserted, OutParam<UIntOS> totalFailed)
{
	UIntOS srcInserted = 0;
	UIntOS srcFailed = 0;
	Data::ArrayListStringNN tableNames;
	srcDB->QueryTableNames(nullptr, tableNames);
	Data::Sort::ArtificialQuickSort::Sort<NN<Text::String>>(tableNames, NN<Data::Comparator<NN<Text::String>>>(tableNames));

	Text::StringBuilderUTF8 sbInsert;
	Text::StringBuilderUTF8 firstErr;
	DB::SQLBuilder sql(this->db);
	UIntOS i = 0;
	UIntOS j = tables->names.GetCount();
	while (i < j)
	{
		if (!tables->checked.GetItem(i))
		{
			i++;
			continue;
		}
		NN<Text::String> tableName = tables->names.GetItemNoCheck(i);
		if (skipGDB && tableName->StartsWith(CSTR("GDB_")))
		{
			this->AddResultRow(sourcePath, targetSchema, tableName->ToCString(), CSTR("Skipped"), 0, 0, CSTR("Skipped GDB_ table"));
			i++;
			continue;
		}
		if (tableNames.SortedIndexOfC(tableName->ToCString()) < 0)
		{
			this->AddResultRow(sourcePath, targetSchema, tableName->ToCString(), CSTR("Error"), 0, 0, CSTR("Selected table was not found in the source"));
			i++;
			continue;
		}

		NN<DB::TableDef> tabDef;
		Optional<DB::TableDef> optTabDef = nullptr;
		Text::CStringNN action = CSTR("Created");
		Bool succ = true;
		firstErr.ClearStr();

		if (this->db->GetTableDef(targetSchema, tableName->ToCString()).SetTo(tabDef))
		{
			tabDef->SetSchemaName(targetSchema);
			optTabDef = tabDef;
			action = CSTR("Replaced");
			if (!this->db->DeleteTableData(targetSchema, tableName->ToCString()))
			{
				succ = false;
				firstErr.Append(CSTR("Failed to delete table data: "));
				this->db->GetLastErrorMsg(firstErr);
			}
		}
		else if (srcDB->GetTableDef(nullptr, tableName->ToCString()).SetTo(tabDef))
		{
			tabDef->SetSchemaName(targetSchema);
			DB::SQL::SQLCreateTableCommand cmd(tabDef, false);
			sql.Clear();
			sql.AppendSQLCommand(cmd);
			if (this->db->ExecuteNonQuery(sql.ToCString()) < -1)
			{
				succ = false;
				firstErr.Append(CSTR("Failed to create table: "));
				this->db->GetLastErrorMsg(firstErr);
			}
			else
			{
				optTabDef = tabDef;
			}
			if (!succ)
			{
				tabDef.Delete();
			}
		}
		else
		{
			succ = false;
			firstErr.Append(CSTR("Failed to get table definition"));
		}

		if (!succ)
		{
			this->AddResultRow(sourcePath, targetSchema, tableName->ToCString(), CSTR("Error"), 0, 0, firstErr.ToCString());
			optTabDef.Delete();
			i++;
			continue;
		}

		if (optTabDef.SetTo(tabDef))
		{
			UIntOS insertedCnt = 0;
			UIntOS failedCnt = 0;
			NN<DB::DBReader> r;
			if (!srcDB->QueryTableData(nullptr, tableName->ToCString(), nullptr, 0, 0, nullptr, nullptr).SetTo(r))
			{
				firstErr.Append(CSTR("Failed to query source table: "));
				srcDB->GetLastErrorMsg(firstErr);
				this->AddResultRow(sourcePath, targetSchema, tableName->ToCString(), CSTR("Error"), 0, 0, firstErr.ToCString());
			}
			else
			{
				UIntOS insertCnt = 0;
				UIntOS batchPrefixLen = INVALID_INDEX;
				sbInsert.ClearStr();
				while (r->ReadNext())
				{
					sql.Clear();
					DB::SQLGenerator::GenInsertCmd(sql, tabDef, r);
					Text::CStringNN sqlStr = sql.ToCString();
					UIntOS k = sqlStr.IndexOf(CSTR(") values ("));
					if (sqlGroup == 1 || k == INVALID_INDEX)
					{
						if (insertCnt > 0)
						{
							this->FlushInsertBatch(sbInsert, insertCnt, insertedCnt, failedCnt, firstErr);
							insertCnt = 0;
							batchPrefixLen = INVALID_INDEX;
						}
						if (this->db->ExecuteNonQuery(sqlStr) != 1)
						{
							failedCnt++;
							if (firstErr.GetLength() == 0)
							{
								this->db->GetLastErrorMsg(firstErr);
							}
						}
						else
						{
							insertedCnt++;
						}
					}
					else if (sbInsert.GetLength() == 0)
					{
						sbInsert.Append(sqlStr);
						insertCnt = 1;
						batchPrefixLen = k;
					}
					else if (k != batchPrefixLen || sbInsert.GetLength() < k || !Text::StrEqualsC(sbInsert.v, k, sqlStr.v, k))
					{
						this->FlushInsertBatch(sbInsert, insertCnt, insertedCnt, failedCnt, firstErr);
						sbInsert.Append(sqlStr);
						insertCnt = 1;
						batchPrefixLen = k;
					}
					else
					{
						sbInsert.AppendUTF8Char(',');
						sbInsert.AppendC(sqlStr.v + k + 9, sqlStr.leng - k - 9);
						insertCnt++;
						if (insertCnt >= sqlGroup)
						{
							this->FlushInsertBatch(sbInsert, insertCnt, insertedCnt, failedCnt, firstErr);
							insertCnt = 0;
							batchPrefixLen = INVALID_INDEX;
						}
					}
				}
				srcDB->CloseReader(r);
				if (insertCnt > 0)
				{
					this->FlushInsertBatch(sbInsert, insertCnt, insertedCnt, failedCnt, firstErr);
				}
				srcInserted += insertedCnt;
				srcFailed += failedCnt;
				this->AddResultRow(sourcePath, targetSchema, tableName->ToCString(), action, insertedCnt, failedCnt, firstErr.ToCString());
			}
			tabDef.Delete();
		}
		i++;
	}
	tableNames.FreeAll();
	totalInserted.Set(srcInserted);
	totalFailed.Set(srcFailed);
}

IntOS SSWR::AVIRead::AVIRDBImportForm::FlushInsertBatch(NN<Text::StringBuilderUTF8> sbInsert, UIntOS insertCnt, InOutParam<UIntOS> insertedCnt, InOutParam<UIntOS> failedCnt, NN<Text::StringBuilderUTF8> firstErr)
{
	IntOS res = this->db->ExecuteNonQuery(sbInsert->ToCString());
	if (res == (IntOS)insertCnt)
	{
		insertedCnt.Set(insertedCnt.Get() + insertCnt);
	}
	else if (res >= 0)
	{
		insertedCnt.Set(insertedCnt.Get() + (UIntOS)res);
		failedCnt.Set(failedCnt.Get() + (insertCnt - (UIntOS)res));
		if (firstErr->GetLength() == 0)
		{
			firstErr->Append(CSTR("Inserted row count mismatch"));
		}
	}
	else
	{
		failedCnt.Set(failedCnt.Get() + insertCnt);
		if (firstErr->GetLength() == 0)
		{
			this->db->GetLastErrorMsg(firstErr);
		}
	}
	sbInsert->ClearStr();
	return res;
}

void SSWR::AVIRead::AVIRDBImportForm::AddResultRow(Text::CStringNN source, Text::CString targetSchema, Text::CStringNN table, Text::CStringNN action, UIntOS inserted, UIntOS failed, Text::CStringNN message)
{
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	Text::CStringNN schema = targetSchema.OrEmpty();
	UIntOS low = 0;
	UIntOS high = this->resultSchemas.GetCount();
	while (low < high)
	{
		UIntOS mid = low + (high - low) / 2;
		NN<Text::String> existingSchema = this->resultSchemas.GetItemNoCheck(mid);
		IntOS cmp = Text::StrCompareFastC(existingSchema->v, existingSchema->leng, schema.v, schema.leng);
		if (cmp == 0)
		{
			NN<Text::String> existingTable = this->resultTables.GetItemNoCheck(mid);
			cmp = Text::StrCompareFastC(existingTable->v, existingTable->leng, table.v, table.leng);
		}
		if (cmp <= 0)
		{
			low = mid + 1;
		}
		else
		{
			high = mid;
		}
	}
	this->resultSchemas.Insert(low, Text::String::New(schema));
	this->resultTables.Insert(low, Text::String::New(table));
	UIntOS row = this->lvResult->InsertItem(low, source, 0);
	this->lvResult->SetSubItem(row, 1, schema);
	this->lvResult->SetSubItem(row, 2, table);
	this->lvResult->SetSubItem(row, 3, action);
	sptr = Text::StrUIntOS(sbuff, inserted);
	this->lvResult->SetSubItem(row, 4, CSTRP(sbuff, sptr));
	sptr = Text::StrUIntOS(sbuff, failed);
	this->lvResult->SetSubItem(row, 5, CSTRP(sbuff, sptr));
	this->lvResult->SetSubItem(row, 6, message);
}

SSWR::AVIRead::AVIRDBImportForm::AVIRDBImportForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<DB::DBTool> db) : UI::GUIForm(parent, 1024, 600, ui)
{
	this->core = core;
	this->db = db;
	this->updatingSchema = false;
	this->tableSourceIndex = INVALID_INDEX;
	this->SetFont(nullptr, 8.25, false);
	Text::StringBuilderUTF8 title;
	title.Append(CSTR("Import Database - "));
	db->GetDBConn()->GetConnName(title);
	this->SetText(title.ToCString());
	this->SetDPI(core->GetMonitorHDPI(this->GetHMonitor()), core->GetMonitorDDPI(this->GetHMonitor()));

	this->pnlControl = ui->NewPanel(*this);
	this->pnlControl->SetRect(0, 0, 100, 64, false);
	this->pnlControl->SetDockType(UI::GUIControl::DockType::Top);
	this->lblSchema = ui->NewLabel(this->pnlControl, CSTR("Import Schema"));
	this->lblSchema->SetRect(4, 4, 105, 23, false);
	this->txtSchema = ui->NewTextBox(this->pnlControl, CSTR(""));
	this->txtSchema->SetRect(110, 4, 188, 23, false);
	this->txtSchema->SetEnabled(false);
	this->lblSQLGroup = ui->NewLabel(this->pnlControl, CSTR("SQL Group"));
	this->lblSQLGroup->SetRect(310, 4, 70, 23, false);
	this->txtSQLGroup = ui->NewTextBox(this->pnlControl, CSTR("1000"));
	this->txtSQLGroup->SetRect(384, 4, 80, 23, false);
	this->chkSkipGDB = ui->NewCheckBox(this->pnlControl, CSTR("Skip GDB_*"), true);
	this->chkSkipGDB->SetRect(478, 4, 100, 23, false);
	this->btnImport = ui->NewButton(this->pnlControl, CSTR("Import"));
	this->btnImport->SetRect(590, 4, 80, 23, false);
	this->btnImport->SetEnabled(false);
	this->btnImport->HandleButtonClick(OnImportClicked, this);
	this->txtStatus = ui->NewTextBox(this->pnlControl, CSTR("Drop database/FGDB files or folders here, then select a source to choose its tables."));
	this->txtStatus->SetRect(4, 32, 900, 23, false);
	this->txtStatus->SetReadOnly(true);

	this->lvSource = ui->NewListView(*this, UI::ListViewStyle::Table, 3);
	this->lvSource->SetRect(0, 0, 100, 120, false);
	this->lvSource->SetDockType(UI::GUIControl::DockType::Top);
	this->lvSource->SetFullRowSelect(true);
	this->lvSource->SetShowGrid(true);
	this->lvSource->AddColumn(CSTR("Source File"), 350);
	this->lvSource->AddColumn(CSTR("Detected Schema"), 220);
	this->lvSource->AddColumn(CSTR("Import Schema"), 220);
	this->lvSource->HandleSelChg(OnSourceSelChanged, this);
	this->txtSchema->HandleTextChanged(OnSchemaChanged, this);

	NN<UI::GUIPanel> pnlTables = ui->NewPanel(*this);
	pnlTables->SetRect(0, 0, 260, 100, false);
	pnlTables->SetDockType(UI::GUIControl::DockType::Left);
	NN<UI::GUIPanel> pnlTableControl = ui->NewPanel(pnlTables);
	pnlTableControl->SetRect(0, 0, 100, 54, false);
	pnlTableControl->SetDockType(UI::GUIControl::DockType::Top);
	NN<UI::GUILabel> lblTables = ui->NewLabel(pnlTableControl, CSTR("Tables to Import"));
	lblTables->SetRect(4, 0, 140, 23, false);
	this->btnCheckAll = ui->NewButton(pnlTableControl, CSTR("Check All"));
	this->btnCheckAll->SetRect(4, 25, 86, 23, false);
	this->btnCheckAll->SetEnabled(false);
	this->btnCheckAll->HandleButtonClick(OnCheckAllClicked, this);
	this->btnUncheckAll = ui->NewButton(pnlTableControl, CSTR("Uncheck All"));
	this->btnUncheckAll->SetRect(94, 25, 86, 23, false);
	this->btnUncheckAll->SetEnabled(false);
	this->btnUncheckAll->HandleButtonClick(OnUncheckAllClicked, this);
	this->lbTables = ui->NewCheckedListBox(pnlTables);
	this->lbTables->SetDockType(UI::GUIControl::DockType::Fill);

	this->lvResult = ui->NewListView(*this, UI::ListViewStyle::Table, 7);
	this->lvResult->SetDockType(UI::GUIControl::DockType::Fill);
	this->lvResult->SetFullRowSelect(true);
	this->lvResult->SetShowGrid(true);
	this->lvResult->AddColumn(CSTR("Source"), 200);
	this->lvResult->AddColumn(CSTR("Schema"), 130);
	this->lvResult->AddColumn(CSTR("Table"), 160);
	this->lvResult->AddColumn(CSTR("Action"), 80);
	this->lvResult->AddColumn(CSTR("Inserted"), 80);
	this->lvResult->AddColumn(CSTR("Failed"), 80);
	this->lvResult->AddColumn(CSTR("Message"), 280);

	this->HandleDropFiles(OnDropFiles, this);
}

SSWR::AVIRead::AVIRDBImportForm::~AVIRDBImportForm()
{
	this->updatingSchema = true;
	this->sourceFiles.FreeAll();
	this->sourceSchemas.FreeAll();
	this->sourceTables.DeleteAll();
	this->resultSchemas.FreeAll();
	this->resultTables.FreeAll();
}

void SSWR::AVIRead::AVIRDBImportForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
