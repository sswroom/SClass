#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "DB/DBRow.h"
#include "Math/WKTWriter.h"

void __stdcall DB::DBRow::FreeField(NN<DB::DBRow::Field> field)
{
	DataType dtype = GetDataType(field);
	if (dtype == DT_STRING)
	{
		OPTSTR_DEL(field->committedData.str);
		OPTSTR_DEL(field->currentData.str);
	}
	else if (dtype == DT_VECTOR)
	{
		field->committedData.vec.Delete();
		field->currentData.vec.Delete();
	}
	else if (dtype == DT_BINARY)
	{
		MemFreeArrOpt(field->committedData.bin);
		MemFreeArrOpt(field->currentData.bin);
	}
	MemFreeNN(field);
}

DB::DBRow::DataType DB::DBRow::GetDataType(NN<DB::DBRow::Field> field)
{
	switch (field->def->GetColType())
	{
	case DB::DBUtil::CT_Date:
	case DB::DBUtil::CT_DateTime:
	case DB::DBUtil::CT_DateTimeTZ:
		return DT_DATETIME;
	case DB::DBUtil::CT_UTF8Char:
	case DB::DBUtil::CT_UTF16Char:
	case DB::DBUtil::CT_UTF32Char:
	case DB::DBUtil::CT_VarUTF8Char:
	case DB::DBUtil::CT_VarUTF16Char:
	case DB::DBUtil::CT_VarUTF32Char:
	case DB::DBUtil::CT_UUID:
		return DT_STRING;
	case DB::DBUtil::CT_Bool:
	case DB::DBUtil::CT_Byte:
	case DB::DBUtil::CT_Int16:
	case DB::DBUtil::CT_Int32:
	case DB::DBUtil::CT_Int64:
	case DB::DBUtil::CT_UInt16:
	case DB::DBUtil::CT_UInt32:
	case DB::DBUtil::CT_UInt64:
		return DT_INT64;
	case DB::DBUtil::CT_Float:
	case DB::DBUtil::CT_Double:
	case DB::DBUtil::CT_Decimal:
		return DT_DOUBLE;
	case DB::DBUtil::CT_Vector:
		return DT_VECTOR;
	case DB::DBUtil::CT_Binary:
		return DT_BINARY;
	case DB::DBUtil::CT_Unknown:
		return DT_UNKNOWN;
	}
	return DT_UNKNOWN;
}

Bool DB::DBRow::SetFieldNull(NN<DB::DBRow::Field> field)
{
	DB::DBRow::DataType dtype = this->GetDataType(field);
	switch (dtype)
	{
	case DT_STRING:
		OPTSTR_DEL(field->currentData.str);
		break;
	case DT_VECTOR:
		field->currentData.vec.Delete();
		break;
	case DT_BINARY:
		MemFreeArrOpt(field->currentData.bin);
		break;
	case DT_DATETIME:
	case DT_INT64:
	case DT_DOUBLE:
	case DT_UNKNOWN:
		break;
	}
	field->currentChanged = true;
	field->currentNull = true;
	return true;
}

Bool DB::DBRow::SetFieldStr(NN<DB::DBRow::Field> field, Text::CString strValue)
{
	DB::DBRow::DataType dtype = this->GetDataType(field);
	if (dtype != DT_STRING)
	{
		return false;
	}
	OPTSTR_DEL(field->currentData.str);
	field->currentData.str = Text::String::NewOrNull(strValue);
	field->currentChanged = true;
	field->currentNull = field->currentData.str.IsNull();
	return true;
}

Bool DB::DBRow::SetFieldInt64(NN<DB::DBRow::Field> field, Int64 intValue)
{
	DB::DBRow::DataType dtype = this->GetDataType(field);
	if (dtype != DT_INT64)
	{
		return false;
	}
	field->currentData.iVal = intValue;
	field->currentChanged = true;
	field->currentNull = false;
	return true;
}

