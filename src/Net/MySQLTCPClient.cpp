#include "Stdafx.h"
#include "Crypto/Cert/X509PubKey.h"
#include "Core/ByteTool_C.h"
#include "Data/ArrayListObj.hpp"
#include "Data/DateTime.h"
#include "DB/ColDef.h"
#include "DB/DBUtil.h"
#include "IO/OS.h"
#include "Math/WKBReader.h"
#include "Net/MySQLTCPClient.h"
#include "Net/MySQLUtil.h"
#include "Net/SocketUtil.h"
#include "Parser/FileParser/X509Parser.h"
#include "Sync/MutexUsage.h"
#include "Sync/SimpleThread.h"
#include "Sync/ThreadUtil.h"
#include "Text/MyString.h"
#include "Text/MyStringFloat.h"
#include "Text/MyStringW.h"

#define CLIVERSION "1.0.0"
#define INITBUFFSIZE 65536
#define ROWBUFFCNT 4

#include <stdio.h>
//#define VERBOSE
#if defined(VERBOSE)
#include "Text/StringBuilderUTF8.h"
#include <stdio.h>

#ifdef __WIN32
#include <windows.h>
#define printf(...) { Char dbgbuff[8192]; sprintf(dbgbuff, __VA_ARGS__ ); OutputDebugStringA(dbgbuff);}
#endif

#endif

namespace Net
{
	class MySQLTCPReader : public DB::DBReader
	{
	private:
		typedef struct
		{
			NN<Text::String> name;
			Optional<Text::String> defValues;
			UInt32 colLen;
			UInt16 charSet;
			UInt16 flags;
			Net::MySQLUtil::MySQLType colType;
			DB::DBUtil::ColType dbColType;
			UInt8 decimals;
		} ColumnDef;

		Data::ArrayListNN<ColumnDef> cols;
		UIntOS colCount;
		IntOS rowChanged;
		UnsafeArrayOpt<Optional<Text::String>> currRow;
		UnsafeArrayOpt<Optional<Text::String>> nextRow;
		Bool nextRowReady;
		Sync::Event rowEvt;
		Sync::Event nextRowEvt;
		Sync::MutexUsage mutUsage;
		Int8 tzQhr;
	public:
		MySQLTCPReader(NN<Sync::Mutex> mut, Int8 tzQhr)
		{
			this->mutUsage.ReplaceMutex(mut);
			this->rowChanged = -1;
			this->currRow = nullptr;
			this->nextRow = nullptr;
			this->tzQhr = tzQhr;
			this->colCount = 0;
			this->nextRowReady = false;
		}

		virtual ~MySQLTCPReader()
		{
			NN<ColumnDef> col;
			while (this->ReadNext())
			{

			}
			UIntOS i = this->cols.GetCount();
			while (i-- > 0)
			{
				col = this->cols.GetItemNoCheck(i);
				col->name->Release();
				OPTSTR_DEL(col->defValues);
				MemFreeNN(col); 
			}
		}

		virtual Text::CStringNN GetClassName() const
		{
			return CSTR("MySQLTCPReader");
		}

		virtual Bool ReadNext()
		{
			UnsafeArray<Optional<Text::String>> row;
			UIntOS i;
			if (this->currRow.SetTo(row))
			{
				i = this->colCount;
				while (i-- > 0)
				{
					OPTSTR_DEL(row[i]);
				}
				MemFreeArr(row);
				this->currRow = nullptr;
			}
			while (!this->nextRowReady)
			{
				this->rowEvt.Wait(1000);
			}
			if (this->nextRow.NotNull())
			{
				this->currRow = this->nextRow;
				this->nextRowReady = false;
				this->nextRowEvt.Set();
				return true;
			}
			else
			{
				return false;
			}
		}

		virtual UIntOS ColCount()
		{
			return this->colCount;
		}

		virtual IntOS GetRowChanged()
		{
			return this->rowChanged;
		}

		virtual Int32 GetInt32(UIntOS colIndex)
		{
			UnsafeArray<Optional<Text::String>> row;
			NN<Text::String> s;
			if (!this->currRow.SetTo(row))
			{
				return 0;
			}
			if (colIndex >= this->colCount)
			{
				return 0;
			}
			if (!row[colIndex].SetTo(s))
			{
				return 0;
			}
			return Text::StrToInt32(s->v);
		}

		virtual Int64 GetInt64(UIntOS colIndex)
		{
			UnsafeArray<Optional<Text::String>> row;
			if (!this->currRow.SetTo(row))
			{
				return 0;
			}
			if (colIndex >= this->colCount)
			{
				return 0;
			}
			NN<Text::String> s;
			if (!row[colIndex].SetTo(s))
			{
				return 0;
			}
			return Text::StrToInt64(s->v);
		}

		virtual UnsafeArrayOpt<WChar> GetStr(UIntOS colIndex, UnsafeArray<WChar> buff)
		{
			UnsafeArray<Optional<Text::String>> row;
			if (!this->currRow.SetTo(row))
			{
				return nullptr;
			}
			if (colIndex >= this->colCount)
			{
				return nullptr;
			}
			NN<Text::String> s;
			if (!row[colIndex].SetTo(s))
			{
				return nullptr;
			}
			return Text::StrUTF8_WChar(buff, s->v, 0);
		}

		virtual Bool GetStr(UIntOS colIndex, NN<Text::StringBuilderUTF8> sb)
		{
			UnsafeArray<Optional<Text::String>> row;
			if (!this->currRow.SetTo(row))
			{
				return false;
			}
			if (colIndex >= this->colCount)
			{
				return false;
			}
			NN<Text::String> s;
			if (!row[colIndex].SetTo(s))
			{
				return false;
			}
			sb->Append(s);
			return true;
		}

		virtual Optional<Text::String> GetNewStr(UIntOS colIndex)
		{
			UnsafeArray<Optional<Text::String>> row;
			if (!this->currRow.SetTo(row))
			{
				return nullptr;
			}
			if (colIndex >= this->colCount)
			{
				return nullptr;
			}
			NN<Text::String> s;
			if (!row[colIndex].SetTo(s))
			{
				return nullptr;
			}
			return s->Clone();
		}

		virtual UnsafeArrayOpt<UTF8Char> GetStr(UIntOS colIndex, UnsafeArray<UTF8Char> buff, UIntOS buffSize)
		{
			UnsafeArray<Optional<Text::String>> row;
			if (!this->currRow.SetTo(row))
			{
				return nullptr;
			}
			if (colIndex >= this->colCount)
			{
				return nullptr;
			}
			NN<Text::String> s;
			if (!row[colIndex].SetTo(s))
			{
				return nullptr;
			}
			return s->ConcatToS(buff, buffSize);
		}

		virtual Data::Timestamp GetTimestamp(UIntOS colIndex)
		{
			UnsafeArray<Optional<Text::String>> row;
			if (!this->currRow.SetTo(row))
			{
				return Data::Timestamp(nullptr);
			}
			if (colIndex >= this->colCount)
			{
				return Data::Timestamp(nullptr);
			}
			NN<Text::String> s;
			if (!row[colIndex].SetTo(s))
			{
				return Data::Timestamp(nullptr);
			}
			return Data::Timestamp(s->ToCString(), 0).ConvertTimeZoneQHR(this->tzQhr);
		}

		virtual Double GetDblOrNAN(UIntOS colIndex)
		{
			UnsafeArray<Optional<Text::String>> row;
			if (!this->currRow.SetTo(row))
			{
				return NAN;
			}
			if (colIndex >= this->colCount)
			{
				return NAN;
			}
			NN<Text::String> s;
			if (!row[colIndex].SetTo(s))
			{
				return NAN;
			}
			return Text::StrToDoubleOrNAN(s->v);
		}

		virtual Bool GetBool(UIntOS colIndex)
		{
			UnsafeArray<Optional<Text::String>> row;
			if (!this->currRow.SetTo(row))
			{
				return false;
			}
			if (colIndex >= this->colCount)
			{
				return false;
			}
			NN<Text::String> s;
			if (!row[colIndex].SetTo(s))
			{
				return false;
			}
			return Text::StrToInt32(s->v) != 0;
		}

		virtual UIntOS GetBinarySize(UIntOS colIndex)
		{
			/////////////////////////////
			return 0;
		}

		virtual UIntOS GetBinary(UIntOS UIntOS, UnsafeArray<UInt8> buff)
		{
			/////////////////////////////
			return 0;
		}

		virtual Optional<Math::Geometry::Vector2D> GetVector(UIntOS colIndex)
		{
			/////////////////////////////
			return nullptr;
		}

		virtual Bool GetUUID(UIntOS colIndex, NN<Data::UUID> uuid)
		{
			/////////////////////////////
			return false;
		}

		virtual Bool IsNull(UIntOS colIndex)
		{
			UnsafeArray<Optional<Text::String>> row;
			if (!this->currRow.SetTo(row))
			{
				return true;
			}
			if (colIndex >= this->colCount)
			{
				return true;
			}
			return row[colIndex].IsNull();
		}

		virtual UnsafeArrayOpt<UTF8Char> GetName(UIntOS colIndex, UnsafeArray<UTF8Char> buff)
		{
			NN<ColumnDef> col;
			if (this->cols.GetItem(colIndex).SetTo(col))
			{
				return col->name->ConcatTo(buff);
			}
			return nullptr;
		}

		virtual DB::DBUtil::ColType GetColType(UIntOS colIndex, OptOut<UIntOS> colSize)
		{
			NN<ColumnDef> col;
			if (this->cols.GetItem(colIndex).SetTo(col))
			{
				colSize.Set(col->colLen);
				return col->dbColType;
			}
			return DB::DBUtil::CT_Unknown;
		}

		virtual Bool GetColDef(UIntOS colIndex, NN<DB::ColDef> colDef)
		{
			NN<ColumnDef> col;
			if (this->cols.GetItem(colIndex).SetTo(col))
			{
				colDef->SetColName(col->name);
				colDef->SetColDP(col->decimals);
				colDef->SetColSize(col->colLen);
				colDef->SetColType(Net::MySQLUtil::MySQLType2ColType(col->colType));
				return true;
			}
			return false;
		}

		void SetRowChanged(Int64 val)
		{
			this->rowChanged = (IntOS)val;
			this->nextRowReady = true;
		}

		void AddColumnDef41(UnsafeArray<const UInt8> colDef, UIntOS buffSize)
		{
			UInt64 v;
			NN<ColumnDef> col = MemAllocNN(ColumnDef);
			UnsafeArray<const UInt8> colEnd = colDef + buffSize;
			colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //catalog
			colDef += (UIntOS)v;
			colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //schema
			colDef += (UIntOS)v;
			colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //table
			colDef += (UIntOS)v;
			colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //org_table
			colDef += (UIntOS)v;
			colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //name
			col->name = Text::String::New(colDef, (UIntOS)v);
			colDef += (UIntOS)v;
			colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //org_name
			colDef += (UIntOS)v;
			if (colDef[0] != 12)
			{
				col->name->Release();
				MemFreeNN(col);
				return;
			}
			colDef += 1;
			col->charSet = ReadLUInt16(&colDef[0]);
			col->colLen = ReadLUInt32(&colDef[2]);
			col->colType = (Net::MySQLUtil::MySQLType)colDef[6];
			col->dbColType = Net::MySQLUtil::MySQLType2ColType(col->colType);
			col->flags = ReadLUInt16(&colDef[7]);
			col->decimals = colDef[9];
			colDef += 12;
			col->defValues = nullptr;
			if (colDef < colEnd)
			{
				colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //catalog
				if ((colDef + (UIntOS)v) <= colEnd)
				{
					col->defValues = Text::String::New(colDef, (UIntOS)v).Ptr();
				}
			}
			this->cols.Add(col);
			this->colCount++;
		}

		void AddRowData(UnsafeArray<const UInt8> rowData, UIntOS dataSize)
		{
			UnsafeArray<Optional<Text::String>> row = MemAllocArr(Optional<Text::String>, this->colCount);
			UIntOS i = 0;
			UIntOS j = this->colCount;
			UInt64 v;
			while (i < j)
			{
				if (rowData[0] == 0xfb)
				{
					row[i] = nullptr;
					rowData++;
				}
				else
				{
					rowData = Net::MySQLUtil::ReadLenencInt(rowData, v);
					row[i] = Text::String::New(rowData, (UIntOS)v);
					rowData += (UIntOS)v;
				}
				i++;
			}
			while (this->nextRowReady)
			{
				this->nextRowEvt.Wait(1000);
			}
			this->nextRow = row;
			this->nextRowReady = true;
			this->rowEvt.Set();
		}

		void EndData()
		{
			if (this->nextRow.IsNull() && this->nextRowReady)
			{
				return;
			}
			while (this->nextRowReady)
			{
				this->nextRowEvt.Wait(1000);
			}
			this->nextRow = nullptr;
			this->nextRowReady = true;
			this->rowEvt.Set();
		}
	};


