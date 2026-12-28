#include "Stdafx.h"
#include "Data/DateTime.h"
#include "DB/DBClassBuilder.h"
#include "DB/DBReader.h"
#include "DB/TableDef.h"
#include "Text/MyString.h"

Bool DB::DBReader::GetVariItem(UIntOS colIndex, NN<Data::VariItem> item)
{
	if (colIndex >= this->ColCount())
	{
		return false;
	}
	if (this->IsNull(colIndex))
	{
		item->SetNull();
		return true;
	}
	UIntOS size;
	switch (this->GetColType(colIndex, size))
	{
	case DB::DBUtil::CT_UTF8Char:
	case DB::DBUtil::CT_UTF16Char:
	case DB::DBUtil::CT_UTF32Char:
	case DB::DBUtil::CT_VarUTF8Char:
	case DB::DBUtil::CT_VarUTF16Char:
	case DB::DBUtil::CT_VarUTF32Char:
		{
			Optional<Text::String> s;
			item->SetStr(s = this->GetNewStr(colIndex));
			OPTSTR_DEL(s);
		}
		return true;
	case DB::DBUtil::CT_DateTimeTZ:
	case DB::DBUtil::CT_DateTime:
	case DB::DBUtil::CT_Date:
	{
		item->SetDate(this->GetTimestamp(colIndex));
		return true;
	}
	case DB::DBUtil::CT_Double:
	case DB::DBUtil::CT_Decimal:
		item->SetF64(this->GetDblOrNAN(colIndex));
		return true;
	case DB::DBUtil::CT_Float:
		item->SetF32((Single)this->GetDblOrNAN(colIndex));
		return true;
	case DB::DBUtil::CT_Bool:
		item->SetBool(this->GetBool(colIndex));
		return true;
	case DB::DBUtil::CT_Byte:
		item->SetU8((UInt8)this->GetInt32(colIndex));
		return true;
	case DB::DBUtil::CT_Int16:
		item->SetI16((Int16)this->GetInt32(colIndex));
		return true;
	case DB::DBUtil::CT_UInt16:
		item->SetU16((UInt16)this->GetInt32(colIndex));
		return true;
	case DB::DBUtil::CT_Int32:
		item->SetI32(this->GetInt32(colIndex));
		return true;
	case DB::DBUtil::CT_UInt32:
		item->SetU32((UInt32)this->GetInt32(colIndex));
		return true;
	case DB::DBUtil::CT_Int64:
		item->SetI64(this->GetInt64(colIndex));
		return true;
	case DB::DBUtil::CT_UInt64:
		item->SetU64((UInt64)this->GetInt64(colIndex));
		return true;
	case DB::DBUtil::CT_Binary:
		{
			size = this->GetBinarySize(colIndex);
			UnsafeArray<UInt8> binBuff = MemAllocArr(UInt8, size);
			this->GetBinary(colIndex, binBuff);
			item->SetByteArr(binBuff, size);
			MemFreeArr(binBuff);
			return true;
		}
		break;
	case DB::DBUtil::CT_Vector:
		{
			NN<Math::Geometry::Vector2D> vec;
			if (this->GetVector(colIndex).SetTo(vec))
			{
				item->SetVectorDirect(vec);
			}
			else
			{
				item->SetNull();
			}
			return true;
		}
	case DB::DBUtil::CT_UUID:
		{
			NN<Data::UUID> uuid;
			NEW_CLASSNN(uuid, Data::UUID());
			this->GetUUID(colIndex, uuid);
			item->SetUUIDDirect(uuid);
			return true;
		}
	case DB::DBUtil::CT_Unknown:
	default:
		return false;
	}
}

NN<DB::TableDef> DB::DBReader::GenTableDef(Text::CString schemaName, Text::CStringNZ tableName)
{
	NN<DB::TableDef> table;
	NN<DB::ColDef> colDef;
	UIntOS i;
	UIntOS j;
	NEW_CLASSNN(table, DB::TableDef(schemaName, tableName));
	i = 0;
	j = this->ColCount();
	while (i < j)
	{
		NEW_CLASSNN(colDef, DB::ColDef(CSTR("")));
		this->GetColDef(i, colDef);
		table->AddCol(colDef);
		i++;
	}
	return table;
}