Bool DB::DBRow::SetFieldDouble(NN<DB::DBRow::Field> field, Double dblValue)
{
	DB::DBRow::DataType dtype = this->GetDataType(field);
	if (dtype != DT_DOUBLE)
	{
		return false;
	}
	field->currentData.dVal = dblValue;
	field->currentChanged = true;
	field->currentNull = false;
	return true;
}

Bool DB::DBRow::SetFieldDate(NN<DB::DBRow::Field> field, const Data::Timestamp &ts)
{
	DB::DBRow::DataType dtype = this->GetDataType(field);
	if (dtype != DT_DATETIME)
	{
		return false;
	}
	field->currentChanged = true;
	if (ts.IsNull())
	{
		field->currentNull = true;
	}
	else
	{
		field->currentData.ts = ts;
		field->currentNull = false;
	}
	return true;
}

Bool DB::DBRow::SetFieldVector(NN<DB::DBRow::Field> field, Optional<Math::Geometry::Vector2D> vec)
{
	DB::DBRow::DataType dtype = this->GetDataType(field);
	if (dtype != DT_VECTOR)
	{
		return false;
	}
	field->currentData.vec.Delete();
	field->currentChanged = true;
	NN<Math::Geometry::Vector2D> nnvec;
	if (!vec.SetTo(nnvec))
	{
		field->currentNull = true;
	}
	else
	{
		field->currentData.vec = nnvec->Clone().Ptr();
		field->currentNull = false;
	}
	return true;
}

Bool DB::DBRow::SetFieldBinary(NN<DB::DBRow::Field> field, UnsafeArrayOpt<const UInt8> buff, UIntOS buffSize)
{
	DB::DBRow::DataType dtype = this->GetDataType(field);
	if (dtype != DT_BINARY)
	{
		return false;
	}
	MemFreeArrOpt(field->currentData.bin);
	field->currentChanged = true;
	UnsafeArray<const UInt8> nnbuff;;
	if (!buff.SetTo(nnbuff))
	{
		field->currentNull = true;
	}
	else
	{
		UnsafeArray<UInt8> newBuff;
		field->currentData.bin = newBuff = MemAllocArr(UInt8, buffSize + 4);
		WriteLUInt32(&newBuff[0], (UInt32)buffSize);
		MemCopyNO(&newBuff[4], &nnbuff[0], buffSize);
		field->currentNull = false;
	}
	return true;
}

Bool DB::DBRow::IsFieldNull(NN<DB::DBRow::Field> field) const
{
	if (field->currentChanged)
	{
		return field->currentNull;
	}
	else
	{
		return field->committedNull;
	}
}

Optional<Text::String> DB::DBRow::GetFieldStr(NN<DB::DBRow::Field> field) const
{
	DataType dtype = this->GetDataType(field);
	if (dtype != DT_STRING)
	{
		return nullptr;
	}
	if (field->currentChanged)
	{
		return field->currentData.str;
	}
	else
	{
		return field->committedData.str;
	}	
}

Int64 DB::DBRow::GetFieldInt64(NN<DB::DBRow::Field> field) const
{
	DataType dtype = this->GetDataType(field);
	if (dtype != DT_INT64)
	{
		return 0;
	}
	if (field->currentChanged)
	{
		return field->currentData.iVal;
	}
	else
	{
		return field->committedData.iVal;
	}
}

Double DB::DBRow::GetFieldDouble(NN<DB::DBRow::Field> field) const
{
	DataType dtype = this->GetDataType(field);
	if (dtype != DT_DOUBLE)
	{
		return 0;
	}
	if (field->currentChanged)
	{
		return field->currentData.dVal;
	}
	else
	{
		return field->committedData.dVal;
	}
}

Data::Timestamp DB::DBRow::GetFieldDate(NN<DB::DBRow::Field> field) const
{
	DataType dtype = this->GetDataType(field);
	if (dtype != DT_DATETIME)
	{
		return Data::Timestamp(nullptr);
	}
	if (field->currentChanged)
	{
		return field->currentData.ts;
	}
	else
	{
		return field->committedData.ts;
	}
}