	class MySQLTCPBinaryReader : public DB::DBReader
	{
	private:
		typedef struct
		{
			NN<Text::String> name;
			Optional<Text::String> defValues;
			UInt32 colLen;
			UInt16 charSet;
			UInt16 flags;
			Net::MySQLUtil::MySQLType colType;
			DB::DBUtil::ColType dbColType;
			UInt8 decimals;
		} ColumnDef;

		typedef struct
		{
			UIntOS len;
			UIntOS ofst;
			Bool isNull;
		} RowColumn;

		typedef struct
		{
			UnsafeArray<UInt8> rowBuff;
			UIntOS rowBuffCapacity;
			UnsafeArray<RowColumn> cols;
			UIntOS rowNum;
		} RowData;	

		Data::ArrayListNN<ColumnDef> cols;
		UnsafeArrayOpt<Net::MySQLUtil::MySQLType> colTypes;
		UIntOS colCount;
		IntOS rowChanged;
		Optional<RowData> currRow;
		Optional<RowData> nextRow[ROWBUFFCNT];
		Bool nextRowReady[ROWBUFFCNT];
		Optional<RowData> preparingRow;
		Sync::Event rowEvt;
		Sync::Event nextRowEvt;
		Sync::MutexUsage mutUsage;
		UIntOS rowNum;
		UInt32 stmtId;
		Int8 tzQhr;
	public:
		MySQLTCPBinaryReader(NN<Sync::Mutex> mut, Int8 tzQhr)
		{
			this->mutUsage.ReplaceMutex(mut);
			this->colTypes = nullptr;
			this->rowChanged = -1;
			this->currRow = nullptr;
			this->rowNum = 0;
			this->tzQhr = tzQhr;
			UIntOS i = ROWBUFFCNT;
			while (i-- > 0)
			{
				this->nextRow[i] = nullptr;
				this->nextRowReady[i] = false;
			}
			this->preparingRow = nullptr;
			this->colCount = 0;
			this->stmtId = 0;
		}

		virtual ~MySQLTCPBinaryReader()
		{
			NN<ColumnDef> col;
			NN<RowData> row;
			this->WaitForDataEnd();
			UIntOS i = this->cols.GetCount();
			while (i-- > 0)
			{
				col = this->cols.GetItemNoCheck(i);
				col->name->Release();
				OPTSTR_DEL(col->defValues);
				MemFreeNN(col); 
			}
			i = ROWBUFFCNT;
			while (i-- > 0)
			{
				if (this->nextRow[i].SetTo(row))
				{
					MemFreeArr(row->cols);
					MemFreeArr(row->rowBuff);
					MemFreeNN(row);
					this->nextRow[i] = nullptr;
				}
			}
			if (this->currRow.SetTo(row))
			{
				MemFreeArr(row->cols);
				MemFreeArr(row->rowBuff);
				MemFreeNN(row);
				this->currRow = nullptr;
			}
			if (this->preparingRow.SetTo(row))
			{
				MemFreeArr(row->cols);
				MemFreeArr(row->rowBuff);
				MemFreeNN(row);
				this->preparingRow = nullptr;
			}
			UnsafeArray<Net::MySQLUtil::MySQLType> colTypes;
			if (this->colTypes.SetTo(colTypes))
			{
				MemFreeArr(colTypes);
				this->colTypes = nullptr;
			}
		}

		void WaitForDataEnd()
		{
			while (this->ReadNext())
			{

			}
		}

		virtual Text::CStringNN GetClassName() const
		{
			return CSTR("MySQLTCPBinaryReader");
		}

		virtual Bool ReadNext()
		{
			NN<RowData> row;
			UIntOS rowIndex = INVALID_INDEX;
			UIntOS i;
			UIntOS minRowNum = INVALID_INDEX;
			while (true)
			{
				i = ROWBUFFCNT;
				while (i-- > 0)
				{
					if (this->nextRowReady[i])
					{
						if (!this->nextRow[i].SetTo(row))
						{
							rowIndex = i;
							break;
						}
						else if (row->rowNum < minRowNum)
						{
							rowIndex = i;
							minRowNum = row->rowNum;
						}
					}
				}
				if (rowIndex != INVALID_INDEX)
				{
					break;
				}
				this->rowEvt.Wait(1000);
			}
			if (this->nextRow[rowIndex].SetTo(row))
			{
				Optional<RowData> optRow = this->currRow;
				this->currRow = row;
				this->nextRow[rowIndex] = optRow;
				this->nextRowReady[rowIndex] = false;
				this->nextRowEvt.Set();
				return true;
			}
			else
			{
				return false;
			}
		}

		virtual UIntOS ColCount()
		{
			return this->colCount;
		}

		virtual IntOS GetRowChanged()
		{
			return this->rowChanged;
		}

		virtual Int32 GetInt32(UIntOS colIndex)
		{
			Data::VariItem item;
			if (!this->GetVariItem(colIndex, item))
			{
				return 0;
			}
			return item.GetAsI32();
		}

		virtual Int64 GetInt64(UIntOS colIndex)
		{
			Data::VariItem item;
			if (!this->GetVariItem(colIndex, item))
			{
				return 0;
			}
			return item.GetAsI64();
		}

		virtual UnsafeArrayOpt<WChar> GetStr(UIntOS colIndex, UnsafeArray<WChar> buff)
		{
			Data::VariItem item;
			if (!this->GetVariItem(colIndex, item))
			{
				return nullptr;
			}
			Data::VariItem::ItemType itemType = item.GetItemType();
			if (itemType == Data::VariItem::ItemType::Null)
			{
				return nullptr;
			}
			Text::StringBuilderUTF8 sb;
			item.GetAsString(sb);
			return Text::StrUTF8_WChar(buff, sb.ToString(), 0);
		}

		virtual Bool GetStr(UIntOS colIndex, NN<Text::StringBuilderUTF8> sb)
		{
			Data::VariItem item;
			if (!this->GetVariItem(colIndex, item))
			{
				return false;
			}
			Data::VariItem::ItemType itemType = item.GetItemType();
			if (itemType == Data::VariItem::ItemType::Null)
			{
				return false;
			}
			item.GetAsString(sb);
			return true;
		}

		virtual Optional<Text::String> GetNewStr(UIntOS colIndex)
		{
			Data::VariItem item;
			if (!this->GetVariItem(colIndex, item))
			{
				return nullptr;
			}
			Data::VariItem::ItemType itemType = item.GetItemType();
			if (itemType == Data::VariItem::ItemType::Str)
			{
				return item.GetItemValue().str->Clone();
			}
			else if (itemType == Data::VariItem::ItemType::Null)
			{
				return nullptr;
			}
			else
			{
				Text::StringBuilderUTF8 sb;
				item.GetAsString(sb);
				return Text::String::New(sb.ToString(), sb.GetLength());
			}
		}

		virtual UnsafeArrayOpt<UTF8Char> GetStr(UIntOS colIndex, UnsafeArray<UTF8Char> buff, UIntOS buffSize)
		{
			Data::VariItem item;
			if (!this->GetVariItem(colIndex, item))
			{
				return nullptr;
			}
			if (item.GetItemType() == Data::VariItem::ItemType::Null)
			{
				return nullptr;
			}
			return item.GetAsStringS(buff, buffSize);
		}

		virtual Data::Timestamp GetTimestamp(UIntOS colIndex)
		{
			NN<RowData> row;
			UnsafeArray<MySQLUtil::MySQLType> colTypes;
			if (!this->currRow.SetTo(row) || !this->colTypes.SetTo(colTypes))
			{
				return Data::Timestamp(nullptr);
			}
			if (colIndex >= this->colCount)
			{
				return Data::Timestamp(nullptr);
			}
			RowColumn *col = &row->cols[colIndex];
			if (col->isNull)
			{
				return Data::Timestamp(nullptr);
			}
			if (colTypes[colIndex] == Net::MySQLUtil::MYSQL_TYPE_DATE ||
				colTypes[colIndex] == Net::MySQLUtil::MYSQL_TYPE_DATETIME ||
				colTypes[colIndex] == Net::MySQLUtil::MYSQL_TYPE_TIMESTAMP)
			{
				Data::DateTimeUtil::TimeValue tval;
				UInt32 microsec;
				switch (col->len)
				{
				case 0:
					return Data::Timestamp(nullptr);
				case 4:
					tval.year = ReadLUInt16(&row->rowBuff[col->ofst]);
					tval.month = row->rowBuff[col->ofst + 2];
					tval.day = row->rowBuff[col->ofst + 3];
					tval.hour = 0;
					tval.minute = 0;
					tval.second = 0;
					return Data::Timestamp(Data::TimeInstant(Data::DateTimeUtil::TimeValue2Secs(tval, 0), 0), this->tzQhr);
				case 7:
					tval.year = ReadLUInt16(&row->rowBuff[col->ofst]);
					tval.month = row->rowBuff[col->ofst + 2];
					tval.day = row->rowBuff[col->ofst + 3];
					tval.hour = row->rowBuff[col->ofst + 4];
					tval.minute = row->rowBuff[col->ofst + 5];
					tval.second = row->rowBuff[col->ofst + 6];
					return Data::Timestamp(Data::TimeInstant(Data::DateTimeUtil::TimeValue2Secs(tval, 0), 0), this->tzQhr);
				case 11:
					tval.year = ReadLUInt16(&row->rowBuff[col->ofst]);
					tval.month = row->rowBuff[col->ofst + 2];
					tval.day = row->rowBuff[col->ofst + 3];
					tval.hour = row->rowBuff[col->ofst + 4];
					tval.minute = row->rowBuff[col->ofst + 5];
					tval.second = row->rowBuff[col->ofst + 6];
					microsec = ReadLUInt32(&row->rowBuff[col->ofst + 7]);
					return Data::Timestamp(Data::TimeInstant(Data::DateTimeUtil::TimeValue2Secs(tval, 0), microsec * 1000), this->tzQhr);
				default:
					//////////////////////////////////////
					printf("Unknown binary date format\r\n");
				return Data::Timestamp(nullptr);
				}
			}
			else
			{
				return Data::Timestamp(nullptr);
			}
		}

		virtual Double GetDblOrNAN(UIntOS colIndex)
		{
			Data::VariItem item;
			if (!this->GetVariItem(colIndex, item))
			{
				return NAN;
			}
			return item.GetAsF64();
		}

		virtual Bool GetBool(UIntOS colIndex)
		{
			Data::VariItem item;
			if (!this->GetVariItem(colIndex, item))
			{
				return false;
			}
			return item.GetAsBool();
		}

		virtual UIntOS GetBinarySize(UIntOS colIndex)
		{
			NN<RowData> row;
			if (!this->currRow.SetTo(row))
			{
				return 0;
			}
			if (colIndex >= this->colCount)
			{
				return 0;
			}
			return row->cols[colIndex].len;
		}

		virtual UIntOS GetBinary(UIntOS colIndex, UnsafeArray<UInt8> buff)
		{
			NN<RowData> row;
			if (!this->currRow.SetTo(row))
			{
				return 0;
			}
			if (colIndex >= this->colCount)
			{
				return 0;
			}
			UIntOS len = row->cols[colIndex].len;
			MemCopyNO(buff.Ptr(), &row->rowBuff[row->cols[colIndex].ofst], len);
			return len;
		}

		virtual Optional<Math::Geometry::Vector2D> GetVector(UIntOS colIndex)
		{
			Data::VariItem item;
			if (!this->GetVariItem(colIndex, item))
			{
				return nullptr;
			}
			return item.GetAndRemoveVector();
		}

		virtual Bool GetUUID(UIntOS colIndex, NN<Data::UUID> uuid)
		{
			Data::VariItem item;
			if (!this->GetVariItem(colIndex, item))
			{
				return false;
			}
			NN<Data::UUID> itemUUID;
			if (!item.GetAndRemoveUUID().SetTo(itemUUID))
			{
				return false;
			}
			uuid->SetValue(itemUUID);
			itemUUID.Delete();
			return true;
		}

