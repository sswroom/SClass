#include "Stdafx.h"
#include "Data/ArrayListNative.hpp"
#include "Data/ArrayListStringNN.h"
#include "DB/ColDef.h"
#include "DB/DBReader.h"
#include "DB/ReadingDBTool.h"
#include "DB/SQLBuilder.h"
#include "Math/Math_C.h"
#include "Math/Geometry/LineString.h"
#include "Math/Geometry/MultiPolygon.h"
#include "Math/Geometry/Polyline.h"
#include "SSWR/AVIRead/AVIRDBVerifyGeometryForm.h"

static void AppendGeometryFunction(NN<DB::SQLBuilder> sql, NN<Text::String> geometry, Bool mysql, Text::CStringNZ mysqlName, Text::CStringNZ mssqlName)
{
	if (mysql)
	{
		sql->AppendCmdC(mysqlName);
		sql->AppendCmdC(CSTR("("));
		sql->AppendCol(geometry->ToCString());
		sql->AppendCmdC(CSTR(")"));
	}
	else
	{
		sql->AppendCol(geometry->ToCString());
		sql->AppendCmdC(CSTR("."));
		sql->AppendCmdC(mssqlName);
		sql->AppendCmdC(CSTR("()"));
	}
}

static Bool FilePolygonHasPoints(NN<Math::Geometry::Polygon> polygon)
{
	UIntOS i = 0;
	while (i < polygon->GetCount())
	{
		NN<Math::Geometry::LinearRing> ring;
		if (!polygon->GetItem(i).SetTo(ring) || ring->GetPointCount() == 0)
			return false;
		i++;
	}
	return true;
}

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
	NN<DB::DBConn> db;
	if (!this->db.SetTo(db))
	{
		this->VerifyFile(percentage);
		return;
	}
	if (db->GetSQLType() == DB::SQLType::MySQL || db->GetSQLType() == DB::SQLType::MSSQL)
	{
		this->VerifyOtherSQL(db, percentageText.ToCString());
		return;
	}
	if (db->GetSQLType() != DB::SQLType::PostgreSQL)
	{
		this->txtStatus->SetText(CSTR("Verification unavailable for this database."));
		this->ui->ShowMsgOK(CSTR("Only PostgreSQL, MySQL and SQL Server connections are supported."), CSTR("Verify Geometries"), this);
		return;
	}
	Data::ArrayListStringNN tables;
	Data::ArrayListStringNN geometries;
	Data::ArrayListStringNN objectIds;
	Data::ArrayListNative<UInt32> flags;
	DB::SQLBuilder sql(DB::SQLType::PostgreSQL, db->IsAxisAware(), db->GetTzQhr());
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
	if (!db->ExecuteReader(sql.ToCString()).SetTo(r))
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
	db->CloseReader(r);
	Bool success = db->GetLastDataError() == DB::DBConn::DataError::NoError;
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
		sql.AppendStr(percentageText.ToCString());
		sql.AppendCmdC(CSTR("::double precision then 'Difference > ' || "));
		sql.AppendStr(percentageText.ToCString());
		sql.AppendCmdC(CSTR(" || '%; ' else '' end || "
			"case when object_id is null then 'Missing OBJECTID; ' else '' end as problem from ("
			"select *, case when reference = 0 then case when diff = 0 then 0::double precision end "
			"else diff / reference * 100 end as percentage from (select "));
		if (objectId->leng > 0)
		{
			sql.AppendCol(objectId->ToCString());
			sql.AppendCmdC(CSTR("::text"));
		}
		else
		{
			sql.AppendCmdC(CSTR("null::text"));
		}
		sql.AppendCmdC(CSTR(" as object_id, st_dimension("));
		sql.AppendCol(geometry->ToCString());
		sql.AppendCmdC(CSTR(") as dim, case when st_dimension("));
		sql.AppendCol(geometry->ToCString());
		sql.AppendCmdC(CSTR(") = 1 then "));
		if (colFlags & 1)
		{
			sql.AppendCmdC(CSTR("st_length("));
			sql.AppendCol(geometry->ToCString());
			sql.AppendCmdC(CSTR(") - \"Shape_Length\"::double precision"));
		}
		else
		{
			sql.AppendCmdC(CSTR("null::double precision"));
		}
		sql.AppendCmdC(CSTR(" when st_dimension("));
		sql.AppendCol(geometry->ToCString());
		sql.AppendCmdC(CSTR(") = 2 then "));
		if (colFlags & 2)
		{
			sql.AppendCmdC(CSTR("st_area(st_curvetoline("));
			sql.AppendCol(geometry->ToCString());
			sql.AppendCmdC(CSTR(", 0.001, 2)) - \"Shape_Area\"::double precision"));
		}
		else
		{
			sql.AppendCmdC(CSTR("null::double precision"));
		}
		sql.AppendCmdC(CSTR(" end as diff, case when st_dimension("));
		sql.AppendCol(geometry->ToCString());
		sql.AppendCmdC(CSTR(") = 1 then "));
		sql.AppendCmdC((colFlags & 1) ? CSTR("\"Shape_Length\"::double precision") : CSTR("null::double precision"));
		sql.AppendCmdC(CSTR(" when st_dimension("));
		sql.AppendCol(geometry->ToCString());
		sql.AppendCmdC(CSTR(") = 2 then "));
		sql.AppendCmdC((colFlags & 2) ? CSTR("\"Shape_Area\"::double precision") : CSTR("null::double precision"));
		sql.AppendCmdC(CSTR(" end as reference, st_isvalid(case when st_dimension("));
		sql.AppendCol(geometry->ToCString());
		sql.AppendCmdC(CSTR(") = 2 and st_hasarc("));
		sql.AppendCol(geometry->ToCString());
		sql.AppendCmdC(CSTR(") then st_curvetoline("));
		sql.AppendCol(geometry->ToCString());
		sql.AppendCmdC(CSTR(", 0.001, 2) else "));
		sql.AppendCol(geometry->ToCString());
		sql.AppendCmdC(CSTR(" end) as valid, st_npoints("));
		sql.AppendCol(geometry->ToCString());
		sql.AppendCmdC(CSTR(") as npoints from only "));
		sql.AppendCol(this->schema->ToCString());
		sql.AppendCmdC(CSTR("."));
		sql.AppendCol(table->ToCString());
		sql.AppendCmdC(CSTR(" where "));
		sql.AppendCol(geometry->ToCString());
		sql.AppendCmdC(CSTR(" is not null) measurements) percentages "
			"where not valid or (dim in (1, 2) and (diff is null or percentage is null or abs(percentage) > "));
		sql.AppendStr(percentageText.ToCString());
		sql.AppendCmdC(CSTR("::double precision or abs(diff) >= 'Infinity'::double precision or abs(reference) >= 'Infinity'::double precision))"));
		if (!db->ExecuteReader(sql.ToCString()).SetTo(r))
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
		db->CloseReader(r);
		if (db->GetLastDataError() != DB::DBConn::DataError::NoError)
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

