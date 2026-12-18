#include "Stdafx.h"
#include "Data/ArrayListNative.hpp"
#include "Data/ArrayListStringNN.h"
#include "DB/DBReader.h"
#include "DB/SQLBuilder.h"
#include "Math/Math_C.h"
#include "SSWR/AVIRead/AVIRDBVerifyGeometryForm.h"

void __stdcall SSWR::AVIRead::AVIRDBVerifyGeometryForm::OnVerifyClicked(AnyType userObj)
{
	userObj.GetNN<SSWR::AVIRead::AVIRDBVerifyGeometryForm>()->Verify();
}

void SSWR::AVIRead::AVIRDBVerifyGeometryForm::Verify()
{
	Text::StringBuilderUTF8 percentageText;
	this->txtPercentage->GetText(percentageText);
	Bool hasDigit = false;
	Bool hasDecimal = false;
	Bool valid = true;
	UIntOS textIndex = 0;
	while (textIndex < percentageText.GetLength())
	{
		UTF8Char c = percentageText.v[textIndex];
		if (c >= '0' && c <= '9')
			hasDigit = true;
		else if (c == '.' && !hasDecimal)
			hasDecimal = true;
		else
			valid = false;
		textIndex++;
	}
	Double percentage;
	if (!valid || !hasDigit || !percentageText.ToDouble(percentage) || Math::IsNAN(percentage) || Math::IsInfinity(percentage))
	{
		this->ui->ShowMsgOK(CSTR("Please enter a finite, non-negative percentage."), CSTR("Verify Geometries"), this);
		return;
	}
	this->lvProblems->ClearItems();
	this->txtStatus->SetText(CSTR("Verifying..."));
	Data::ArrayListStringNN tables;
	Data::ArrayListStringNN geometries;
	Data::ArrayListStringNN objectIds;
	Data::ArrayListNative<UInt32> flags;
	DB::SQLBuilder sql(DB::SQLType::PostgreSQL, this->db->IsAxisAware(), this->db->GetTzQhr());
	sql.AppendCmdC(CSTR("select t.relname, a.attname, "
		"exists (select 1 from pg_catalog.pg_attribute x where x.attrelid = t.oid and x.attname = 'Shape_Length' and x.attnum > 0 and not x.attisdropped), "
		"exists (select 1 from pg_catalog.pg_attribute x where x.attrelid = t.oid and x.attname = 'Shape_Area' and x.attnum > 0 and not x.attisdropped), "
		"coalesce((select x.attname from pg_catalog.pg_attribute x where x.attrelid = t.oid and lower(x.attname) = 'objectid' "
		"and x.attnum > 0 and not x.attisdropped order by (x.attname = 'OBJECTID') desc, x.attnum limit 1), '') "
		"from pg_catalog.pg_class t join pg_catalog.pg_namespace n on n.oid = t.relnamespace "
		"join pg_catalog.pg_attribute a on a.attrelid = t.oid and a.attnum > 0 and not a.attisdropped "
		"join pg_catalog.pg_type typ on typ.oid = a.atttypid where n.nspname = "));
	sql.AppendStr(this->schema);
	sql.AppendCmdC(CSTR(" and t.relkind in ('r', 'p') and typ.typname = 'geometry' order by t.relname, a.attname"));
	NN<DB::DBReader> r;
	if (!this->db->ExecuteReader(sql.ToCString()).SetTo(r))
	{
		this->ShowDBError(CSTR("Error querying geometry metadata"));
		return;
	}
	while (r->ReadNext())
	{
		tables.Add(r->GetNewStrNN(0));
		geometries.Add(r->GetNewStrNN(1));
		flags.Add((r->GetBool(2) ? 1U : 0U) | (r->GetBool(3) ? 2U : 0U));
		objectIds.Add(r->GetNewStrNN(4));
	}
	this->db->CloseReader(r);
	Bool success = this->db->GetLastDataError() == DB::DBConn::DataError::NoError;
	if (!success)
	{
		this->ShowDBError(CSTR("Error reading geometry metadata"));
	}
	UIntOS i = 0;
	while (success && i < tables.GetCount())
	{
		NN<Text::String> table = tables.GetItemNoCheck(i);
		NN<Text::String> geometry = geometries.GetItemNoCheck(i);
		NN<Text::String> objectId = objectIds.GetItemNoCheck(i);
		UInt32 colFlags = flags.GetItem(i);
		sql.Clear();
		sql.AppendCmdC(CSTR("select object_id, dim, diff, reference, valid, npoints, percentage, "
			"case when not valid then 'Invalid geometry; ' else '' end || "
			"case when dim in (1, 2) and diff is null then 'Missing comparison; ' "
			"when abs(diff) >= 'Infinity'::double precision or abs(reference) >= 'Infinity'::double precision "
			"or abs(percentage) >= 'Infinity'::double precision then 'Non-finite measurement; ' "
			"when dim in (1, 2) and percentage is null then 'Zero reference; ' "
			"when abs(percentage) > "));
		sql.AppendStrC(percentageText.ToCString());
		sql.AppendCmdC(CSTR("::double precision then 'Difference > ' || "));
		sql.AppendStrC(percentageText.ToCString());
		sql.AppendCmdC(CSTR(" || '%; ' else '' end || "
			"case when object_id is null then 'Missing OBJECTID; ' else '' end as problem from ("
			"select *, case when reference = 0 then case when diff = 0 then 0::double precision end "
			"else diff / reference * 100 end as percentage from (select "));
		if (objectId->leng > 0)
		{
			sql.AppendCol(objectId->v);
			sql.AppendCmdC(CSTR("::text"));
		}
		else
		{
			sql.AppendCmdC(CSTR("null::text"));
		}
		sql.AppendCmdC(CSTR(" as object_id, st_dimension("));
		sql.AppendCol(geometry->v);
		sql.AppendCmdC(CSTR(") as dim, case when st_dimension("));
		sql.AppendCol(geometry->v);
		sql.AppendCmdC(CSTR(") = 1 then "));
		if (colFlags & 1)
		{
			sql.AppendCmdC(CSTR("st_length("));
			sql.AppendCol(geometry->v);
			sql.AppendCmdC(CSTR(") - \"Shape_Length\"::double precision"));
		}
		else
		{
			sql.AppendCmdC(CSTR("null::double precision"));
		}
		sql.AppendCmdC(CSTR(" when st_dimension("));
		sql.AppendCol(geometry->v);
		sql.AppendCmdC(CSTR(") = 2 then "));
		if (colFlags & 2)
		{
			sql.AppendCmdC(CSTR("st_area(st_curvetoline("));
			sql.AppendCol(geometry->v);
			sql.AppendCmdC(CSTR(", 0.001, 2)) - \"Shape_Area\"::double precision"));
		}
		else
		{
			sql.AppendCmdC(CSTR("null::double precision"));
		}
		sql.AppendCmdC(CSTR(" end as diff, case when st_dimension("));
		sql.AppendCol(geometry->v);
		sql.AppendCmdC(CSTR(") = 1 then "));
		sql.AppendCmdC((colFlags & 1) ? CSTR("\"Shape_Length\"::double precision") : CSTR("null::double precision"));
		sql.AppendCmdC(CSTR(" when st_dimension("));
		sql.AppendCol(geometry->v);
		sql.AppendCmdC(CSTR(") = 2 then "));
		sql.AppendCmdC((colFlags & 2) ? CSTR("\"Shape_Area\"::double precision") : CSTR("null::double precision"));
		sql.AppendCmdC(CSTR(" end as reference, st_isvalid(case when st_dimension("));
		sql.AppendCol(geometry->v);
		sql.AppendCmdC(CSTR(") = 2 and st_hasarc("));
		sql.AppendCol(geometry->v);
		sql.AppendCmdC(CSTR(") then st_curvetoline("));
		sql.AppendCol(geometry->v);
		sql.AppendCmdC(CSTR(", 0.001, 2) else "));
		sql.AppendCol(geometry->v);
		sql.AppendCmdC(CSTR(" end) as valid, st_npoints("));
		sql.AppendCol(geometry->v);
		sql.AppendCmdC(CSTR(") as npoints from only "));
		sql.AppendCol(this->schema->v);
		sql.AppendCmdC(CSTR("."));
		sql.AppendCol(table->v);
		sql.AppendCmdC(CSTR(" where "));
		sql.AppendCol(geometry->v);
		sql.AppendCmdC(CSTR(" is not null) measurements) percentages "
			"where not valid or (dim in (1, 2) and (diff is null or percentage is null or abs(percentage) > "));
		sql.AppendStrC(percentageText.ToCString());
		sql.AppendCmdC(CSTR("::double precision or abs(diff) >= 'Infinity'::double precision or abs(reference) >= 'Infinity'::double precision))"));
		if (!this->db->ExecuteReader(sql.ToCString()).SetTo(r))
		{
			Text::StringBuilderUTF8 context;
			context.Append(CSTR("Error verifying "));
			context.Append(table);
			context.AppendUTF8Char('.');
			context.Append(geometry);
			this->ShowDBError(context.ToCString());
			success = false;
			break;
		}
		while (r->ReadNext())
		{
			UIntOS row = this->lvProblems->AddItem(table, nullptr);
			this->lvProblems->SetSubItem(row, 1, geometry);
			Text::StringBuilderUTF8 value;
			UIntOS col = 0;
			while (col < 8)
			{
				value.ClearStr();
				if (!r->GetStr(col, value))
				{
					value.Append(CSTR("<missing>"));
				}
				this->lvProblems->SetSubItem(row, col + 2, value.ToCString());
				col++;
			}
		}
		this->db->CloseReader(r);
		if (this->db->GetLastDataError() != DB::DBConn::DataError::NoError)
		{
			Text::StringBuilderUTF8 context;
			context.Append(CSTR("Error reading results for "));
			context.Append(table);
			context.AppendUTF8Char('.');
			context.Append(geometry);
			this->ShowDBError(context.ToCString());
			success = false;
		}
		i++;
	}
	if (success)
	{
		Text::StringBuilderUTF8 status;
		status.AppendUIntOS(tables.GetCount());
		status.Append(CSTR(" geometry column(s) checked; "));
		status.AppendUIntOS(this->lvProblems->GetCount());
		status.Append(CSTR(" problem record(s)."));
		this->txtStatus->SetText(status.ToCString());
	}
	tables.FreeAll();
	geometries.FreeAll();
	objectIds.FreeAll();
}