Optional<Math::Geometry::Vector2D> DB::DBRow::GetFieldVector(NN<DB::DBRow::Field> field) const
{
	DataType dtype = this->GetDataType(field);
	if (dtype != DT_VECTOR)
	{
		return nullptr;
	}
	if (field->currentChanged)
	{
		return field->currentData.vec;
	}
	else
	{
		return field->committedData.vec;
	}	
}

UnsafeArrayOpt<const UInt8> DB::DBRow::GetFieldBinary(NN<DB::DBRow::Field> field, OutParam<UIntOS> buffSize) const
{
	DataType dtype = this->GetDataType(field);
	if (dtype != DT_BINARY)
	{
		return nullptr;
	}
	UnsafeArrayOpt<const UInt8> binBuff;
	UnsafeArray<const UInt8> nnbinBuff;
	if (field->currentChanged)
	{
		binBuff = field->currentData.bin;
	}
	else
	{
		binBuff = field->committedData.bin;
	}
	
	if (binBuff.SetTo(nnbinBuff))
	{
		buffSize.Set(ReadLUInt32(&nnbinBuff[0]));
		return nnbinBuff + 4;
	}
	else
	{
		return nullptr;
	}
}


DB::DBRow::DBRow(NN<TableDef> table)
{
	this->table = table;
	NN<DB::ColDef> col;
	NN<DB::DBRow::Field> field;
	Data::ArrayIterator<NN<DB::ColDef>> it = table->ColIterator();
	while (it.HasNext())
	{
		col = it.Next();
		field = MemAllocNN(DB::DBRow::Field);
		field->def = col.Ptr();
		field->currentNull = true;
		field->currentData.iVal = 0;
		field->currentChanged = false;
		field->committedNull = true;
		field->committedData.iVal = 0;
		this->dataMap.PutNN(field->def->GetColName(), field);
	}
}

DB::DBRow::~DBRow()
{
	this->dataMap.FreeAll(FreeField);
}

Bool DB::DBRow::SetByReader(NN<DB::DBReader> r, Bool commit)
{
	NN<DB::ColDef> col;
	NN<DB::DBRow::Field> field;
	Data::ArrayIterator<NN<DB::ColDef>> it = table->ColIterator();
	UIntOS i = 0;
	while (it.HasNext())
	{
		col = it.Next();
		if (!this->dataMap.GetNN(col->GetColName()).SetTo(field))
		{
			return false;
		}
		if (r->IsNull(i))
		{
			this->SetFieldNull(field);
		}
		else
		{
			DB::DBRow::DataType dtype = this->GetDataType(field);
			switch (dtype)
			{
			case DT_BINARY:
				{
					UIntOS size = r->GetBinarySize(i);
					UnsafeArray<UInt8> buff = MemAllocArr(UInt8, size);
					r->GetBinary(i, buff);
					this->SetFieldBinary(field, UnsafeArray<const UInt8>(buff), size);
					MemFreeArr(buff);
				}
				break;
			case DT_VECTOR:
				{
					Optional<Math::Geometry::Vector2D> vec = r->GetVector(i);
					this->SetFieldVector(field, vec);
					vec.Delete();
				}
				break;
			case DT_INT64:
				this->SetFieldInt64(field, r->GetInt64(i));
				break;
			case DT_STRING:
				{
					NN<Text::String> s = r->GetNewStrNN(i);
					this->SetFieldStr(field, s->ToCString());
					s->Release();
				}
				break;
			case DT_DOUBLE:
				this->SetFieldDouble(field, r->GetDblOrNAN(i));
				break;
			case DT_DATETIME:
				this->SetFieldDate(field, r->GetTimestamp(i));
				break;
			case DT_UNKNOWN:
				break;
			}
		}
		i++;
	}
	if (commit)
	{
		this->Commit();
	}
	return true;
}

DB::ColDef *DB::DBRow::GetFieldType(Text::CStringNN fieldName) const
{
	NN<DB::DBRow::Field> field;
	if (this->dataMap.GetC(fieldName).SetTo(field))
	{
		return field->def;
	}
	else
	{
		return 0;
	}
}