		virtual Bool GetVariItem(UIntOS colIndex, NN<Data::VariItem> item)
		{
			NN<RowData> row;
			UnsafeArray<MySQLUtil::MySQLType> colTypes;
			if (!this->currRow.SetTo(row) || !this->colTypes.SetTo(colTypes) || colIndex >= this->colCount)
			{
				return false;
			}
			RowColumn *col = &row->cols[colIndex];
			if (col->isNull)
			{
				item->SetNull();
				return true;
			}
			switch (colTypes[colIndex])
			{
			case Net::MySQLUtil::MYSQL_TYPE_STRING:
			case Net::MySQLUtil::MYSQL_TYPE_VARCHAR:
			case Net::MySQLUtil::MYSQL_TYPE_VAR_STRING:
			case Net::MySQLUtil::MYSQL_TYPE_LONG_BLOB:
			case Net::MySQLUtil::MYSQL_TYPE_MEDIUM_BLOB:
			case Net::MySQLUtil::MYSQL_TYPE_BLOB:
			case Net::MySQLUtil::MYSQL_TYPE_TINY_BLOB:
				item->SetStr(UnsafeArray<const UTF8Char>(&row->rowBuff[col->ofst]), col->len);
				return true;

			case Net::MySQLUtil::MYSQL_TYPE_LONGLONG:
				item->SetI64(ReadLInt64(&row->rowBuff[col->ofst]));
				return true;

			case Net::MySQLUtil::MYSQL_TYPE_LONG:
			case Net::MySQLUtil::MYSQL_TYPE_INT24:
				item->SetI32(ReadLInt32(&row->rowBuff[col->ofst]));
				return true;

			case Net::MySQLUtil::MYSQL_TYPE_SHORT:
			case Net::MySQLUtil::MYSQL_TYPE_YEAR:
				item->SetI16(ReadLInt16(&row->rowBuff[col->ofst]));
				return true;

			case Net::MySQLUtil::MYSQL_TYPE_TINY:
				item->SetI8((Int8)row->rowBuff[col->ofst]);
				return true;

			case Net::MySQLUtil::MYSQL_TYPE_DOUBLE:
				item->SetF64(ReadLDouble(&row->rowBuff[col->ofst]));
				return true;

			case Net::MySQLUtil::MYSQL_TYPE_FLOAT:
				item->SetF32(ReadLFloat(&row->rowBuff[col->ofst]));
				return true;

			case Net::MySQLUtil::MYSQL_TYPE_DATE:
			case Net::MySQLUtil::MYSQL_TYPE_DATETIME:
			case Net::MySQLUtil::MYSQL_TYPE_TIMESTAMP:
			{
				switch (col->len)
				{
				case 0:

					item->SetDate(Data::Timestamp(nullptr));
					return true;
				case 4:
					{
						Data::DateTimeUtil::TimeValue tval;
						tval.year = ReadLUInt16(&row->rowBuff[col->ofst]);
						tval.month = row->rowBuff[col->ofst + 2];
						tval.day = row->rowBuff[col->ofst + 3];
						tval.hour = 0;
						tval.minute = 0;
						tval.second = 0;
						item->SetDate(Data::Timestamp::FromTimeValue(tval, 0, 0));
					}
					return true;
				case 7:
					{
						Data::DateTimeUtil::TimeValue tval;
						tval.year = ReadLUInt16(&row->rowBuff[col->ofst]);
						tval.month = row->rowBuff[col->ofst + 2];
						tval.day = row->rowBuff[col->ofst + 3];
						tval.hour = row->rowBuff[col->ofst + 4];
						tval.minute = row->rowBuff[col->ofst + 5];
						tval.second = row->rowBuff[col->ofst + 6];
						item->SetDate(Data::Timestamp::FromTimeValue(tval, 0, 0));
					}
					return true;
				case 11:
					{
						UInt32 us;
						Data::DateTimeUtil::TimeValue tval;
						tval.year = ReadLUInt16(&row->rowBuff[col->ofst]);
						tval.month = row->rowBuff[col->ofst + 2];
						tval.day = row->rowBuff[col->ofst + 3];
						tval.hour = row->rowBuff[col->ofst + 4];
						tval.minute = row->rowBuff[col->ofst + 5];
						tval.second = row->rowBuff[col->ofst + 6];
						us = ReadLUInt32(&row->rowBuff[col->ofst + 7]);
						item->SetDate(Data::Timestamp::FromTimeValue(tval, us * 1000, 0));
					}
					return true;
				default:
					//////////////////////////////////////
					printf("Unknown binary date format\r\n");
					item->SetNull();
					return true;
				}
			}
			case Net::MySQLUtil::MYSQL_TYPE_TIME:
			{
				Double v;
				switch (col->len)
				{
				case 0:
					item->SetF64(0);
					return true;
				case 8:
					v = ReadLUInt32(&row->rowBuff[col->ofst + 1]) * 86400 + (UInt32)row->rowBuff[col->ofst + 5] * 3600 + (UInt32)row->rowBuff[col->ofst + 6] * 60 + row->rowBuff[col->ofst + 7];
					if (row->rowBuff[col->ofst])
					{
						item->SetF64(-v);
					}
					else
					{
						item->SetF64(v);
					}
					return true;
				case 12:
					v = ReadLUInt32(&row->rowBuff[col->ofst + 1]) * 86400 + (UInt32)row->rowBuff[col->ofst + 5] * 3600 + (UInt32)row->rowBuff[col->ofst + 6] * 60 + row->rowBuff[col->ofst + 7] + (ReadLUInt32(&row->rowBuff[col->ofst + 1]) / 1000000);
					if (row->rowBuff[col->ofst])
					{
						item->SetF64(-v);
					}
					else
					{
						item->SetF64(v);
					}
					return true;
				default:
					//////////////////////////////////////
					printf("Unknown binary time format\r\n");
					item->SetNull();
					return true;
				}
			}

			case Net::MySQLUtil::MYSQL_TYPE_NEWDATE:
			case Net::MySQLUtil::MYSQL_TYPE_TIMESTAMP2:
			case Net::MySQLUtil::MYSQL_TYPE_DATETIME2:
			case Net::MySQLUtil::MYSQL_TYPE_TIME2:
				//////////////////////////////////////
				printf("Unknown binary date2 format\r\n");
				item->SetNull();
				return true;

			case Net::MySQLUtil::MYSQL_TYPE_NULL:
				item->SetNull();
				return true;

			case Net::MySQLUtil::MYSQL_TYPE_GEOMETRY:
				if (col->len > 4)
				{
					Math::WKBReader wkb(ReadLUInt32(&row->rowBuff[col->ofst]));
					NN<Math::Geometry::Vector2D> vec;
					if (wkb.ParseWKB(&row->rowBuff[col->ofst + 4], col->len - 4, 0).SetTo(vec))
					{
						item->SetVectorDirect(vec);
						return true;
					}
					else
					{
						printf("Unknown binary geometry format\r\n");
						item->SetNull();
						return true;
					}
				}
				else
				{
					printf("Unknown binary geometry format\r\n");
					item->SetNull();
					return true;
				}
			case Net::MySQLUtil::MYSQL_TYPE_NEWDECIMAL:
				item->SetStrCopy(&row->rowBuff[col->ofst], col->len);
				return true;
			case Net::MySQLUtil::MYSQL_TYPE_ENUM:
			case Net::MySQLUtil::MYSQL_TYPE_SET:
			case Net::MySQLUtil::MYSQL_TYPE_BIT:
			case Net::MySQLUtil::MYSQL_TYPE_DECIMAL:
			default:
				////////////////////////////////////
				{
					Text::StringBuilderUTF8 sb;
					sb.AppendHexBuff(&row->rowBuff[col->ofst], col->len, ' ', Text::LineBreakType::None);
					printf("Unknown binary other format %d: %s\r\n", colTypes[colIndex], sb.ToPtr());
				}
				item->SetNull();
				return true;
			}
		}

		virtual Bool IsNull(UIntOS colIndex)
		{
			NN<RowData> row;
			if (!this->currRow.SetTo(row))
			{
				return true;
			}
			if (colIndex >= this->colCount)
			{
				return true;
			}
			return row->cols[colIndex].isNull;
		}

		virtual UnsafeArrayOpt<UTF8Char> GetName(UIntOS colIndex, UnsafeArray<UTF8Char> buff)
		{
			NN<ColumnDef> col;
			if (this->cols.GetItem(colIndex).SetTo(col))
			{
				return Text::StrConcat(buff, col->name->v);
			}
			return nullptr;
		}

		virtual DB::DBUtil::ColType GetColType(UIntOS colIndex, OptOut<UIntOS> colSize)
		{
			NN<ColumnDef> col;
			if (this->cols.GetItem(colIndex).SetTo(col))
			{
				colSize.Set(col->colLen);
				return col->dbColType;
			}
			return DB::DBUtil::CT_Unknown;
		}

		virtual Bool GetColDef(UIntOS colIndex, NN<DB::ColDef> colDef)
		{
			NN<ColumnDef> col;
			if (this->cols.GetItem(colIndex).SetTo(col))
			{
				colDef->SetColName(col->name);
				colDef->SetColDP(col->decimals);
				colDef->SetColSize(col->colLen);
				colDef->SetColType(Net::MySQLUtil::MySQLType2ColType(col->colType));
				return true;
			}
			return false;
		}

		void SetRowChanged(Int64 val)
		{
			this->rowChanged = (IntOS)val;
			this->nextRowReady[0] = true;
		}

		Bool IsDataEnd()
		{
			return this->nextRow[0].IsNull() && this->nextRowReady[0];
		}

		void AddColumnDef41(UnsafeArray<const UInt8> colDef, UIntOS buffSize)
		{
			UInt64 v;
			NN<ColumnDef> col = MemAllocNN(ColumnDef);
			UnsafeArray<const UInt8> colEnd = colDef + buffSize;
			colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //catalog
			colDef += (UIntOS)v;
			colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //schema
			colDef += (UIntOS)v;
			colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //table
			colDef += (UIntOS)v;
			colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //org_table
			colDef += (UIntOS)v;
			colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //name
			col->name = Text::String::New(colDef, (UIntOS)v);
			colDef += (UIntOS)v;
			colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //org_name
			colDef += (UIntOS)v;
			if (colDef[0] != 12)
			{
				col->name->Release();
				MemFreeNN(col);
				return;
			}
			colDef += 1;
			col->charSet = ReadLUInt16(&colDef[0]);
			col->colLen = ReadLUInt32(&colDef[2]);
			col->colType = (Net::MySQLUtil::MySQLType)colDef[6];
			col->dbColType = Net::MySQLUtil::MySQLType2ColType(col->colType);
			col->flags = ReadLUInt16(&colDef[7]);
			col->decimals = colDef[9];
			colDef += 12;
			col->defValues = nullptr;
			if (colDef < colEnd)
			{
				colDef = Net::MySQLUtil::ReadLenencInt(colDef, v); //catalog
				if ((colDef + (UIntOS)v) <= colEnd)
				{
					col->defValues = Text::String::New(colDef, (UIntOS)v).Ptr();
				}
			}
			this->cols.Add(col);
			this->colCount++;
		}