NN<Data::VariObject> DB::DBReader::CreateVariObject()
{
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	UIntOS i;
	UIntOS j;
	UIntOS size;
	Optional<Text::String> ops;
	DB::DBUtil::ColType ctype;
	NN<Data::VariObject> obj;
	Data::DateTime dt;
	UnsafeArray<UInt8> binBuff;
	NEW_CLASSNN(obj, Data::VariObject(Data::VariObject::NameType::Database));
	i = 0;
	j = this->ColCount();
	while (i < j)
	{
		sptr = this->GetName(i, sbuff).Or(sbuff);
		if (this->IsNull(i))
		{
			obj->SetItemNull(CSTRP(sbuff, sptr));
		}
		else
		{
			ctype = this->GetColType(i, size);
			switch (ctype)
			{
			case DB::DBUtil::CT_UTF8Char:
			case DB::DBUtil::CT_UTF16Char:
			case DB::DBUtil::CT_UTF32Char:
			case DB::DBUtil::CT_VarUTF8Char:
			case DB::DBUtil::CT_VarUTF16Char:
			case DB::DBUtil::CT_VarUTF32Char:
				obj->SetItemStr(CSTRP(sbuff, sptr), ops = this->GetNewStr(i));
				OPTSTR_DEL(ops);
				break;
			case DB::DBUtil::CT_DateTimeTZ:
			case DB::DBUtil::CT_DateTime:
			case DB::DBUtil::CT_Date:
				obj->SetItemTS(CSTRP(sbuff, sptr), this->GetTimestamp(i));
				break;
			case DB::DBUtil::CT_Double:
			case DB::DBUtil::CT_Decimal:
				obj->SetItemF64(CSTRP(sbuff, sptr), this->GetDblOrNAN(i));
				break;
			case DB::DBUtil::CT_Float:
				obj->SetItemF32(CSTRP(sbuff, sptr), (Single)this->GetDblOrNAN(i));
				break;
			case DB::DBUtil::CT_Bool:
				obj->SetItemBool(CSTRP(sbuff, sptr), this->GetBool(i));
				break;
			case DB::DBUtil::CT_Byte:
				obj->SetItemU8(CSTRP(sbuff, sptr), (UInt8)this->GetInt32(i));
				break;
			case DB::DBUtil::CT_Int16:
				obj->SetItemI16(CSTRP(sbuff, sptr), (Int16)this->GetInt32(i));
				break;
			case DB::DBUtil::CT_UInt16:
				obj->SetItemU16(CSTRP(sbuff, sptr), (UInt16)this->GetInt32(i));
				break;
			case DB::DBUtil::CT_Int32:
				obj->SetItemI32(CSTRP(sbuff, sptr), this->GetInt32(i));
				break;
			case DB::DBUtil::CT_UInt32:
				obj->SetItemU32(CSTRP(sbuff, sptr), (UInt32)this->GetInt32(i));
				break;
			case DB::DBUtil::CT_Int64:
				obj->SetItemI64(CSTRP(sbuff, sptr), this->GetInt64(i));
				break;
			case DB::DBUtil::CT_UInt64:
				obj->SetItemU64(CSTRP(sbuff, sptr), (UInt64)this->GetInt64(i));
				break;
			case DB::DBUtil::CT_Binary:
				size = this->GetBinarySize(i);
				binBuff = MemAllocArr(UInt8, size);
				this->GetBinary(i, binBuff);
				obj->SetItemByteArray(CSTRP(sbuff, sptr), UnsafeArray<const UInt8>(binBuff), size);
				MemFreeArr(binBuff);
				break;
			case DB::DBUtil::CT_Vector:
				obj->SetItemVectorDirect(CSTRP(sbuff, sptr), this->GetVector(i));
				break;
			case DB::DBUtil::CT_UUID:
				{
					Data::UUID uuid;
					this->GetUUID(i, uuid);
					obj->SetItemUUID(CSTRP(sbuff, sptr), &uuid);
				}
				break;
			case DB::DBUtil::CT_Unknown:
			default:
				break;
			}
		}
		i++;
	}
	return obj;
}

NN<Data::Class> DB::DBReader::CreateClass()
{
	UTF8Char sbuff[256];
	UIntOS i;
	UIntOS j;
	UIntOS size;
	DB::DBClassBuilder builder;
	i = 0;
	j = this->ColCount();
	while (i < j)
	{
		this->GetName(i, sbuff);
		builder.AddItem(sbuff, this->GetColType(i, size), false);
		i++;
	}
	return builder.GetResultClass();
}