DB::DBRow::DataType DB::DBRow::GetFieldDataType(Text::CStringNN fieldName) const
{
	NN<DB::DBRow::Field> field;
	if (this->dataMap.GetC(fieldName).SetTo(field))
	{
		return this->GetDataType(field);
	}
	return DT_UNKNOWN;
}

Bool DB::DBRow::SetValueNull(Text::CStringNN fieldName)
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return false;
	}
	return this->SetFieldNull(field);
}

Bool DB::DBRow::SetValueStr(Text::CStringNN fieldName, Text::CString strValue)
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return false;
	}
	return this->SetFieldStr(field, strValue);
}

Bool DB::DBRow::SetValueInt64(Text::CStringNN fieldName, Int64 intValue)
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return false;
	}
	return this->SetFieldInt64(field, intValue);
}

Bool DB::DBRow::SetValueDouble(Text::CStringNN fieldName, Double dblValue)
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return false;
	}
	return this->SetFieldDouble(field, dblValue);
}

Bool DB::DBRow::SetValueDate(Text::CStringNN fieldName, const Data::Timestamp &ts)
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return false;
	}
	return this->SetFieldDate(field, ts);
}

Bool DB::DBRow::SetValueVector(Text::CStringNN fieldName, Optional<Math::Geometry::Vector2D> vec)
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return false;
	}
	return this->SetFieldVector(field, vec);
}

Bool DB::DBRow::SetValueBinary(Text::CStringNN fieldName, UnsafeArrayOpt<const UInt8> buff, UIntOS buffSize)
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return false;
	}
	return this->SetFieldBinary(field, buff, buffSize);
}

Bool DB::DBRow::IsNull(Text::CStringNN fieldName) const
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return true;
	}
	return this->IsFieldNull(field);
}

Optional<Text::String> DB::DBRow::GetValueStr(Text::CStringNN fieldName) const
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return nullptr;
	}
	return this->GetFieldStr(field);
}

Int64 DB::DBRow::GetValueInt64(Text::CStringNN fieldName) const
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return 0;
	}
	return this->GetFieldInt64(field);
}

Double DB::DBRow::GetValueDouble(Text::CStringNN fieldName) const
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return 0;
	}
	return this->GetFieldDouble(field);
}

Data::Timestamp DB::DBRow::GetValueDate(Text::CStringNN fieldName) const
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return Data::Timestamp(nullptr);
	}
	return this->GetFieldDate(field);
}

Optional<Math::Geometry::Vector2D> DB::DBRow::GetValueVector(Text::CStringNN fieldName) const
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return nullptr;
	}
	return this->GetFieldVector(field);
}

UnsafeArrayOpt<const UInt8> DB::DBRow::GetValueBinary(Text::CStringNN fieldName, OutParam<UIntOS> buffSize) const
{
	NN<DB::DBRow::Field> field;
	if (!this->dataMap.GetC(fieldName).SetTo(field))
	{
		return nullptr;
	}
	return this->GetFieldBinary(field, buffSize);
}

void DB::DBRow::Commit()
{
	NN<DB::DBRow::Field> field;
	UIntOS i = this->dataMap.GetCount();
	while (i-- > 0)
	{
		field = this->dataMap.GetItemNoCheck(i);
		if (field->currentChanged)
		{
			DataType dtype = this->GetDataType(field);
			switch (dtype)
			{
			case DT_STRING:
				OPTSTR_DEL(field->committedData.str);
				field->committedData.str = field->currentData.str;
				field->currentData.str = nullptr;
				break;
			case DT_VECTOR:
				field->committedData.vec.Delete();
				field->committedData.vec = field->currentData.vec;
				field->currentData.vec = nullptr;
				break;
			case DT_DATETIME:
				field->committedData.ts = field->currentData.ts;
				field->currentData.ts.inst = Data::TimeInstant(0, 0);
				break;
			case DT_INT64:
				field->committedData.iVal = field->currentData.iVal;
				field->currentData.iVal = 0;
				break;
			case DT_DOUBLE:
				field->committedData.dVal = field->currentData.dVal;
				field->currentData.dVal = 0;
				break;
			case DT_BINARY:
				MemFreeArrOpt(field->committedData.bin);
				field->committedData.bin = field->currentData.bin;
				field->currentData.bin = nullptr;
				break;
			case DT_UNKNOWN:
				field->committedData.iVal = field->currentData.iVal;
				field->currentData.iVal = 0;
				break;
			}

			field->committedNull = field->currentNull;
			field->currentNull = true;
			field->currentChanged = false;
		}
	}
}