		void AddRowData(UnsafeArray<const UInt8> rowData, UIntOS dataSize)
		{
			NN<RowData> row;
			UnsafeArray<MySQLUtil::MySQLType> colTypes;
			if (this->IsDataEnd() || !this->colTypes.SetTo(colTypes))
				return;
			if (!this->preparingRow.SetTo(row))
			{
				this->preparingRow = row = MemAllocNN(RowData);
				row->cols = MemAllocArr(RowColumn, this->colCount);
				row->rowBuffCapacity = dataSize * 2;
				row->rowBuff = MemAllocArr(UInt8, dataSize * 2);
			}
			else
			{
				if (row->rowBuffCapacity < dataSize)
				{
					row->rowBuffCapacity = dataSize;
					MemFreeArr(row->rowBuff);
					row->rowBuff = MemAllocArr(UInt8, dataSize);
				}
			}
			MemCopyNO(&row->rowBuff[0], &rowData[0], dataSize);
			row->rowNum = this->rowNum++;
			UIntOS i = 0;
			UIntOS j = this->colCount;
			UInt64 v;
			UIntOS nullOfst = 1;
			UIntOS nullBitOfst = 2;
			UIntOS tableOfst = 1 + ((j + 2 + 7) >> 3);
			RowColumn *col;
			while (i < j)
			{
				col = &row->cols[i];
				if (rowData[nullOfst] & (1 << nullBitOfst))
				{
					col->isNull = true;
					col->ofst = 0;
					col->len = 0;
				}
				else
				{
					col->isNull = false;
					col->ofst = tableOfst;
					switch (colTypes[i])
					{
					case Net::MySQLUtil::MYSQL_TYPE_STRING:
					case Net::MySQLUtil::MYSQL_TYPE_VARCHAR:
					case Net::MySQLUtil::MYSQL_TYPE_VAR_STRING:
					case Net::MySQLUtil::MYSQL_TYPE_ENUM:
					case Net::MySQLUtil::MYSQL_TYPE_SET:
					case Net::MySQLUtil::MYSQL_TYPE_LONG_BLOB:
					case Net::MySQLUtil::MYSQL_TYPE_MEDIUM_BLOB:
					case Net::MySQLUtil::MYSQL_TYPE_BLOB:
					case Net::MySQLUtil::MYSQL_TYPE_TINY_BLOB:
					case Net::MySQLUtil::MYSQL_TYPE_GEOMETRY:
					case Net::MySQLUtil::MYSQL_TYPE_BIT:
					case Net::MySQLUtil::MYSQL_TYPE_DECIMAL:
					case Net::MySQLUtil::MYSQL_TYPE_NEWDECIMAL:
						col->ofst = (UIntOS)(Net::MySQLUtil::ReadLenencInt(&rowData[tableOfst], v) - rowData);
						col->len = (UIntOS)v;
						tableOfst = col->ofst + (UIntOS)v;
						break;

					case Net::MySQLUtil::MYSQL_TYPE_LONGLONG:
						tableOfst += 8;
						col->len = 8;
						break;

					case Net::MySQLUtil::MYSQL_TYPE_LONG:
					case Net::MySQLUtil::MYSQL_TYPE_INT24:
						tableOfst += 4;
						col->len = 4;
						break;

					case Net::MySQLUtil::MYSQL_TYPE_SHORT:
					case Net::MySQLUtil::MYSQL_TYPE_YEAR:
						tableOfst += 2;
						col->len = 2;
						break;

					case Net::MySQLUtil::MYSQL_TYPE_TINY:
						tableOfst += 1;
						col->len = 1;
						break;

					case Net::MySQLUtil::MYSQL_TYPE_DOUBLE:
						tableOfst += 8;
						col->len = 8;
						break;

					case Net::MySQLUtil::MYSQL_TYPE_FLOAT:
						tableOfst += 4;
						col->len = 4;
						break;

					case Net::MySQLUtil::MYSQL_TYPE_DATE:
					case Net::MySQLUtil::MYSQL_TYPE_DATETIME:
					case Net::MySQLUtil::MYSQL_TYPE_TIMESTAMP:
						col->len = rowData[tableOfst];
						tableOfst += (UIntOS)col->len + 1;
						col->ofst += 1;
						break;

					case Net::MySQLUtil::MYSQL_TYPE_TIME:
						col->len = rowData[tableOfst];
						tableOfst += (UIntOS)col->len + 1;
						col->ofst += 1;
						break;

					case Net::MySQLUtil::MYSQL_TYPE_NEWDATE:
					case Net::MySQLUtil::MYSQL_TYPE_TIMESTAMP2:
					case Net::MySQLUtil::MYSQL_TYPE_DATETIME2:
					case Net::MySQLUtil::MYSQL_TYPE_TIME2:
						col->len = rowData[tableOfst];
						tableOfst += (UIntOS)col->len + 1;
						col->ofst += 1;
						break;

					case Net::MySQLUtil::MYSQL_TYPE_NULL:
					default:
						col->len = 0;
						col->isNull = true;
						break;
					}
				}
				if (++nullBitOfst >= 8)
				{
					nullBitOfst -= 8;
					nullOfst++;
				}
				i++;
			}
			while (true)
			{
				i = ROWBUFFCNT;
				while (i-- > 0)
				{
					if (!this->nextRowReady[i])
						break;
				}
				if (i == INVALID_INDEX)
				{
					this->nextRowEvt.Wait(1000);
				}
				else
				{
					break;
				}
			}
			Optional<RowData> optRow;
			optRow = this->nextRow[i];
			this->nextRow[i] = this->preparingRow;
			this->preparingRow = optRow;
			this->nextRowReady[i] = true;
			this->rowEvt.Set();
		}

		void EndCols()
		{
			UnsafeArray<MySQLUtil::MySQLType> colTypes;
			if (this->colTypes.IsNull())
			{
				this->colTypes = colTypes = MemAllocArr(Net::MySQLUtil::MySQLType, this->colCount);
				UIntOS i = this->colCount;
				while (i-- > 0)
				{
					colTypes[i] = this->cols.GetItemNoCheck(i)->colType;
				}
			}
		}

		void EndData()
		{
			if (this->IsDataEnd())
			{
				return;
			}
			UIntOS i;
			while (true)
			{
				i = ROWBUFFCNT;
				while (i-- > 0)
				{
					if (this->nextRowReady[i])
						break;
				}
				if (i == INVALID_INDEX)
					break;
				this->nextRowEvt.Wait(1000);
			}
			i = ROWBUFFCNT;
			while (i-- > 0)
			{
				Optional<RowData> optRow = this->nextRow[i];
				this->nextRow[i] = nullptr;
				this->nextRowReady[i] = true;

				NN<RowData> row;
				if (optRow.SetTo(row))
				{
					MemFreeArr(row->cols);
					MemFreeArr(row->rowBuff);
					MemFreeNN(row);
				}
			}
			this->rowEvt.Set();
		}

		void SetStmtId(UInt32 stmtId)
		{
			this->stmtId = stmtId;
		}

		UInt32 GetStmtId()
		{
			return this->stmtId;
		}
	};
}