void SSWR::AVIRead::AVIRDBVerifyGeometryForm::VerifyOtherSQL(NN<DB::DBConn> db, Text::CStringNZ percentageText)
{
	Bool mysql = db->GetSQLType() == DB::SQLType::MySQL;
	DB::SQLBuilder sql(db->GetSQLType(), db->IsAxisAware(), db->GetTzQhr());
	if (mysql)
	{
		sql.AppendCmdC(CSTR("select c.table_name, c.column_name, "
			"coalesce((select x.column_name from information_schema.columns x where x.table_schema=c.table_schema and x.table_name=c.table_name and lower(x.column_name)='shape_length' order by x.ordinal_position limit 1), ''), "
			"coalesce((select x.column_name from information_schema.columns x where x.table_schema=c.table_schema and x.table_name=c.table_name and lower(x.column_name)='shape_area' order by x.ordinal_position limit 1), ''), "
			"coalesce((select x.column_name from information_schema.columns x where x.table_schema=c.table_schema and x.table_name=c.table_name and lower(x.column_name)='objectid' order by x.ordinal_position limit 1), '') "
			"from information_schema.columns c join information_schema.tables t on t.table_schema=c.table_schema and t.table_name=c.table_name "
			"where t.table_type='BASE TABLE' and c.table_schema="));
		if (this->schema->leng == 0)
			sql.AppendCmdC(CSTR("database()"));
		else
			sql.AppendStr(this->schema);
		sql.AppendCmdC(CSTR(" and lower(c.data_type) in ('geometry','point','linestring','polygon','multipoint','multilinestring','multipolygon','geometrycollection') order by c.table_name,c.ordinal_position"));
	}
	else
	{
		sql.AppendCmdC(CSTR("select t.name, g.name, "
			"coalesce((select top 1 x.name from sys.columns x where x.object_id=t.object_id and lower(x.name)='shape_length' order by x.column_id), ''), "
			"coalesce((select top 1 x.name from sys.columns x where x.object_id=t.object_id and lower(x.name)='shape_area' order by x.column_id), ''), "
			"coalesce((select top 1 x.name from sys.columns x where x.object_id=t.object_id and lower(x.name)='objectid' order by x.column_id), '') "
			"from sys.tables t join sys.schemas s on s.schema_id=t.schema_id "
			"join sys.columns g on g.object_id=t.object_id join sys.types typ on typ.user_type_id=g.user_type_id "
			"where typ.name in ('geometry','geography') and s.name="));
		sql.AppendStr(this->schema);
		sql.AppendCmdC(CSTR(" order by t.name,g.column_id"));
	}
	Data::ArrayListStringNN tables;
	Data::ArrayListStringNN geometries;
	Data::ArrayListStringNN lengths;
	Data::ArrayListStringNN areas;
	Data::ArrayListStringNN objectIds;
	NN<DB::DBReader> r;
	if (!db->ExecuteReader(sql.ToCString()).SetTo(r))
	{
		this->ShowDBError(CSTR("Error querying geometry metadata"));
		return;
	}
	while (r->ReadNext())
	{
		tables.Add(r->GetNewStrNN(0));
		geometries.Add(r->GetNewStrNN(1));
		lengths.Add(r->GetNewStrNN(2));
		areas.Add(r->GetNewStrNN(3));
		objectIds.Add(r->GetNewStrNN(4));
	}
	db->CloseReader(r);
	Bool success = db->GetLastDataError() == DB::DBConn::DataError::NoError;
	if (!success)
		this->ShowDBError(CSTR("Error reading geometry metadata"));
	UIntOS i = 0;
	while (success && i < tables.GetCount())
	{
		NN<Text::String> table = tables.GetItemNoCheck(i);
		NN<Text::String> geometry = geometries.GetItemNoCheck(i);
		NN<Text::String> length = lengths.GetItemNoCheck(i);
		NN<Text::String> area = areas.GetItemNoCheck(i);
		NN<Text::String> objectId = objectIds.GetItemNoCheck(i);
		sql.Clear();
		sql.AppendCmdC(CSTR("select object_id, dim, diff, reference, valid, npoints, percentage, concat("
			"case when valid=0 then 'Invalid geometry; ' else '' end, "
			"case when valid=0 then '' when dim in (1,2) and diff is null then 'Missing comparison; ' "
			"when dim in (1,2) and percentage is null then 'Zero reference; ' "
			"when abs(percentage) > cast("));
		sql.AppendStr(percentageText);
		sql.AppendCmdC(mysql ? CSTR(" as double)") : CSTR(" as float)"));
		sql.AppendCmdC(CSTR(" then concat('Difference > ', "));
		sql.AppendStr(percentageText);
		sql.AppendCmdC(CSTR(", '%; ') else '' end, "
			"case when object_id is null then 'Missing OBJECTID; ' else '' end) as problem "
			"from (select object_id,dim,diff,reference,valid,npoints, "
			"case when reference=0 then case when diff=0 then 0.0 end else diff/reference*100.0 end as percentage "
			"from (select object_id,dim,measured-reference as diff,reference,valid,npoints from (select "));
		if (objectId->leng > 0)
		{
			sql.AppendCmdC(CSTR("cast("));
			sql.AppendCol(objectId->ToCString());
			sql.AppendCmdC(mysql ? CSTR(" as char)") : CSTR(" as nvarchar(255))"));
		}
		else
			sql.AppendCmdC(CSTR("null"));
		sql.AppendCmdC(CSTR(" as object_id, "));
		AppendGeometryFunction(sql, geometry, mysql, CSTR("ST_Dimension"), CSTR("STDimension"));
		sql.AppendCmdC(CSTR(" as dim, case when "));
		AppendGeometryFunction(sql, geometry, mysql, CSTR("ST_IsValid"), CSTR("STIsValid"));
		sql.AppendCmdC(CSTR("=1 and "));
		AppendGeometryFunction(sql, geometry, mysql, CSTR("ST_Dimension"), CSTR("STDimension"));
		sql.AppendCmdC(CSTR("=1 then "));
		AppendGeometryFunction(sql, geometry, mysql, CSTR("ST_Length"), CSTR("STLength"));
		sql.AppendCmdC(CSTR(" when "));
		AppendGeometryFunction(sql, geometry, mysql, CSTR("ST_IsValid"), CSTR("STIsValid"));
		sql.AppendCmdC(CSTR("=1 and "));
		AppendGeometryFunction(sql, geometry, mysql, CSTR("ST_Dimension"), CSTR("STDimension"));
		sql.AppendCmdC(CSTR("=2 then "));
		AppendGeometryFunction(sql, geometry, mysql, CSTR("ST_Area"), CSTR("STArea"));
		sql.AppendCmdC(CSTR(" end as measured, case when "));
		AppendGeometryFunction(sql, geometry, mysql, CSTR("ST_Dimension"), CSTR("STDimension"));
		sql.AppendCmdC(CSTR("=1 then "));
		if (length->leng > 0)
		{
			sql.AppendCmdC(CSTR("cast("));
			sql.AppendCol(length->ToCString());
			sql.AppendCmdC(mysql ? CSTR(" as double)") : CSTR(" as float)"));
		}
		else
			sql.AppendCmdC(mysql ? CSTR("cast(null as double)") : CSTR("cast(null as float)"));
		sql.AppendCmdC(CSTR(" when "));
		AppendGeometryFunction(sql, geometry, mysql, CSTR("ST_Dimension"), CSTR("STDimension"));
		sql.AppendCmdC(CSTR("=2 then "));
		if (area->leng > 0)
		{
			sql.AppendCmdC(CSTR("cast("));
			sql.AppendCol(area->ToCString());
			sql.AppendCmdC(mysql ? CSTR(" as double)") : CSTR(" as float)"));
		}
		else
			sql.AppendCmdC(mysql ? CSTR("cast(null as double)") : CSTR("cast(null as float)"));
		sql.AppendCmdC(CSTR(" end as reference, "));
		AppendGeometryFunction(sql, geometry, mysql, CSTR("ST_IsValid"), CSTR("STIsValid"));
		sql.AppendCmdC(CSTR(" as valid, "));
		if (mysql)
		{
			sql.AppendCmdC(CSTR("case when GeometryType("));
			sql.AppendCol(geometry->ToCString());
			sql.AppendCmdC(CSTR(")='LINESTRING' then ST_NumPoints("));
			sql.AppendCol(geometry->ToCString());
			sql.AppendCmdC(CSTR(") end"));
		}
		else
			AppendGeometryFunction(sql, geometry, mysql, CSTR("ST_NumPoints"), CSTR("STNumPoints"));
		sql.AppendCmdC(CSTR(" as npoints from "));
		if (this->schema->leng > 0)
		{
			sql.AppendCol(this->schema->ToCString());
			sql.AppendCmdC(CSTR("."));
		}
		sql.AppendCol(table->ToCString());
		sql.AppendCmdC(CSTR(" where "));
		sql.AppendCol(geometry->ToCString());
		sql.AppendCmdC(CSTR(" is not null) raw_measurements) measurements) percentages "
			"where valid=0 or (dim in (1,2) and (diff is null or percentage is null or abs(percentage)>cast("));
		sql.AppendStr(percentageText);
		sql.AppendCmdC(mysql ? CSTR(" as double)))") : CSTR(" as float)))"));
		if (!db->ExecuteReader(sql.ToCString()).SetTo(r))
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
					value.Append(CSTR("<missing>"));
				this->lvProblems->SetSubItem(row, col + 2, value.ToCString());
				col++;
			}
		}
		db->CloseReader(r);
		if (db->GetLastDataError() != DB::DBConn::DataError::NoError)
		{
			this->ShowDBError(CSTR("Error reading verification results"));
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
	lengths.FreeAll();
	areas.FreeAll();
	objectIds.FreeAll();
}