void DB::DBRow::Rollback()
{
	NN<DB::DBRow::Field> field;
	UIntOS i = this->dataMap.GetCount();
	while (i-- > 0)
	{
		field = this->dataMap.GetItemNoCheck(i);
		if (field->currentChanged)
		{
			DataType dtype = this->GetDataType(field);
			switch (dtype)
			{
			case DT_STRING:
				OPTSTR_DEL(field->currentData.str);
				break;
			case DT_VECTOR:
				field->currentData.vec.Delete();
				break;
			case DT_DATETIME:
				field->currentData.ts.inst = Data::TimeInstant(0, 0);
				break;
			case DT_BINARY:
				MemFreeArrOpt(field->currentData.bin);
				break;
			case DT_INT64:
				field->currentData.iVal = 0;
				break;
			case DT_DOUBLE:
				field->currentData.dVal = 0;
				break;
			case DT_UNKNOWN:
				field->currentData.iVal = 0;
				break;
			}

			field->currentNull = true;;
			field->currentChanged = false;
		}
	}
}

Bool DB::DBRow::GetSinglePKI64(OutParam<Int64> key) const
{
	Bool hasKey = false;
	NN<DB::DBRow::Field> field;
	UIntOS i = this->dataMap.GetCount();
	while (i-- > 0)
	{
		field = this->dataMap.GetItemNoCheck(i);
		if (field->def->IsPK())
		{
			if (hasKey)
			{
				return false;
			}
			else if (this->GetDataType(field) != DT_INT64)
			{
				return false;
			}
			else if (this->IsFieldNull(field))
			{
				return false;
			}
			key.Set(this->GetFieldInt64(field));
			hasKey = true;
		}
	}
	return hasKey;
}