UInt32 __stdcall Net::MySQLTCPClient::RecvThread(AnyType userObj)
{
	NN<Net::MySQLTCPClient> me = userObj.GetNN<Net::MySQLTCPClient>();
	UnsafeArray<UInt8> buff;
	UIntOS buffCapacity = INITBUFFSIZE;
	UIntOS buffSize;
	UIntOS readSize;
	MoreDataType moreDataType = MoreDataType::Unknown;
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	UTF8Char sbuff2[128];
	UnsafeArray<UTF8Char> sptr2;
	UnsafeArray<UInt8> ptrCurr;
	UnsafeArray<UInt8> ptrEnd;
	NN<Net::TCPClient> cli;
	NN<MySQLTCPBinaryReader> cmdBinReader;
	NN<MySQLTCPReader> cmdTCPReader;
	NN<Text::String> svrVer;
	{
		me->recvStarted = true;
		me->recvRunning = true;
		buffSize = 0;
	#if defined(VERBOSE)
		Text::StringBuilderUTF8 sb;
	#endif
		buff = MemAllocArr(UInt8, buffCapacity);
		while (true)
		{
			if (me->cli.SetTo(cli))
			{
				readSize = cli->Read(Data::ByteArray(&buff[buffSize], buffCapacity - buffSize));
			}
			else
			{
	#if defined(VERBOSE)
				printf("MySQLTCP Not found, buffSize = %d\r\n", (UInt32)buffSize);
	#endif
				break;
			}
			if (readSize <= 0)
			{
	#if defined(VERBOSE)
				printf("MySQLTCP %d Disconnected, buffSize = %d\r\n", cli->GetLocalPort(), (UInt32)buffSize);
	#endif
				break;
			}
	#if defined(VERBOSE)
			sb.ClearStr();
			sb.AppendHexBuff(&buff[buffSize], readSize, ' ', Text::LineBreakType::CRLF);
			printf("MySQLTCP %d Received Buff (%d, total %d):\r\n%s\r\n", cli->GetLocalPort(), (UInt32)readSize, (UInt32)(buffSize + readSize), sb.v.Ptr());
	#endif
			buffSize += readSize;

			if (me->mode == ClientMode::Handshake)
			{
				readSize = buffSize;
				if (buffSize >= 10)
				{
					if (buff[3] != 0)
					{
	#if defined(VERBOSE)
						printf("MySQLTCP %d Seq Id Invalid\r\n", cli->GetLocalPort());
	#endif
						cli->Close();
						readSize = buffSize;
					}
					else
					{
						UIntOS packetSize = ReadLUInt32(&buff[0]);
						if (packetSize < 10 || packetSize > 1024)
						{
	#if defined(VERBOSE)
							printf("MySQLTCP %d packet size Invalid\r\n", cli->GetLocalPort());
	#endif
							cli->Close();
							readSize = buffSize;
						}
						else if (packetSize + 4 <= buffSize)
						{
							if (buff[4] == 9)
							{
								if (buff[packetSize + 3] != 0 || buff[packetSize - 10] != 0)
								{
	#if defined(VERBOSE)
									printf("MySQLTCP %d protocol ver 9 invalid\r\n", cli->GetLocalPort());
	#endif
									cli->Close();
									readSize = buffSize;
								}
								else
								{
									me->svrVer = svrVer = Text::String::NewNotNullSlow(&buff[5]);
									me->connId = ReadLUInt32(&buff[packetSize - 9]);
									MemCopyNO(me->authPluginData, &buff[packetSize - 5], 8);
									me->authPluginDataSize = 8;
									me->mode = ClientMode::Authen;
									me->axisAware = Net::MySQLUtil::IsAxisAware(svrVer->ToCString());
									////////////////////////////////
	#if defined(VERBOSE)
									printf("MySQLTCP %d Server ver = %s\r\n", cli->GetLocalPort(), svrVer->v.Ptr());
									printf("MySQLTCP %d Conn Id = %d\r\n", cli->GetLocalPort(), me->connId);
									sb.ClearStr();
									sb.AppendHexBuff(me->authPluginData, me->authPluginDataSize, ' ', Text::LineBreakType::None);
									printf("MySQLTCP %d Auth Plugin Data = %s\r\n", cli->GetLocalPort(), sb.v.Ptr());
									printf("MySQLTCP %d Axis-Aware = %d\r\n", cli->GetLocalPort(), me->axisAware?1:0);
									printf("MySQLTCP %d Axis-Aware = %d\r\n", cli->GetLocalPort(), me->axisAware?1:0);
	#endif
									readSize = buffSize;
								}
							}
							else if (buff[4] == 10)
							{
								ptrEnd = &buff[packetSize + 4];
								sptr = Text::StrConcatS(sbuff, &buff[5], packetSize - 1);
								ptrCurr = &buff[6] + (sptr - sbuff);
								me->svrVer = svrVer = Text::String::New(sbuff, (UIntOS)(sptr - sbuff));
								me->axisAware = Net::MySQLUtil::IsAxisAware(svrVer->ToCString());
	#if defined(VERBOSE)
								printf("MySQLTCP %d Server ver = %s\r\n", cli->GetLocalPort(), svrVer->v.Ptr());
								printf("MySQLTCP %d Axis-Aware = %d\r\n", cli->GetLocalPort(), me->axisAware?1:0);
	#endif
								if (ptrEnd - ptrCurr >= 15)
								{
									me->connId = ReadLUInt32(&ptrCurr[0]);
									MemCopyNO(me->authPluginData, &ptrCurr[4], 8);
									me->authPluginDataSize = 8;
									me->svrCap = ReadLUInt16(&ptrCurr[13]);
									ptrCurr += 15;
									if (ptrEnd - ptrCurr >= 16)
									{
										me->svrCS = ptrCurr[0];
										me->connStatus = ReadLUInt16(&ptrCurr[1]);
										me->svrCap |= ((UInt32)ReadLUInt16(&ptrCurr[3])) << 16;
										UInt8 len = ptrCurr[5];
										ptrCurr += 16;
										if (me->svrCap & Net::MySQLUtil::CLIENT_SECURE_CONNECTION)
										{
											if (len == 21 && (ptrEnd - ptrCurr) >= 13)
											{
												MemCopyNO(&me->authPluginData[8], ptrCurr.Ptr(), 12);
												me->authPluginDataSize = 20;
												ptrCurr += 13;
											}
											else if (len > 21)
											{
												ptrCurr += 13;
											}
											else
											{
												ptrCurr += len - 8;
											}
										}
										if (me->svrCap & Net::MySQLUtil::CLIENT_PLUGIN_AUTH)
										{
											sptr = Text::StrConcatS(sbuff, ptrCurr, (UIntOS)(ptrEnd - ptrCurr));
											me->authenType = Net::MySQLUtil::AuthenTypeParse(CSTRZP(sbuff, sptr));
										}
										else
										{
											sbuff[0] = 0;
										}
	#if defined(VERBOSE)
										printf("MySQLTCP %d Conn Id = %d\r\n", cli->GetLocalPort(), me->connId);
										printf("MySQLTCP %d Server Cap = 0x%x\r\n", cli->GetLocalPort(), me->svrCap);
										printf("MySQLTCP %d character set = %d\r\n", cli->GetLocalPort(), me->svrCS);
										printf("MySQLTCP %d status = 0x%x\r\n", cli->GetLocalPort(), me->connStatus);
										sb.ClearStr();
										sb.AppendHexBuff(me->authPluginData, me->authPluginDataSize, ' ', Text::LineBreakType::None);
										printf("MySQLTCP %d auth plugin data = %s\r\n", cli->GetLocalPort(), sb.v.Ptr());
										printf("MySQLTCP %d auth plugin name = %s\r\n", cli->GetLocalPort(), sbuff);
	#endif
									}
									else
									{
	#if defined(VERBOSE)
										printf("MySQLTCP %d Conn Id = %d\r\n", cli->GetLocalPort(), me->connId);
										printf("MySQLTCP %d Server Cap = 0x%x\r\n", cli->GetLocalPort(), me->svrCap);
										sb.ClearStr();
										sb.AppendHexBuff(me->authPluginData, me->authPluginDataSize, ' ', Text::LineBreakType::None);
										printf("MySQLTCP %d auth plugin data = %s\r\n", cli->GetLocalPort(), sb.v.Ptr());
	#endif
									}
									me->mode = ClientMode::Authen;

									if (me->authPluginDataSize == 20)
									{
										UInt32 cliCap = Net::MySQLUtil::CLIENT_LONG_PASSWORD | 
											Net::MySQLUtil::CLIENT_FOUND_ROWS |
											Net::MySQLUtil::CLIENT_LONG_FLAG |
											Net::MySQLUtil::CLIENT_PROTOCOL_41 |
											Net::MySQLUtil::CLIENT_TRANSACTIONS |
											Net::MySQLUtil::CLIENT_SECURE_CONNECTION |
											Net::MySQLUtil::CLIENT_MULTI_RESULTS |
											Net::MySQLUtil::CLIENT_PLUGIN_AUTH |
											Net::MySQLUtil::CLIENT_CONNECT_ATTRS |
											Net::MySQLUtil::CLIENT_PLUGIN_AUTH_LENENC_CLIENT_DATA;
										if (!me->database.IsNull())
										{
											cliCap |= Net::MySQLUtil::CLIENT_CONNECT_WITH_DB;
										}
										WriteLUInt32(&buff[4], cliCap);
										WriteLInt32(&buff[8], 16777215);
										buff[12] = 45;
										MemClear(&buff[13], 23);
										ptrCurr = me->userName->ConcatTo(&buff[36]) + 1;
										ptrCurr[0] = (UInt8)Net::MySQLUtil::BuildAuthen(ptrCurr + 1, me->authenType, me->authPluginData, 20, me->password->ToCString());
										ptrCurr += ptrCurr[0] + 1;
										if (me->authenType == Net::MySQLUtil::AuthenType::CachingSHA2Password)
										{
											moreDataType = MoreDataType::Caching_sha2_password;
										}
										NN<Text::String> s;
										if (me->database.SetTo(s))
										{
											ptrCurr = s->ConcatTo(ptrCurr) + 1;
										}
										if (cliCap & Net::MySQLUtil::CLIENT_PLUGIN_AUTH)
										{
											ptrCurr = Net::MySQLUtil::AuthenTypeGetName(me->authenType).ConcatTo(ptrCurr) + 1;
										}

										if (cliCap & Net::MySQLUtil::CLIENT_CONNECT_ATTRS)
										{
											sptr = sbuff;
											sptr = Net::MySQLUtil::AppendLenencStrC(sptr, UTF8STRC("_client_name"));
											sptr = Net::MySQLUtil::AppendLenencStrC(sptr, UTF8STRC("MySQL TCP Client/SSWR"));
											sptr = Net::MySQLUtil::AppendLenencStrC(sptr, UTF8STRC("_client_version"));
											sptr = Net::MySQLUtil::AppendLenencStrC(sptr, UTF8STRC(CLIVERSION));
											sptr = Net::MySQLUtil::AppendLenencStrC(sptr, UTF8STRC("_os"));
											sptr2 = IO::OS::GetDistro(sbuff2).Or(sbuff2);
											sptr = Net::MySQLUtil::AppendLenencStrC(sptr, sbuff2, (UIntOS)(sptr2 - sbuff2));
											sptr = Net::MySQLUtil::AppendLenencStrC(sptr, UTF8STRC("_os_version"));
											sptr2 = IO::OS::GetVersion(sbuff2).Or(sbuff2);
											sptr = Net::MySQLUtil::AppendLenencStrC(sptr, sbuff2, (UIntOS)(sptr2 - sbuff2));
											ptrCurr = Net::MySQLUtil::AppendLenencInt(ptrCurr, (UIntOS)(sptr - sbuff));
											MemCopyNO(ptrCurr.Ptr(), sbuff, (UIntOS)(sptr - sbuff));
											ptrCurr += sptr - sbuff;
										}
										WriteLInt24(buff, (ptrCurr - buff - 4));
										buff[3] = 1;
										me->cmdSeqNum = 1;
										cli->Write(Data::ByteArrayR(buff, (UIntOS)(ptrCurr - buff)));
	#if defined(VERBOSE)
										printf("MySQLTCP %d handshake response sent\r\n", cli->GetLocalPort());
	#endif
									}

									readSize = buffSize;
								}
								else
								{
	#if defined(VERBOSE)
									printf("MySQLTCP %d protocol version 10 invalid\r\n", cli->GetLocalPort());
	#endif
									me->mode = ClientMode::Authen;
									////////////////////////////////
									readSize = buffSize;
									cli->Close();
								}
							}
							else
							{
	#if defined(VERBOSE)
								printf("MySQLTCP %d protocol version unsupported (%d)\r\n", cli->GetLocalPort(), buff[4]);
	#endif
								readSize = buffSize;
								cli->Close();
							}
						}
					}
				}
			}
			else if (me->mode == ClientMode::Authen)
			{
				if (buffSize < 4)
				{
					readSize = 0;
				}
				else
				{
					readSize = ReadLUInt24(&buff[0]);
					if (readSize + 4 > buffSize)
					{
						readSize = 0;
					}
					while (readSize + 4 <= buffSize)
					{
						if (buff[4] == 0xff)
						{
	#if defined(VERBOSE)
							Text::StringBuilderUTF8 sb;
							sb.AppendUTF8Char('[');
							sb.AppendC(&buff[7], 6);
							sb.AppendUTF8Char(']');
							sb.AppendUTF8Char(' ');
							sb.AppendC(&buff[13], readSize - 17);
							printf("MySQLTCP %d Auth Error, code = %d, %s\r\n", cli->GetLocalPort(), ReadLUInt16(&buff[5]), sb.v.Ptr());
	#endif

							me->SetLastError({&buff[7], readSize - 3});
							cli->Close();
							readSize = buffSize;
							break;
						}
						else if (buff[3] != me->cmdSeqNum + 1)
						{
	#if defined(VERBOSE)
							printf("MySQLTCP %d Invalid cmd sequence: expected %d, got %d\r\n", cli->GetLocalPort(), (UInt32)(me->cmdSeqNum + 1), buff[3]);
	#endif
							me->SetLastError(CSTR("Invalid login reply"));
							cli->Close();
							readSize = buffSize;
							break;
						}
						else if (buff[4] == 0)
						{
							me->mode = ClientMode::Data;
	#if defined(VERBOSE)
							printf("MySQLTCP %d login success\r\n", cli->GetLocalPort());
	#endif
							readSize += 4 + ReadLUInt24(&buff[0]);
							break;
						}
						else if (buff[4] == 1)
						{
	#if defined(VERBOSE)
							printf("MySQLTCP %d AuthMoreData\r\n", cli->GetLocalPort());
	#endif
							me->cmdSeqNum++;
							if (moreDataType == MoreDataType::Caching_sha2_password)
							{
								if (buff[5] == 2)
								{
									printf("MySQLTCP %d request_public_key\r\n", cli->GetLocalPort());
								}
								else if (buff[5] == 3)
								{
	#if defined(VERBOSE)
									printf("MySQLTCP %d fast_auth_success\r\n", cli->GetLocalPort());
	#endif
								}
								else if (buff[5] == 4)
								{
	#if defined(VERBOSE)
									printf("MySQLTCP %d perform_full_authentication\r\n", cli->GetLocalPort());
	#endif
									me->cmdSeqNum++;
									WriteLUInt32(&buff[0], 1);
									buff[3] = (UInt8)me->cmdSeqNum;
									buff[4] = 2;
									cli->Write(Data::ByteArrayR(buff, 5));
									moreDataType = MoreDataType::PublicKey;
								}
							}
							else if (moreDataType == MoreDataType::PublicKey)
							{
	#if defined(VERBOSE)
								printf("MySQLTCP %d PublicKey\r\n", cli->GetLocalPort());
	#endif
								NN<Text::String> fileName = Text::String::New(CSTR("Temp.key"));
								NN<Crypto::Cert::X509File> x509;
								NN<Net::SSLEngine> ssl;
								if (!me->ssl.SetTo(ssl))
								{
	#if defined(VERBOSE)
									printf("MySQLTCP %d SSL Engine not found\r\n", cli->GetLocalPort());
	#endif
									me->SetLastError(CSTR("SSL Engine not found"));
									cli->Close();
									readSize = buffSize;
									break;
								}
								else if (Parser::FileParser::X509Parser::ParseBuff(Data::ByteArrayR(&buff[5], readSize - 1), fileName).SetTo(x509))
								{
									UnsafeArray<UInt8> encPwd = MemAllocArr(UInt8, 1024 + me->password->leng + 1);
									me->password->ConcatTo(&encPwd[1024]);
									UIntOS i = 0;
									UIntOS j = me->password->leng + 1;
									while (i < j)
									{
										encPwd[1024 + i] ^= me->authPluginData[i % me->authPluginDataSize];
										i++;
									}
									UIntOS encPwdSize;
									if (x509->GetFileType() == Crypto::Cert::X509File::FileType::Key)
									{
										encPwdSize = ssl->Encrypt(NN<Crypto::Cert::X509Key>::ConvertFrom(x509), &encPwd[4], Data::ByteArrayR(&encPwd[1024], j), Crypto::Encrypt::RSACipher::Padding::PKCS1_OAEP);
										WriteLUInt32(&encPwd[0], (UInt32)encPwdSize);
										me->cmdSeqNum++;
										encPwd[3] = (UInt8)me->cmdSeqNum;
										cli->Write(Data::ByteArrayR(encPwd, encPwdSize + 4));
										moreDataType = MoreDataType::Unknown;
	#if defined(VERBOSE)
										printf("MySQLTCP %d Encrypted password sent (%d bytes)\r\n", cli->GetLocalPort(), (UInt32)(encPwdSize + 4));
	#endif
									}
									else if (x509->GetFileType() == Crypto::Cert::X509File::FileType::PublicKey)
									{
										NN<Crypto::Cert::X509Key> key;
										if (NN<Crypto::Cert::X509PubKey>::ConvertFrom(x509)->CreateKey().SetTo(key))
										{
											encPwdSize = ssl->Encrypt(key, &encPwd[4], Data::ByteArrayR(&encPwd[1024], j), Crypto::Encrypt::RSACipher::Padding::PKCS1_OAEP);
											WriteLUInt32(&encPwd[0], (UInt32)encPwdSize);
											me->cmdSeqNum++;
											encPwd[3] = (UInt8)me->cmdSeqNum;
											cli->Write(Data::ByteArrayR(encPwd, encPwdSize + 4));
											moreDataType = MoreDataType::Unknown;
	#if defined(VERBOSE)
											printf("MySQLTCP %d Encrypted password sent (%d bytes)\r\n", cli->GetLocalPort(), (UInt32)(encPwdSize + 4));
	#endif
											key.Delete();
										}
										else
										{
	#if defined(VERBOSE)
											printf("MySQLTCP %d Error in creating key\r\n", cli->GetLocalPort());
	#endif
											me->SetLastError(CSTR("Error in creating key"));
										}
									}
									else
									{
	#if defined(VERBOSE)
										printf("MySQLTCP %d PublicKey file type invalid\r\n", cli->GetLocalPort());
	#endif
										me->SetLastError(CSTR("Public key file type invalid"));
									}
									x509.Delete();
									MemFreeArr(encPwd);
								}
								else
								{
	#if defined(VERBOSE)
									printf("MySQLTCP %d PublicKey parse failed\r\n", cli->GetLocalPort());
	#endif
									me->SetLastError(CSTR("Public key parse failed"));
									cli->Close();
									readSize = buffSize;
									break;
								}
								fileName->Release();
								moreDataType = MoreDataType::Unknown;
							}
							readSize += 4;
						}
						else if (buff[4] == 0xFE)
						{
							UIntOS nameLen = Text::StrCharCnt(&buff[5]);
	#if defined(VERBOSE)
							printf("MySQLTCP %d AuthSwitchRequest: plugin name = %s\r\n", cli->GetLocalPort(), &buff[5]);
							Text::StringBuilderUTF8 sb;
							sb.AppendHexBuff(&buff[6 + nameLen], readSize - 3 - nameLen, ' ', Text::LineBreakType::None);
							printf("MySQLTCP %d AuthSwitchRequest: plugin data = %s\r\n", cli->GetLocalPort(), sb.v.Ptr());
	#endif
							me->cmdSeqNum += 2;
							me->authenType = Net::MySQLUtil::AuthenTypeParse(Text::CStringNN(&buff[5], nameLen));
							UInt8 packetBuff[64];
							UIntOS authSize = Net::MySQLUtil::BuildAuthen(&packetBuff[4], me->authenType, &buff[6 + nameLen], readSize - 3 - nameLen, me->password->ToCString());
							WriteLUInt32(packetBuff, (UInt32)authSize);
							packetBuff[3] = (UInt8)me->cmdSeqNum;
							cli->Write(Data::ByteArrayR(packetBuff, authSize + 4));
							readSize += 4;
						}
						else if (buff[4] == 0xFF)
						{
	#if defined(VERBOSE)
							Text::StringBuilderUTF8 sb;
							sb.AppendUTF8Char('[');
							sb.AppendC(&buff[7], 6);
							sb.AppendUTF8Char(']');
							sb.AppendUTF8Char(' ');
							sb.AppendC(&buff[13], readSize - 17);
							printf("MySQLTCP %d Auth Error, code = %d, %s\r\n", cli->GetLocalPort(), ReadLUInt16(&buff[5]), sb.v.Ptr());
	#endif
							cli->Close();
							readSize += 4;
							break;
						}
						else
						{
							me->SetLastError(CSTR("Invalid reply on login"));
							cli->Close();
							readSize = buffSize;
							break;
						}
						if (readSize >= buffSize)
						{
							break;
						}
						MemCopyO(&buff[0], &buff[readSize], buffSize - readSize);
						buffSize -= readSize;
					}
				}
			}
			else if (me->mode == ClientMode::Data)
			{
				UInt32 packetSize;
				UInt64 val;
				readSize = 0;
				while (readSize + 4 <= buffSize)
				{
					packetSize = ReadLUInt24(&buff[readSize]);
					if (4 + packetSize > buffCapacity)
					{
						while (4 + packetSize > buffCapacity)
						{
							buffCapacity <<= 1;
						}
						UnsafeArray<UInt8> newBuff = MemAllocArr(UInt8, buffCapacity);
						MemCopyNO(&newBuff[0], &buff[0], buffSize);
						MemFreeArr(buff);
						buff = newBuff;
					}
					if (readSize + 4 + packetSize > buffSize)
					{
						break;
					}
					if (buff[readSize + 4] == 0xFF || (buff[readSize + 3] == (me->cmdSeqNum & 0xff) && (me->cmdTCPReader.NotNull() || me->cmdBinReader.NotNull())))
					{
						if (me->cmdSeqNum == 1)
						{
							me->cmdSeqNum++;
							if (me->cmdResultType == CmdResultType::ProcessingBinary)
							{
								if (buff[readSize + 4] == 0) //OK
								{
									UInt32 stmtId = ReadLUInt32(&buff[readSize + 5]);
									{
										Sync::MutexUsage readerMutUsage(me->readerMut);
										if (me->cmdBinReader.SetTo(cmdBinReader)) cmdBinReader->SetStmtId(stmtId);
									}
									UInt16 numColumns = ReadLUInt16(&buff[readSize + 9]);
#if defined(VERBOSE)
									UInt16 numParams = ReadLUInt16(&buff[readSize + 11]);
									printf("MySQLTCP %d COM_STMT_PREPARE OK, stmt id = %d, num_columns = %d, num_params = %d\r\n", cli->GetLocalPort(), stmtId, numColumns, numParams);
#endif
									if (numColumns == 0)
									{
										me->SendExecuteStmt(stmtId);
#if defined(VERBOSE)
										printf("MySQLTCP %d No columns found, execute statment id %d\r\n", cli->GetLocalPort(), stmtId);
#endif
										me->cmdResultType = CmdResultType::BinaryExecuting;
										me->cmdEvt.Set();

									}
								}
								else if (buff[readSize + 4] == 0xFF) //ERR
								{
									me->SetLastError({&buff[readSize + 7], packetSize - 3});
									Sync::MutexUsage readerMutUsage(me->readerMut);
									if (me->cmdBinReader.SetTo(cmdBinReader))
									{
										me->cmdResultType = CmdResultType::Error;
										me->cmdEvt.Set();
										cmdBinReader->EndData();
									}
									else
									{
										me->cmdResultType = CmdResultType::Error;
										me->cmdEvt.Set();
									}
	#if defined(VERBOSE)
									printf("MySQLTCP %d COM_STMT_PREPARE Error\r\n", cli->GetLocalPort());
	#endif
								}
								else
								{
									me->cmdResultType = CmdResultType::Error;
									me->cmdEvt.Set();
									Sync::MutexUsage readerMutUsage(me->readerMut);
									if (me->cmdBinReader.SetTo(cmdBinReader))
									{
										cmdBinReader->EndData();
									}
	#if defined(VERBOSE)
									printf("MySQLTCP %d COM_STMT_PREPARE Error\r\n", cli->GetLocalPort());
	#endif
								}
							}
							else if (me->cmdResultType == CmdResultType::BinaryExecuting)
							{
								if (buff[readSize + 4] == 0xFF) //ERR
								{
									me->SetLastError({&buff[readSize + 7], packetSize - 3});
									Sync::MutexUsage readerMutUsage(me->readerMut);
									if (me->cmdBinReader.SetTo(cmdBinReader))
									{
										me->cmdResultType = CmdResultType::Error;
										me->cmdEvt.Set();
										cmdBinReader->EndData();
									}
									else
									{
										me->cmdResultType = CmdResultType::Error;
										me->cmdEvt.Set();
									}
	#if defined(VERBOSE)
									printf("MySQLTCP %d COM_STMT_EXECUTE Error\r\n", cli->GetLocalPort());
	#endif
								}
								else
								{
									Net::MySQLUtil::ReadLenencInt(&buff[readSize + 4], val);
	#if defined(VERBOSE)
									printf("MySQLTCP %d COM_STMT_EXECUTE executed, column cnt = %lld\r\n", cli->GetLocalPort(), val);
	#endif
									Sync::MutexUsage readerMutUsage(me->readerMut);
									if (val == 0 && me->cmdBinReader.SetTo(cmdBinReader))
									{
										cmdBinReader->SetRowChanged(-1);
										cmdBinReader->EndCols();
										me->SendStmtClose(cmdBinReader->GetStmtId());
										me->cmdResultType = CmdResultType::ResultEnd;
										cmdBinReader->EndData();
										me->cmdEvt.Set();
									}
								}
							}
							else
							{
								if (buff[readSize + 4] == 0) //OK
								{
									Net::MySQLUtil::ReadLenencInt(&buff[readSize + 5], val);
									{
										Sync::MutexUsage readerMutUsage(me->readerMut);
										if (me->cmdTCPReader.SetTo(cmdTCPReader))
											cmdTCPReader->SetRowChanged((Int64)val);
									}
									me->cmdResultType = CmdResultType::ResultEnd;
									me->cmdEvt.Set();
	#if defined(VERBOSE)
									printf("MySQLTCP %d Command OK, row changed = %lld\r\n", cli->GetLocalPort(), val);
	#endif
								}
								else if (buff[readSize + 4] == 0xFF) //ERR
								{
									me->SetLastError({&buff[readSize + 7], packetSize - 3});
									Sync::MutexUsage readerMutUsage(me->readerMut);
									if (me->cmdTCPReader.SetTo(cmdTCPReader))
									{
										if (me->cmdResultType == CmdResultType::Processing)
										{
											me->cmdResultType = CmdResultType::Error;
											me->cmdEvt.Set();
										}
										cmdTCPReader->EndData();
									}
									else
									{
										me->cmdResultType = CmdResultType::Error;
										me->cmdEvt.Set();
									}
		//							me->cli->Close();
								}
								else
								{
									Net::MySQLUtil::ReadLenencInt(&buff[readSize + 4], val);
	#if defined(VERBOSE)
									printf("MySQLTCP %d Command executed, column cnt = %lld\r\n", cli->GetLocalPort(), val);
	#endif
								}
							}
						}
						else if (buff[readSize + 4] == 0xFE) //EOF
						{
							me->cmdSeqNum++;
	#if defined(VERBOSE)
							printf("MySQLTCP %d EOF found, curr result type = %d\r\n", cli->GetLocalPort(), (int)me->cmdResultType);
	#endif
							switch (me->cmdResultType)
							{
							case CmdResultType::Processing:
								me->cmdResultType = CmdResultType::ResultReady;
								me->cmdEvt.Set();
								break;
							case CmdResultType::ProcessingBinary:
								{
									Sync::MutexUsage readerMutUsage(me->readerMut);
									if (me->cmdBinReader.SetTo(cmdBinReader))
									{
										UInt32 stmtId = cmdBinReader->GetStmtId();
										me->SendExecuteStmt(stmtId);
#if defined(VERBOSE)
										printf("MySQLTCP %d EOF found, execute statment id %d\r\n", cli->GetLocalPort(), stmtId);
#endif
										me->cmdResultType = CmdResultType::BinaryExecuting;
										me->cmdEvt.Set();
										break;
									}
								}
							case CmdResultType::BinaryExecuting:
								me->cmdResultType = CmdResultType::BinaryResultReady;
								{
									Sync::MutexUsage readerMutUsage(me->readerMut);
									if (me->cmdBinReader.SetTo(cmdBinReader)) cmdBinReader->EndCols();
								}
								me->cmdEvt.Set();
								break;
							case CmdResultType::BinaryResultReady:
								{
									Sync::MutexUsage readerMutUsage(me->readerMut);
									if (me->cmdBinReader.SetTo(cmdBinReader))
									{
										me->SendStmtClose(cmdBinReader->GetStmtId());
										cmdBinReader->EndData();
										me->cmdResultType = CmdResultType::ResultEnd;
										me->cmdEvt.Set();
									}
									else
									{
										me->cmdResultType = CmdResultType::ResultEnd;
									}
								}
								break;
							case CmdResultType::ResultEnd:
							case CmdResultType::ResultReady:
							case CmdResultType::Error:
							default:
								me->cmdResultType = CmdResultType::ResultEnd;
								{
									Sync::MutexUsage readerMutUsage(me->readerMut);
									if (me->cmdTCPReader.SetTo(cmdTCPReader))
										cmdTCPReader->EndData();
									else if (me->cmdBinReader.SetTo(cmdBinReader))
										cmdBinReader->EndData();
								}
								me->cmdEvt.Set();
								break;
							}
						}
						else
						{
							me->cmdSeqNum++;
							switch (me->cmdResultType)
							{
							case CmdResultType::Processing: //ColumnDef
	#if defined(VERBOSE)
								printf("MySQLTCP %d Seq %d Column found\r\n", cli->GetLocalPort(), buff[readSize + 3]);
	#endif
								{
									Sync::MutexUsage readerMutUsage(me->readerMut);
									if (me->cmdTCPReader.SetTo(cmdTCPReader))
										cmdTCPReader->AddColumnDef41(&buff[readSize + 4], packetSize);
								}
								break;
							case CmdResultType::ProcessingBinary: //ColumnDefinition
	#if defined(VERBOSE)
								printf("MySQLTCP %d Seq %d Statement Column found\r\n", cli->GetLocalPort(), buff[readSize + 3]);
	#endif
								break;
							case CmdResultType::BinaryExecuting:
	#if defined(VERBOSE)
								printf("MySQLTCP %d Seq %d Binary Column found\r\n", cli->GetLocalPort(), buff[readSize + 3]);
	#endif
								{
									Sync::MutexUsage readerMutUsage(me->readerMut);
									if (me->cmdBinReader.SetTo(cmdBinReader))
										cmdBinReader->AddColumnDef41(&buff[readSize + 4], packetSize);
								}
								break;
							case CmdResultType::BinaryResultReady:
	#if defined(VERBOSE)
								printf("MySQLTCP %d Seq %d Binary Row found, ofst %d, size %d\r\n", cli->GetLocalPort(), buff[readSize + 3], (UInt32)(readSize + 4), (UInt32)packetSize);
	#endif
								{
									Sync::MutexUsage readerMutUsage(me->readerMut);
									if (me->cmdBinReader.SetTo(cmdBinReader))
										cmdBinReader->AddRowData(&buff[readSize + 4], packetSize);
								}
								break;
							case CmdResultType::ResultEnd:
							case CmdResultType::Error:
							case CmdResultType::ResultReady:
							default:
	#if defined(VERBOSE)
								printf("MySQLTCP %d Seq %d Text Row found, ofst %d, size %d\r\n", cli->GetLocalPort(), buff[readSize + 3], (UInt32)(readSize + 4), (UInt32)packetSize);
	#endif
								{
									Sync::MutexUsage readerMutUsage(me->readerMut);
									if (me->cmdTCPReader.SetTo(cmdTCPReader))
										cmdTCPReader->AddRowData(&buff[readSize + 4], packetSize);
								}
								break;
							}
						}
					}
					else
					{
	#if defined(VERBOSE)
						printf("MySQLTCP %d Seq num mismatch: %d != %d\r\n", cli->GetLocalPort(), buff[readSize + 3], (int)me->cmdSeqNum);
	#endif
					}
					readSize += packetSize + 4;
				}
			}

			if (readSize == 0)
			{
			}
			else if (readSize < buffSize)
			{
				MemCopyO(&buff[0], &buff[readSize], buffSize - readSize);
				buffSize -= readSize;
			}
			else
			{
				buffSize = 0;
			}
		}
		{
			Sync::MutexUsage readerMutUsage(me->readerMut);
			if (me->cmdTCPReader.SetTo(cmdTCPReader))
			{
				if (me->cmdResultType == CmdResultType::Processing)
				{
#if defined(VERBOSE)	
					printf("MySQLTCP %d End Conn: signal waiting\r\n", cli->GetLocalPort());
#endif
					me->cmdResultType = CmdResultType::Error;
					me->cmdEvt.Set();
				}
				else
				{
#if defined(VERBOSE)	
					printf("MySQLTCP %d End Conn: end data %d\r\n", cli->GetLocalPort(), (Int32)me->cmdResultType);
#endif
					cmdTCPReader->EndData();
				}
			}
			if (me->cmdBinReader.SetTo(cmdBinReader))
			{
				if (me->cmdResultType == CmdResultType::Processing)
				{
#if defined(VERBOSE)	
					printf("MySQLTCP %d End Conn: signal waiting\r\n", cli->GetLocalPort());
#endif
					me->cmdResultType = CmdResultType::Error;
					me->cmdEvt.Set();
				}
				else
				{
#if defined(VERBOSE)	
					printf("MySQLTCP %d End Conn: end data %d\r\n", cli->GetLocalPort(), (Int32)me->cmdResultType);
#endif
					cmdBinReader->EndData();
				}
			}
		}
	#if defined(VERBOSE)	
		printf("MySQLTCP %d End connection\r\n", cli->GetLocalPort());
	#endif
		MemFreeArr(buff);
	}
	me->recvRunning = false;
	return 0;
}