void SSWR::AVIRead::AVIRDBVerifyGeometryForm::ShowDBError(Text::CStringNN context)
{
	Text::StringBuilderUTF8 msg;
	msg.Append(context);
	msg.Append(CSTR(": "));
	this->db->GetLastErrorMsg(msg);
	this->txtStatus->SetText(CSTR("Verification incomplete."));
	this->ui->ShowMsgOK(msg.ToCString(), CSTR("Verify Geometries"), this);
}

SSWR::AVIRead::AVIRDBVerifyGeometryForm::AVIRDBVerifyGeometryForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<DB::DBConn> db, NN<Text::String> schema) : UI::GUIForm(parent, 1024, 600, ui)
{
	this->core = core;
	this->db = db;
	this->schema = schema->Clone();
	this->SetFont(nullptr, 8.25, false);
	Text::StringBuilderUTF8 title;
	title.Append(CSTR("Verify Geometries - "));
	title.Append(schema);
	this->SetText(title.ToCString());
	this->SetDPI(core->GetMonitorHDPI(this->GetHMonitor()), core->GetMonitorDDPI(this->GetHMonitor()));
	this->pnlControl = ui->NewPanel(*this);
	this->pnlControl->SetRect(0, 0, 100, 64, false);
	this->pnlControl->SetDockType(UI::GUIControl::DockType::Top);
	this->btnVerify = ui->NewButton(this->pnlControl, CSTR("Verify"));
	this->btnVerify->SetRect(4, 4, 100, 23, false);
	this->btnVerify->HandleButtonClick(OnVerifyClicked, this);
	this->lblPercentage = ui->NewLabel(this->pnlControl, CSTR("Difference threshold (%)"));
	this->lblPercentage->SetRect(110, 4, 145, 23, false);
	this->txtPercentage = ui->NewTextBox(this->pnlControl, CSTR("10.0"));
	this->txtPercentage->SetRect(260, 4, 100, 23, false);
	this->txtStatus = ui->NewTextBox(this->pnlControl, CSTR("Press Verify to check the selected schema."));
	this->txtStatus->SetRect(4, 32, 900, 23, false);
	this->txtStatus->SetReadOnly(true);
	this->lvProblems = ui->NewListView(*this, UI::ListViewStyle::Table, 10);
	this->lvProblems->SetDockType(UI::GUIControl::DockType::Fill);
	this->lvProblems->SetFullRowSelect(true);
	this->lvProblems->SetShowGrid(true);
	this->lvProblems->AddColumn(CSTR("Table"), 140);
	this->lvProblems->AddColumn(CSTR("Geometry"), 120);
	this->lvProblems->AddColumn(CSTR("OBJECTID"), 100);
	this->lvProblems->AddColumn(CSTR("Dimension"), 75);
	this->lvProblems->AddColumn(CSTR("Difference"), 100);
	this->lvProblems->AddColumn(CSTR("Reference"), 100);
	this->lvProblems->AddColumn(CSTR("Valid"), 60);
	this->lvProblems->AddColumn(CSTR("Points"), 75);
	this->lvProblems->AddColumn(CSTR("Difference %"), 100);
	this->lvProblems->AddColumn(CSTR("Problem"), 240);
}

SSWR::AVIRead::AVIRDBVerifyGeometryForm::~AVIRDBVerifyGeometryForm()
{
	this->schema->Release();
}

void SSWR::AVIRead::AVIRDBVerifyGeometryForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