void SSWR::AVIRead::AVIRDBVerifyGeometryForm::VerifyFile(Double percentage)
{
	Data::ArrayListStringNN tables;
	this->source->QueryTableNames(this->schema->ToCString(), tables);
	UIntOS geometryColumns = 0;
	Bool success = true;
	UIntOS i = 0;
	while (success && i < tables.GetCount())
	{
		NN<Text::String> table = tables.GetItemNoCheck(i);
		NN<DB::DBReader> r;
		if (!this->source->QueryTableData(this->schema->ToCString(), table->ToCString(), nullptr, 0, 0, nullptr, nullptr).SetTo(r))
		{
			Text::StringBuilderUTF8 context;
			context.Append(CSTR("Error opening table "));
			context.Append(table);
			this->ShowDBError(context.ToCString());
			success = false;
			break;
		}
		Data::ArrayListNative<UIntOS> geometryIndices;
		Data::ArrayListStringNN geometryNames;
		UIntOS objectId = INVALID_INDEX;
		UIntOS primaryKey = INVALID_INDEX;
		UIntOS length = INVALID_INDEX;
		UIntOS area = INVALID_INDEX;
		UIntOS col = 0;
		while (col < r->ColCount())
		{
			DB::ColDef def(CSTR(""));
			if (!r->GetColDef(col, def))
			{
				this->ShowDBError(CSTR("Error reading table columns"));
				success = false;
				break;
			}
			NN<Text::String> name = def.GetColName();
			if (def.GetColType() == DB::DBUtil::CT_Vector)
			{
				geometryIndices.Add(col);
				geometryNames.Add(name->Clone());
				geometryColumns++;
			}
			else if (name->EqualsICase(UTF8STRC("OBJECTID")))
				objectId = col;
			else if (name->EqualsICase(UTF8STRC("Shape_Length")))
				length = col;
			else if (name->EqualsICase(UTF8STRC("Shape_Area")))
				area = col;
			if (def.IsPK() && primaryKey == INVALID_INDEX)
				primaryKey = col;
			col++;
		}
		if (objectId == INVALID_INDEX)
			objectId = primaryKey;
		while (success && geometryIndices.GetCount() > 0 && r->ReadNext())
		{
			UIntOS j = 0;
			while (j < geometryIndices.GetCount())
			{
				UIntOS geomCol = geometryIndices.GetItem(j);
				if (r->IsNull(geomCol))
				{
					j++;
					continue;
				}
				Text::StringBuilderUTF8 problem;
				NN<Math::Geometry::Vector2D> geometry;
				Int32 dimension = -1;
				Double measured = 0;
				Double reference = 0;
				Double difference = 0;
				Double percent = 0;
				Bool hasMeasurement = false;
				Bool hasReference = false;
				Bool hasDifference = false;
				Bool hasPercentage = false;
				UIntOS points = 0;
				Bool decoded = r->GetVector(geomCol).SetTo(geometry);
				if (!decoded)
				{
					problem.Append(CSTR("Unable to decode geometry; "));
				}
				else
				{
					points = geometry->GetPointCount();
					Math::Geometry::Vector2D::VectorType type = geometry->GetVectorType();
					if (type == Math::Geometry::Vector2D::VectorType::LineString ||
						type == Math::Geometry::Vector2D::VectorType::Polyline ||
						type == Math::Geometry::Vector2D::VectorType::CircularString ||
						type == Math::Geometry::Vector2D::VectorType::CompoundCurve ||
						type == Math::Geometry::Vector2D::VectorType::MultiCurve)
						dimension = 1;
					else if (type == Math::Geometry::Vector2D::VectorType::Polygon ||
						type == Math::Geometry::Vector2D::VectorType::MultiPolygon ||
						type == Math::Geometry::Vector2D::VectorType::CurvePolygon ||
						type == Math::Geometry::Vector2D::VectorType::MultiSurface)
						dimension = 2;
					else if (type == Math::Geometry::Vector2D::VectorType::Point || type == Math::Geometry::Vector2D::VectorType::MultiPoint)
						dimension = 0;
					Bool converted = true;
					if (geometry->HasCurve())
					{
						NN<Math::Geometry::Vector2D> simple;
						if (geometry->ToSimpleShape().SetTo(simple))
						{
							geometry.Delete();
							geometry = simple;
							type = geometry->GetVectorType();
						}
						else
						{
							problem.Append(CSTR("Unable to linearize geometry; "));
							converted = false;
						}
					}
					if (converted && type == Math::Geometry::Vector2D::VectorType::LineString)
					{
						measured = NN<Math::Geometry::LineString>::ConvertFrom(geometry)->CalcHLength();
						hasMeasurement = true;
					}
					else if (converted && type == Math::Geometry::Vector2D::VectorType::Polyline)
					{
						measured = NN<Math::Geometry::Polyline>::ConvertFrom(geometry)->CalcHLength();
						hasMeasurement = true;
					}
					else if (converted && type == Math::Geometry::Vector2D::VectorType::Polygon)
					{
						if (FilePolygonHasPoints(NN<Math::Geometry::Polygon>::ConvertFrom(geometry)))
						{
							measured = geometry->CalArea();
							hasMeasurement = true;
						}
						else
							problem.Append(CSTR("Empty polygon ring; "));
					}
					else if (converted && type == Math::Geometry::Vector2D::VectorType::MultiPolygon)
					{
						NN<Math::Geometry::MultiPolygon> multi = NN<Math::Geometry::MultiPolygon>::ConvertFrom(geometry);
						Bool validRings = true;
						UIntOS k = 0;
						NN<Math::Geometry::Polygon> polygon;
						while (k < multi->GetCount())
						{
							if (!multi->GetItem(k).SetTo(polygon) || !FilePolygonHasPoints(polygon))
								validRings = false;
							k++;
						}
						if (validRings)
						{
							measured = geometry->CalArea();
							hasMeasurement = true;
						}
						else
							problem.Append(CSTR("Empty polygon ring; "));
					}
					else if (converted && type != Math::Geometry::Vector2D::VectorType::Point && type != Math::Geometry::Vector2D::VectorType::MultiPoint)
						problem.Append(CSTR("Geometry type not checked; "));
					geometry.Delete();
				}
				UIntOS refCol = dimension == 1 ? length : (dimension == 2 ? area : INVALID_INDEX);
				if (hasMeasurement)
				{
					if (refCol == INVALID_INDEX || r->IsNull(refCol))
						problem.Append(CSTR("Missing comparison; "));
					else
					{
						hasReference = true;
						reference = r->GetDblOrNAN(refCol);
						difference = measured - reference;
						hasDifference = true;
						if (Math::IsNAN(measured) || Math::IsInfinity(measured) || Math::IsNAN(reference) ||
							Math::IsInfinity(reference) || Math::IsNAN(difference) || Math::IsInfinity(difference))
							problem.Append(CSTR("Non-finite measurement; "));
						else if (reference == 0 && difference != 0)
							problem.Append(CSTR("Zero reference; "));
						else
						{
							percent = reference == 0 ? 0 : difference / reference * 100;
							hasPercentage = true;
							if (Math::IsNAN(percent) || Math::IsInfinity(percent))
								problem.Append(CSTR("Non-finite measurement; "));
							else if (percent > percentage || percent < -percentage)
							{
								problem.Append(CSTR("Difference > "));
								problem.AppendDouble(percentage);
								problem.Append(CSTR("%; "));
							}
						}
					}
				}
				if (problem.GetLength() > 0)
				{
					Text::StringBuilderUTF8 value;
					if (objectId == INVALID_INDEX || !r->GetStr(objectId, value))
					{
						value.Append(CSTR("<missing>"));
						problem.Append(CSTR("Missing OBJECTID; "));
					}
					UIntOS row = this->lvProblems->AddItem(table, nullptr);
					this->lvProblems->SetSubItem(row, 1, geometryNames.GetItemNoCheck(j));
					this->lvProblems->SetSubItem(row, 2, value.ToCString());
					value.ClearStr();
					if (dimension >= 0) value.AppendI32(dimension); else value.Append(CSTR("<missing>"));
					this->lvProblems->SetSubItem(row, 3, value.ToCString());
					value.ClearStr();
					if (hasDifference) value.AppendDouble(difference); else value.Append(CSTR("<missing>"));
					this->lvProblems->SetSubItem(row, 4, value.ToCString());
					value.ClearStr();
					if (hasReference) value.AppendDouble(reference); else value.Append(CSTR("<missing>"));
					this->lvProblems->SetSubItem(row, 5, value.ToCString());
					this->lvProblems->SetSubItem(row, 6, CSTR("Not checked"));
					value.ClearStr();
					if (decoded) value.AppendUIntOS(points); else value.Append(CSTR("<missing>"));
					this->lvProblems->SetSubItem(row, 7, value.ToCString());
					value.ClearStr();
					if (hasPercentage) value.AppendDouble(percent); else value.Append(CSTR("<missing>"));
					this->lvProblems->SetSubItem(row, 8, value.ToCString());
					this->lvProblems->SetSubItem(row, 9, problem.ToCString());
				}
				j++;
			}
		}
		this->source->CloseReader(r);
		geometryNames.FreeAll();
		i++;
	}
	if (success)
	{
		Text::StringBuilderUTF8 status;
		status.Append(CSTR("Limited scan: "));
		status.AppendUIntOS(geometryColumns);
		status.Append(CSTR(" geometry column(s), "));
		status.AppendUIntOS(this->lvProblems->GetCount());
		status.Append(CSTR(" problem(s). Validity and read errors not checked."));
		this->txtStatus->SetText(status.ToCString());
	}
	tables.FreeAll();
}

void SSWR::AVIRead::AVIRDBVerifyGeometryForm::ShowDBError(Text::CStringNZ context)
{
	Text::StringBuilderUTF8 msg;
	msg.Append(context);
	msg.Append(CSTR(": "));
	NN<DB::DBConn> db;
	if (this->db.SetTo(db))
		db->GetLastErrorMsg(msg);
	else
		this->source->GetLastErrorMsg(msg);
	this->txtStatus->SetText(CSTR("Verification incomplete."));
	this->ui->ShowMsgOK(msg.ToCString(), CSTR("Verify Geometries"), this);
}

SSWR::AVIRead::AVIRDBVerifyGeometryForm::AVIRDBVerifyGeometryForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<DB::ReadingDB> source, NN<Text::String> schema) : UI::GUIForm(parent, 1024, 600, ui)
{
	this->core = core;
	this->source = source;
	this->db = nullptr;
	if (source->IsFullConn())
		this->db = NN<DB::DBConn>::ConvertFrom(source);
	else if (source->IsDBTool())
		this->db = NN<DB::ReadingDBTool>::ConvertFrom(source)->GetDBConn();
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