void Net::MySQLTCPClient::SetLastError(Text::CStringNN errMsg)
{
	OPTSTR_DEL(this->lastError);
	this->lastError = Text::String::New(errMsg);
#if defined(VERBOSE)
	Text::StringBuilderUTF8 sb;
	this->GetLastErrorMsg(sb);
	UInt32 port;
	NN<Net::TCPClient> cli;
	if (this->cli.SetTo(cli))
	{
		port = cli->GetLocalPort();
	}
	else
	{
		port = 0;
	}
	printf("MySQLTCP %d Error: %s\r\n", port, sb.v.Ptr());
#endif
}

void Net::MySQLTCPClient::SendExecuteStmt(UInt32 stmtId)
{
	NN<Net::TCPClient> cli;
	if (this->cli.SetTo(cli))
	{
		UInt8 sbuff[14];
		this->cmdSeqNum = 1;
		WriteLUInt32(&sbuff[0], 10);
		sbuff[3] = 0;
		sbuff[4] = 0x17;
		WriteLUInt32(&sbuff[5], stmtId);
		sbuff[9] = 0;
		WriteLUInt32(&sbuff[10], 1);
		cli->Write(Data::ByteArrayR(sbuff, 14));
	}
}

void Net::MySQLTCPClient::SendStmtClose(UInt32 stmtId)
{
	NN<Net::TCPClient> cli;
	if (this->cli.SetTo(cli))
	{
		UInt8 sbuff[9];
		WriteLUInt32(&sbuff[0], 5);
		sbuff[3] = 0;
		sbuff[4] = 0x19; //COM_STMT_CLOSE
		WriteLUInt32(&sbuff[5], stmtId);
		cli->Write(Data::ByteArrayR(sbuff, 9));
	}
}