void DB::DBRow::ToString(NN<Text::StringBuilderUTF8> sb) const
{
	UTF8Char sbuff[128];
	UnsafeArray<UTF8Char> sptr;
	NN<DB::ColDef> col;
	NN<DB::DBRow::Field> field;
	UnsafeArray<const UInt8> buff;
	Math::WKTWriter wkt;
	NN<Math::Geometry::Vector2D> vec;
	Optional<Text::String> s;
	Text::CStringNN cstr;
	DataType dtype;
	UIntOS k;
	UIntOS strLen;
	this->AppendTableName(sb);
	Data::ArrayIterator<NN<DB::ColDef>> it = this->table->ColIterator();
	Bool found = false;
	sb->AppendUTF8Char('[');
	while (it.HasNext())
	{
		col = it.Next();
		if (this->dataMap.GetC(col->GetColName()->ToCString()).SetTo(field))
		{
			if (found)
				sb->AppendC(UTF8STRC(", "));
			this->AppendVarNameForm(sb, col->GetColName()->v);
			sb->AppendUTF8Char('=');
			dtype = this->GetDataType(field);
			if (this->IsFieldNull(field))
			{
				sb->AppendC(UTF8STRC("null"));
			}
			else
			{
				switch (dtype)
				{
				case DT_DATETIME:
					sptr = this->GetFieldDate(field).ToString(sbuff);
					sb->AppendUTF8Char('\"');
					sb->AppendP(sbuff, sptr);
					sb->AppendUTF8Char('\"');
					break;
				case DT_BINARY:
					k = 0;
					if (this->GetFieldBinary(field, k).SetTo(buff))
					{
						strLen = DB::DBUtil::SDBBinLeng(buff, k, table->GetSQLType());
						if (strLen < sizeof(sbuff) - 1)
						{
							sptr = DB::DBUtil::SDBBin(sbuff, buff, k, table->GetSQLType());
							sb->AppendP(sbuff, sptr);
						}
						else
						{
							UnsafeArray<UTF8Char> tmpBuff = MemAllocArr(UTF8Char, strLen + 1);
							sptr = DB::DBUtil::SDBBin(tmpBuff, buff, k, table->GetSQLType());
							sb->AppendP(tmpBuff, sptr);
							MemFreeArr(tmpBuff);
						}
					}
					else
					{
						sb->Append(CSTR("null"));
					}
					break;
				case DT_DOUBLE:
					sptr = DB::DBUtil::SDBDbl(sbuff, this->GetFieldDouble(field), table->GetSQLType());
					sb->AppendP(sbuff, sptr);
					break;
				case DT_INT64:
					sptr = DB::DBUtil::SDBInt64(sbuff, this->GetFieldInt64(field), table->GetSQLType());
					sb->AppendP(sbuff, sptr);
					break;
				case DT_STRING:
					s = this->GetFieldStr(field);
					cstr = OPTSTR_CSTR(s).Or(CSTR(""));
					strLen = DB::DBUtil::SDBStrUTF8Leng(cstr.v, table->GetSQLType());
					if (strLen < sizeof(sbuff) - 1)
					{
						sptr = DB::DBUtil::SDBStrUTF8(sbuff, cstr.v, table->GetSQLType());
						sb->AppendP(sbuff, sptr);
					}
					else
					{
						UnsafeArray<UTF8Char> tmpBuff = MemAllocArr(UTF8Char, strLen + 1);
						sptr = DB::DBUtil::SDBStrUTF8(tmpBuff, cstr.v, table->GetSQLType());
						sb->AppendP(tmpBuff, sptr);
						MemFreeArr(tmpBuff);
					}
					break;
				case DT_VECTOR:
					if (this->GetFieldVector(field).SetTo(vec))
					{
						wkt.ToText(sb, vec);
					}
					break;
				case DT_UNKNOWN:
					sb->AppendC(UTF8STRC("?"));
					break;
				}
			}
			found = true;
		}
	}
	sb->AppendUTF8Char(']');
}

void DB::DBRow::AppendTableName(NN<Text::StringBuilderUTF8> sb) const
{
	Text::CStringNN tableName = this->table->GetTableName()->ToCString();
	UIntOS i = tableName.IndexOf('.');
	if (i != INVALID_INDEX)
	{
		tableName = tableName.Substring(i + 1);
	}
	Bool nextCap = true;
	UTF8Char c;
	i = 0;
	while (true)
	{
		c = tableName.v[i];
		if (c == 0)
			break;
		i++;
		if (c == '_')
		{
			nextCap = true;
		}
		else if (nextCap)
		{
			if (c >= 'a' && c <= 'z')
			{
				sb->AppendUTF8Char((UTF8Char)(c - 0x20));
			}
			else
			{
				sb->AppendUTF8Char(c);
			}
			nextCap = false;
		}
		else
		{
			if (c >= 'A' && c <= 'Z')
			{
				sb->AppendUTF8Char((UTF8Char)(c + 0x20));
			}
			else
			{
				sb->AppendUTF8Char(c);
			}
		}
	}
}

void DB::DBRow::AppendVarNameForm(NN<Text::StringBuilderUTF8> sb, UnsafeArray<const UTF8Char> colName) const
{
	Bool nextCap = false;
	UTF8Char c;
	while (true)
	{
		c = *colName++;
		if (c == 0)
			break;
		if (c == '_')
		{
			nextCap = true;
		}
		else if (nextCap)
		{
			if (c >= 'a' && c <= 'z')
			{
				sb->AppendUTF8Char((UTF8Char)(c - 0x20));
			}
			else
			{
				sb->AppendUTF8Char(c);
			}
			nextCap = false;
		}
		else
		{
			if (c >= 'A' && c <= 'Z')
			{
				sb->AppendUTF8Char((UTF8Char)(c + 0x20));
			}
			else
			{
				sb->AppendUTF8Char(c);
			}
		}
	}
}

NN<DB::TableDef> DB::DBRow::GetTableDef()
{
	return this->table;
}