Net::MySQLTCPClient::MySQLTCPClient(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, NN<const Net::SocketUtil::AddressInfo> addr, UInt16 port, NN<Text::String> userName, NN<Text::String> password, Optional<Text::String> database, Bool utf8mb4) : DB::DBConn(CSTR("MySQLTCPClient"))
{
	this->clif = clif;
	this->ssl = ssl;
	this->releaseSSL = false;
	this->recvRunning = false;
	this->recvStarted = false;
	this->addr = *addr.Ptr();
	this->port = port;
	this->mode = ClientMode::Handshake;
	this->authenType = Net::MySQLUtil::AuthenType::MySQLNativePassword;
	this->svrVer = nullptr;
	this->connId = 0;
	this->authPluginDataSize = 0;
	this->svrCap = 0;
	this->lastError = nullptr;
	this->userName = userName->Clone();
	this->password = password->Clone();
	this->database = Text::String::CopyOrNull(database);
	this->utf8mb4 = utf8mb4;
	this->cmdSeqNum = 0;
	this->cmdTCPReader = nullptr;
	this->cmdBinReader = nullptr;
	this->cmdResultType = CmdResultType::Processing;
	this->cli = nullptr;
	this->tzQhr = 0;
	this->Reconnect();
}

Net::MySQLTCPClient::MySQLTCPClient(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, NN<const Net::SocketUtil::AddressInfo> addr, UInt16 port, Text::CStringNN userName, Text::CStringNN password, Text::CString database, Bool utf8mb4) : DB::DBConn(CSTR("MySQLTCPClient"))
{
	this->clif = clif;
	this->ssl = ssl;
	this->releaseSSL = false;
	this->recvRunning = false;
	this->recvStarted = false;
	this->addr = *addr.Ptr();
	this->port = port;
	this->mode = ClientMode::Handshake;
	this->svrVer = nullptr;
	this->axisAware = false;
	this->utf8mb4 = utf8mb4;
	this->connId = 0;
	this->authPluginDataSize = 0;
	this->svrCap = 0;
	this->lastError = nullptr;
	this->userName = Text::String::New(userName);
	this->password = Text::String::New(password);
	this->database = Text::String::NewOrNull(database);
	this->cmdSeqNum = 0;
	this->cmdTCPReader = nullptr;
	this->cmdBinReader = nullptr;
	this->cmdResultType = CmdResultType::Processing;
	this->cli = nullptr;
	this->tzQhr = 0;
	this->Reconnect();
}

Net::MySQLTCPClient::~MySQLTCPClient()
{
	NN<Net::TCPClient> cli;
	if (this->cli.SetTo(cli))
	{
		if (this->recvRunning)
		{
			cli->Close();
		}
		while (this->recvRunning)
		{
			Sync::SimpleThread::Sleep(1);
		}
		this->cli.Delete();
	}
	this->userName->Release();
	this->password->Release();
	OPTSTR_DEL(this->database);
	OPTSTR_DEL(this->svrVer);
	OPTSTR_DEL(this->lastError);
	if (this->releaseSSL)
	{
		this->ssl.Delete();
	}
}

DB::SQLType Net::MySQLTCPClient::GetSQLType() const
{
	return this->utf8mb4 ? DB::SQLType::MySQLU8MB4 : DB::SQLType::MySQL;
}

Bool Net::MySQLTCPClient::IsAxisAware() const
{
	return this->axisAware;
}

DB::DBConn::ConnType Net::MySQLTCPClient::GetConnType() const
{
	return DB::DBConn::ConnType::MySQLTCP;
}

void Net::MySQLTCPClient::GetConnName(NN<Text::StringBuilderUTF8> sb)
{
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr;
	sb->AppendC(UTF8STRC("MySQLTCP:"));
	sptr = Net::SocketUtil::GetAddrName(sbuff, this->addr, this->port).Or(sbuff);
	sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
	NN<Text::String> s;
	if (this->database.SetTo(s))
	{
		sb->AppendUTF8Char('/');
		sb->Append(s);
	}
}

void Net::MySQLTCPClient::Close()
{
	NN<Net::TCPClient> cli;
	if (this->cli.SetTo(cli))
	{
#if defined(VERBOSE)
		printf("MySQLTCP %d User close\r\n", cli->GetLocalPort());
#endif
		cli->Close();
	}
}

void Net::MySQLTCPClient::Dispose()
{
	this->Close();
}

IntOS Net::MySQLTCPClient::ExecuteNonQuery(Text::CStringNN sql)
{
	NN<DB::DBReader> reader;
	if (!ExecuteReaderText(sql).SetTo(reader))
	{
		return -2;
	}
	else
	{
		IntOS cnt = reader->GetRowChanged();
		this->CloseReader(reader);
		return cnt;
	}
}

Optional<DB::DBReader> Net::MySQLTCPClient::ExecuteReader(Text::CStringNN sql)
{
	if (sql.StartsWith(UTF8STRC("check table ")))
	{
		return ExecuteReaderText(sql);
	}
	else if (sql.StartsWith(UTF8STRC("use ")))
	{
		return ExecuteReaderText(sql);
	}
	else
	{
		return ExecuteReaderBinary(sql);
	}
}

Optional<DB::DBReader> Net::MySQLTCPClient::ExecuteReaderText(Text::CStringNN sql)
{
	NN<Net::TCPClient> cli;
	if (this->cli.IsNull() || !this->recvRunning)
	{
		this->lastDataError = DB::DBConn::DataError::ConnError;
		return nullptr;
	}
	if (this->mode != ClientMode::Data)
	{
		Data::Timestamp now = Data::Timestamp::Now();
		while (this->mode != ClientMode::Data)
		{
			if (this->cli.IsNull() || !this->recvRunning)
			{
				this->lastDataError = DB::DBConn::DataError::ConnError;
				return nullptr;
			}
			if (Data::Timestamp::Now().DiffMS(now) > 10000)
			{
				this->lastDataError = DB::DBConn::DataError::ConnError;
				return nullptr;
			}
			Sync::SimpleThread::Sleep(10);
		}
	}
	NN<MySQLTCPReader> reader;
	NEW_CLASSNN(reader, MySQLTCPReader(this->cmdMut, this->tzQhr));
	this->cmdResultType = CmdResultType::Processing;
	this->cmdSeqNum = 1;
	this->cmdTCPReader = reader;
	UnsafeArray<UInt8> buff = MemAllocArr(UInt8, sql.leng + 5);
	WriteLInt32(&buff[0], (Int32)(sql.leng + 1));
	buff[4] = 3;
	MemCopyNO(&buff[5], sql.v.Ptr(), sql.leng);
	if (!this->cli.SetTo(cli) || cli->Write(Data::ByteArrayR(buff, 5 + sql.leng)) != 5 + sql.leng)
	{
		{
			Sync::MutexUsage readerMutUsage(this->readerMut);
			this->cmdTCPReader = nullptr;
			reader.Delete();
		}
		MemFreeArr(buff);
		this->lastDataError = DB::DBConn::DataError::ConnError;
		return nullptr;
	}
	MemFreeArr(buff);
#if defined(VERBOSE)
	printf("MySQLTCP %d Sent SQL: %s\r\n", cli->GetLocalPort(), sql.v.Ptr());
#endif
//	dt.SetCurrTimeUTC();
//	startTime = dt.ToTicks();
	while (this->cmdResultType == CmdResultType::Processing)
	{
		this->cmdEvt.Wait(10000);
	}
	if (this->cmdResultType == CmdResultType::Error)
	{
		{
			Sync::MutexUsage readerMutUsage(this->readerMut);
			this->cmdTCPReader = nullptr;
			reader->EndData();
			reader.Delete();
		}
		this->lastDataError = DB::DBConn::DataError::ExecSQLError;
		return nullptr;
	}
	this->lastDataError = DB::DBConn::DataError::NoError;
	return reader;
}

Optional<DB::DBReader> Net::MySQLTCPClient::ExecuteReaderBinary(Text::CStringNN sql)
{
	NN<Net::TCPClient> cli;
	if (this->cli.IsNull() || !this->recvRunning)
	{
		this->lastDataError = DB::DBConn::DataError::ConnError;
		return nullptr;
	}
	if (this->mode != ClientMode::Data)
	{
		Data::Timestamp now = Data::Timestamp::Now();
		while (this->mode != ClientMode::Data)
		{
			if (this->cli.IsNull() || !this->recvRunning)
			{
				this->lastDataError = DB::DBConn::DataError::ConnError;
				return nullptr;
			}
			if (Data::Timestamp::Now().DiffMS(now) > 10000)
			{
				this->lastDataError = DB::DBConn::DataError::ConnError;
				return nullptr;
			}
			Sync::SimpleThread::Sleep(10);
		}
	}
	NN<MySQLTCPBinaryReader> reader;
	NEW_CLASSNN(reader, MySQLTCPBinaryReader(this->cmdMut, this->tzQhr));
	this->cmdResultType = CmdResultType::ProcessingBinary;
	this->cmdSeqNum = 1;
	this->cmdBinReader = reader;
	UnsafeArray<UInt8> buff = MemAllocArr(UInt8, sql.leng + 5);
	WriteLInt32(&buff[0], (Int32)(sql.leng + 1));
	buff[4] = 22;
	MemCopyNO(&buff[5], sql.v.Ptr(), sql.leng);
	if (!this->cli.SetTo(cli) || cli->Write(Data::ByteArrayR(buff, 5 + sql.leng)) != 5 + sql.leng)
	{
		this->cmdBinReader = nullptr;
		reader.Delete();
		MemFreeArr(buff);
		this->lastDataError = DB::DBConn::DataError::ConnError;
		return nullptr;
	}
	MemFreeArr(buff);
#if defined(VERBOSE)
	printf("MySQLTCP %d Sent Prepare Stmt: %s\r\n", cli->GetLocalPort(), sql.v.Ptr());
#endif
//	dt.SetCurrTimeUTC();
//	startTime = dt.ToTicks();
	while (this->cmdResultType == CmdResultType::ProcessingBinary || this->cmdResultType == CmdResultType::BinaryExecuting)
	{
		this->cmdEvt.Wait(10000);
	}
	if (this->cmdResultType == CmdResultType::Error)
	{
		this->cmdBinReader = nullptr;
		reader->EndData();
		reader.Delete();
		this->lastDataError = DB::DBConn::DataError::ExecSQLError;
		return nullptr;
	}
	this->lastDataError = DB::DBConn::DataError::NoError;
	return reader;
}

void Net::MySQLTCPClient::CloseReader(NN<DB::DBReader> r)
{
	while (r->ReadNext())
	{
	}
	while (this->cmdResultType != CmdResultType::ResultEnd && this->cmdResultType != CmdResultType::Error)
	{
		this->cmdEvt.Wait(10000);
	}
	if (this->cmdBinReader == NN<MySQLTCPBinaryReader>::ConvertFrom(r))
	{
		NN<MySQLTCPBinaryReader> reader = NN<MySQLTCPBinaryReader>::ConvertFrom(r);
		Sync::MutexUsage readerMutUsage(this->readerMut);
		this->cmdBinReader = nullptr;
		reader.Delete();
	}
	else if (this->cmdTCPReader == (MySQLTCPReader*)r.Ptr())
	{
		Sync::MutexUsage readerMutUsage(this->readerMut);
		NN<MySQLTCPReader> reader = NN<MySQLTCPReader>::ConvertFrom(r);
		this->cmdTCPReader = nullptr;
		reader.Delete();
	}
}

void Net::MySQLTCPClient::GetLastErrorMsg(NN<Text::StringBuilderUTF8> str)
{
	NN<Text::String> lastError;
	if (this->lastError.SetTo(lastError))
	{
		if (lastError->v[0] == '#')
		{
			str->AppendUTF8Char('[');
			str->AppendC(&lastError->v[1], 5);
			str->AppendUTF8Char(']');
			str->AppendUTF8Char(' ');
			str->AppendC(&lastError->v[6], lastError->leng - 6);
		}
		else
		{
			str->Append(lastError);
		}
	}
}

Bool Net::MySQLTCPClient::IsLastDataError()
{
	return this->lastDataError == DB::DBConn::DataError::ExecSQLError;
}

void Net::MySQLTCPClient::Reconnect()
{
	if (this->cli.NotNull() && this->recvRunning)
	{
		return;
	}
	this->cli.Delete();
	this->recvRunning = false;
	this->recvStarted = false;
	this->mode = ClientMode::Handshake;
	OPTSTR_DEL(this->svrVer);
	this->axisAware = false;
	NN<Net::TCPClient> cli;
	this->cli = cli = this->clif->Create(this->addr, this->port, 15000);
	if (cli->IsConnectError())
	{
		this->cli.Delete();
		this->SetLastError(CSTR("Cannot connect to server"));
	}
	else
	{
		cli->SetNoDelay(true);
		Sync::ThreadUtil::Create(RecvThread, this);
		while (!this->recvStarted)
		{
			Sync::SimpleThread::Sleep(1);
		}
	}
}

Int8 Net::MySQLTCPClient::GetTzQhr() const
{
	return this->tzQhr;
}

void Net::MySQLTCPClient::ForceTzQhr(Int8 tzQhr)
{
	this->tzQhr = tzQhr;
}

Optional<DB::DBTransaction> Net::MySQLTCPClient::BeginTransaction()
{
	if (this->ExecuteNonQuery(CSTR("START TRANSACTION")) != -2)
	{
		return (DB::DBTransaction*)-1;
	}
	return nullptr;
}
void Net::MySQLTCPClient::Commit(NN<DB::DBTransaction> tran)
{
	this->ExecuteNonQuery(CSTR("COMMIT"));
}

void Net::MySQLTCPClient::Rollback(NN<DB::DBTransaction> tran)
{
	this->ExecuteNonQuery(CSTR("ROLLBACK"));
}

UIntOS Net::MySQLTCPClient::QueryTableNames(Text::CString schemaName, NN<Data::ArrayListStringNN> names)
{
	if (schemaName.leng != 0)
		return 0;
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	UIntOS len;
	UIntOS initCnt = names->GetCount();
	NN<DB::DBReader> rdr;
	if (this->ExecuteReader(CSTR("show tables")).SetTo(rdr))
	{
		while (rdr->ReadNext())
		{
			if (rdr->GetStr(0, sbuff, sizeof(sbuff)).SetTo(sptr))
			{
				len = (UIntOS)(sptr - sbuff);
				names->Add(Text::String::New(sbuff, len));
			}
		}
		this->CloseReader(rdr);
	}
	return names->GetCount() - initCnt;
}

Optional<DB::DBReader> Net::MySQLTCPClient::QueryTableData(Text::CString schemaName, Text::CStringNN tableName, Optional<Data::ArrayListStringNN> columnNames, UIntOS ofst, UIntOS maxCnt, Text::CString ordering, Optional<Data::QueryConditions> condition)
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	Text::StringBuilderUTF8 sb;
	Text::CStringNN nns;
	NN<Data::ArrayListStringNN> nncolumnNames;
	NN<Data::QueryConditions> nncondition;
	sb.AppendC(UTF8STRC("select "));
	if (!columnNames.SetTo(nncolumnNames) || nncolumnNames->GetCount() == 0)
	{
		sb.AppendC(UTF8STRC("*"));
	}
	else
	{
		Data::ArrayIterator<NN<Text::String>> it = nncolumnNames->Iterator();
		Bool found = false;
		while (it.HasNext())
		{
			if (found)
				sb.AppendUTF8Char(',');
			sptr = DB::DBUtil::SDBColUTF8(sbuff, it.Next()->v, DB::SQLType::MySQL);
			sb.AppendC(sbuff, (UIntOS)(sptr - sbuff));
			found = true;
		}
	}
	sb.AppendC(UTF8STRC(" from "));
	if (schemaName.SetTo(nns) && nns.leng > 0)
	{
		sptr = DB::DBUtil::SDBColUTF8(sbuff, nns.v, DB::SQLType::MySQL);
		sb.AppendP(sbuff, sptr);
		sb.AppendUTF8Char('.');
	}
	sptr = DB::DBUtil::SDBColUTF8(sbuff, tableName.v, DB::SQLType::MySQL);
	sb.AppendP(sbuff, sptr);
	if (condition.SetTo(nncondition))
	{
		Data::ArrayListNN<Data::Conditions::BooleanObject> cliCond;
		sb.AppendC(UTF8STRC(" where "));
		nncondition->ToWhereClause(sb, DB::SQLType::MySQL, 0, 100, cliCond);
	}
	if (ordering.SetTo(nns) && nns.leng > 0)
	{
		sb.AppendC(UTF8STRC(" order by "));
		sb.Append(nns);
	}
	if (maxCnt > 0)
	{
		sb.AppendC(UTF8STRC(" LIMIT "));
		sb.AppendUIntOS(maxCnt);
	}
	return this->ExecuteReader(sb.ToCString());
}

Bool Net::MySQLTCPClient::ChangeSchema(UnsafeArray<const UTF8Char> schemaName)
{
	UTF8Char sbuff[128];
	UnsafeArray<UTF8Char> sptr2;
	Text::StringBuilderUTF8 sb;
	sb.AppendC(UTF8STRC("use "));
	UIntOS colLen = DB::DBUtil::SDBColUTF8Leng(schemaName, DB::SQLType::MySQL);
	if (colLen > 127)
	{
		UnsafeArray<UTF8Char> sptr = MemAllocArr(UTF8Char, colLen + 1);
		sptr2 = DB::DBUtil::SDBColUTF8(sptr, schemaName, DB::SQLType::MySQL);
		sb.AppendC(sptr, (UIntOS)(sptr2 - sptr));
		MemFreeArr(sptr);
	}
	else
	{
		sptr2 = DB::DBUtil::SDBColUTF8(sbuff, schemaName, DB::SQLType::MySQL);
		sb.AppendC(sbuff, (UIntOS)(sptr2 - sbuff));
	}
	if (this->ExecuteNonQuery(sb.ToCString()) >= 0)
	{
		return true;
	}
	else
	{
		return false;
	}
}

Bool Net::MySQLTCPClient::IsError()
{
	return this->cli.IsNull() || !this->recvRunning;
}

Bool Net::MySQLTCPClient::ServerInfoRecv()
{
	return this->mode >= ClientMode::Authen;
}

Optional<Text::String> Net::MySQLTCPClient::GetServerVer()
{
	return this->svrVer;
}

UInt32 Net::MySQLTCPClient::GetConnId()
{
	return this->connId;
}

UIntOS Net::MySQLTCPClient::GetAuthPluginData(UnsafeArray<UInt8> buff)
{
	MemCopyNO(&buff[0], this->authPluginData, this->authPluginDataSize);
	return this->authPluginDataSize;
}

UInt32 Net::MySQLTCPClient::GetServerCap() const
{
	return this->svrCap;
}

UInt16 Net::MySQLTCPClient::GetServerCS() const
{
	return this->svrCS;
}

void Net::MySQLTCPClient::SetReleaseSSL(Bool releaseSSL)
{
	this->releaseSSL = releaseSSL;
}

Bool Net::MySQLTCPClient::UseUTF8MB4() const
{
	return this->utf8mb4;
}

NN<const Net::SocketUtil::AddressInfo> Net::MySQLTCPClient::GetConnAddr() const
{
	return this->addr;
}

UInt16 Net::MySQLTCPClient::GetConnPort() const
{
	return this->port;
}

Optional<Text::String> Net::MySQLTCPClient::GetConnDB() const
{
	return this->database;
}

NN<Text::String> Net::MySQLTCPClient::GetConnUID() const
{
	return this->userName;
}

NN<Text::String> Net::MySQLTCPClient::GetConnPWD() const
{
	return this->password;
}

UInt16 Net::MySQLTCPClient::GetDefaultPort()
{
	return 3306;
}

Optional<DB::DBTool> Net::MySQLTCPClient::CreateDBTool(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, NN<Text::String> serverName, UInt16 port, Optional<Text::String> dbName, NN<Text::String> uid, NN<Text::String> pwd, NN<IO::LogTool> log, Bool utf8mb4, Text::CString logPrefix)
{
	NN<Net::MySQLTCPClient> conn;
	NN<DB::DBTool> db;
	Net::SocketUtil::AddressInfo addr;
	if (clif->GetSocketFactory()->DNSResolveIP(serverName->ToCString(), addr))
	{
		NEW_CLASSNN(conn, Net::MySQLTCPClient(clif, ssl, addr, port, uid, pwd, dbName, utf8mb4));
		if (conn->IsError() == 0)
		{
			NEW_CLASSNN(db, DB::DBTool(conn, true, log, logPrefix));
			return db;
		}
		else
		{
			if (log->HasHandler())
			{
				Text::StringBuilderUTF8 errMsg;
				errMsg.AppendC(UTF8STRC("DB: Error in connecting to MySQL server: "));
				conn->GetLastErrorMsg(errMsg);
				log->LogMessage(errMsg.ToCString(), IO::LogHandler::LogLevel::Error);
			}
			conn.Delete();
			return nullptr;
		}
	}
	else
	{
		return nullptr;
	}
}

Optional<DB::DBTool> Net::MySQLTCPClient::CreateDBTool(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Text::CStringNN serverName, UInt16 port, Text::CString dbName, Text::CStringNN uid, Text::CStringNN pwd, NN<IO::LogTool> log, Bool utf8mb4, Text::CString logPrefix)
{
	NN<Net::MySQLTCPClient> conn;
	NN<DB::DBTool> db;
	Net::SocketUtil::AddressInfo addr;
	if (clif->GetSocketFactory()->DNSResolveIP(serverName, addr))
	{
		NEW_CLASSNN(conn, Net::MySQLTCPClient(clif, ssl, addr, port, uid, pwd, dbName, utf8mb4));
		if (conn->IsError() == 0)
		{
			NEW_CLASSNN(db, DB::DBTool(conn, true, log, logPrefix));
			return db;
		}
		else
		{
			if (log->HasHandler())
			{
				Text::StringBuilderUTF8 errMsg;
				errMsg.AppendC(UTF8STRC("DB: Error in connecting to MySQL server: "));
				conn->GetLastErrorMsg(errMsg);
				log->LogMessage(errMsg.ToCString(), IO::LogHandler::LogLevel::Error);
			}
			conn.Delete();
			return nullptr;
		}
	}
	else
	{
		return nullptr;
	}
}
