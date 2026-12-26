#include "Stdafx.h"
#include "DB/ColDef.h"
#include "DB/DBReader.h"
#include "DB/SQLBuilder.h"
#include "DB/TDSConn.h"
#include "Math/MSGeography.h"
#include "Math/WKTWriter.h"
#include "Math/Geometry/Vector2D.h"
#include <sybfront.h>
#include <sybdb.h>

#include <stdio.h>
//#define VERBOSE

#define SYBGEOMETRY 240
#define SYBUUID 36

Bool DB::TDSConn::inited = false;

class TDSConnReader : public DB::DBReader
{
private:
	struct ColInfo
	{
		Char *name;
		UnsafeArrayOpt<UInt8> buff;
		Int32 type;
		Int32 size;
		UInt32 buffSize;
		Int32 status;
	};
private:
	DBPROCESS* dbproc;
	Int8 tzQhr;
	Int32 rowsAffected;
	UIntOS nCols;
	UnsafeArrayOpt<ColInfo> cols;
public:
	TDSConnReader(DBPROCESS* dbproc, Int8 tzQhr)
	{
		this->dbproc = dbproc;
		this->tzQhr = tzQhr;
		this->cols = nullptr;
		this->nCols = 0;
		this->rowsAffected = dbcount(dbproc);
		this->NextResult();
	}

	virtual ~TDSConnReader()
	{
		while (true)
		{
			while (this->ReadNext());
			if (!this->NextResult())
				break;
		}
	}

	Bool NextResult()
	{
		UIntOS i;
		UnsafeArray<ColInfo> cols;
		UnsafeArray<UInt8> colBuff;
		if (this->cols.SetTo(cols))
		{
			i = this->nCols;
			while (i-- > 0)
			{
				if (cols[i].buff.SetTo(colBuff))
					MemFreeArr(colBuff);
			}
			MemFreeArr(cols);
			this->cols = nullptr;
		}
		RETCODE ret = dbresults(this->dbproc);
		if (ret == FAIL)
		{
			this->nCols = 0;
			return false;
		}
		else if (ret != NO_MORE_RESULTS)
		{
			this->nCols = (UIntOS)dbnumcols(this->dbproc);
			this->cols = cols = MemAllocArr(ColInfo, this->nCols);
			Int32 c;
			i = 0;
			while (i < this->nCols)
			{
				c = (Int32)i + 1;
				cols[i].name = dbcolname(this->dbproc, c);
				cols[i].type = dbcoltype(this->dbproc, c);
				cols[i].size = dbcollen(this->dbproc, c);
				switch (cols[i].type)
				{
				case SYBCHAR:
				case SYBTEXT:
					cols[i].buffSize = (UInt32)cols[i].size;
					cols[i].buff = nullptr;
//					if (dbbind(this->dbproc, c, NTBSTRINGBIND, (Int32)cols[i].buffSize + 1, cols[i].buff) == FAIL)
//					{
//						printf("TDS: Error in binding char of column %d\r\n", (UInt32)i);
//					}
					break;
				case SYBBIT:
					cols[i].buffSize = 1;
					cols[i].buff = colBuff = MemAllocArr(UInt8, cols[i].buffSize);
					if (dbbind(this->dbproc, c, BITBIND, (Int32)cols[i].buffSize, colBuff.Ptr()) == FAIL)
					{
						printf("TDS: Error in binding bit of column %d\r\n", (UInt32)i);
					}
					break;
				case SYBINT1:
					cols[i].buffSize = 1;
					cols[i].buff = colBuff = MemAllocArr(UInt8, cols[i].buffSize);
					if (dbbind(this->dbproc, c, TINYBIND, (Int32)cols[i].buffSize, colBuff.Ptr()) == FAIL)
					{
						printf("TDS: Error in binding int1 of column %d\r\n", (UInt32)i);
					}
					break;
				case SYBINT2:
					cols[i].buffSize = 2;
					cols[i].buff = colBuff = MemAllocArr(UInt8, cols[i].buffSize);
					if (dbbind(this->dbproc, c, SMALLBIND, (Int32)cols[i].buffSize, colBuff.Ptr()) == FAIL)
					{
						printf("TDS: Error in binding int2 of column %d\r\n", (UInt32)i);
					}
					break;
				case SYBINT4:
					cols[i].buffSize = 4;
					cols[i].buff = colBuff = MemAllocArr(UInt8, cols[i].buffSize);
					if (dbbind(this->dbproc, c, INTBIND, (Int32)cols[i].buffSize, colBuff.Ptr()) == FAIL)
					{
						printf("TDS: Error in binding int4 of column %d\r\n", (UInt32)i);
					}
					break;
				case SYBINT8:
					cols[i].buffSize = 8;
					cols[i].buff = colBuff = MemAllocArr(UInt8, cols[i].buffSize);
					if (dbbind(this->dbproc, c, BIGINTBIND, (Int32)cols[i].buffSize, colBuff.Ptr()) == FAIL)
					{
						printf("TDS: Error in binding int8 of column %d\r\n", (UInt32)i);
					}
					break;
				case SYBREAL:
					cols[i].buffSize = 4;
					cols[i].buff = colBuff = MemAllocArr(UInt8, cols[i].buffSize);
					if (dbbind(this->dbproc, c, REALBIND, (Int32)cols[i].buffSize, colBuff.Ptr()) == FAIL)
					{
						printf("TDS: Error in binding real of column %d\r\n", (UInt32)i);
					}
					break;
				case SYBFLT8:
					cols[i].buffSize = 8;
					cols[i].buff = colBuff = MemAllocArr(UInt8, cols[i].buffSize);
					if (dbbind(this->dbproc, c, FLT8BIND, (Int32)cols[i].buffSize, colBuff.Ptr()) == FAIL)
					{
						printf("TDS: Error in binding float8 of column %d\r\n", (UInt32)i);
					}
					break;
				case SYBDECIMAL:
				case SYBNUMERIC:
					cols[i].buffSize = 8;
					cols[i].buff = colBuff = MemAllocArr(UInt8, cols[i].buffSize);
					if (dbbind(this->dbproc, c, FLT8BIND, (Int32)cols[i].buffSize, colBuff.Ptr()) == FAIL)
					{
						printf("TDS: Error in binding numeric of column %d\r\n", (UInt32)i);
					}
					break;
				case SYBDATETIME:
					cols[i].buffSize = 8;
					cols[i].buff = colBuff = MemAllocArr(UInt8, cols[i].buffSize);
					if (dbbind(this->dbproc, c, DATETIMEBIND, (Int32)cols[i].buffSize, colBuff.Ptr()) == FAIL)
					{
						printf("TDS: Error in binding datetime of column %d\r\n", (UInt32)i);
					}
					break;
#if defined(SYBMSDATE)
				case SYBMSDATE:
				case SYBMSTIME:
				case SYBMSDATETIME2:
					cols[i].buffSize = 16;
					cols[i].buff = colBuff = MemAllocArr(UInt8, cols[i].buffSize);
					if (dbbind(this->dbproc, c, DATETIME2BIND, (Int32)cols[i].buffSize, colBuff.Ptr()) == FAIL)
					{
						printf("TDS: Error in binding msdatetime2 of column %d\r\n", (UInt32)i);
					}
					break;
#endif
				case SYBUUID:
					cols[i].buffSize = 0;
					cols[i].buff = nullptr;
					break;
				case SYBGEOMETRY:
					cols[i].buffSize = 0;
					cols[i].buff = nullptr;
					break;
				case SYBBINARY:
				case SYBIMAGE:
					cols[i].buffSize = 0;
					cols[i].buff = nullptr;
					break;
				default:
#if defined(DBTDS_7_3)
					cols[i].buffSize = (UInt32)dbprcollen(this->dbproc, c);
#else
					cols[i].buffSize = (UInt32)dbdatlen(this->dbproc, c);
#endif
					printf("TDS: Unsupported type %d, use print size %d (%d)\r\n", cols[i].type, cols[i].buffSize, cols[i].size);
					cols[i].buff = colBuff = MemAllocArr(UInt8, cols[i].buffSize + 1);
					if (dbbind(this->dbproc, c, NTBSTRINGBIND, (Int32)cols[i].buffSize + 1, colBuff.Ptr()) == FAIL)
					{
						printf("TDS: Error in binding print string of column %d\r\n", (UInt32)i);
					}
					break;
				}
				if (dbnullbind(this->dbproc, c, &cols[i].status) == FAIL)
				{
					printf("TDS: Error in binding null of column %d\r\n", (UInt32)i);
				}
				i++;
			}
			return true;
		}
		else
		{
			this->nCols = 0;
			return false;
		}
	}

	virtual Text::CStringNN GetClassName() const
	{
		return CSTR("TDSReader");
	}
	
	virtual Bool ReadNext()
	{
		while (true)
		{
			RETCODE ret = dbnextrow(this->dbproc);
			switch (ret)
			{
			case REG_ROW:
				return true;
			case BUF_FULL:
				printf("TDS: nextrow return BUF_FULL\r\n");
				break;
			case NO_MORE_ROWS:
				return false;
			case FAIL:
				printf("TDS: nextrow return FAIL\r\n");
				return false;
			default:
				printf("TDS: nextrow return unknown row code: %d\r\n", ret);
				break;
			}
		}
	}

	virtual UIntOS ColCount()
	{
		return this->nCols;
	}

	virtual IntOS GetRowChanged()
	{
		return this->rowsAffected;
	}

	virtual Int32 GetInt32(UIntOS colIndex)
	{
		Data::VariItem item;
		if (this->GetVariItem(colIndex, item))
			return item.GetAsI32();
		return 0;
	}

	virtual Int64 GetInt64(UIntOS colIndex)
	{
		Data::VariItem item;
		if (this->GetVariItem(colIndex, item))
			return item.GetAsI64();
		return 0;
	}

	virtual UnsafeArrayOpt<WChar> GetStr(UIntOS colIndex, UnsafeArray<WChar> buff)
	{
		return nullptr;
	}

	virtual Bool GetStr(UIntOS colIndex, NN<Text::StringBuilderUTF8> sb)
	{
		UnsafeArray<UInt8> colBuff;
		UnsafeArray<ColInfo> cols;
		if (colIndex > this->nCols || !this->cols.SetTo(cols))
			return false;
		if (cols[colIndex].status == -1)
			return false;
		switch (cols[colIndex].type)
		{
		case SYBTEXT:
		case SYBCHAR:
		{
			UIntOS len = (UInt32)dbdatlen(this->dbproc, (int)colIndex + 1);
			UInt8 *data = dbdata(this->dbproc, (int)colIndex + 1);
			sb->AppendC(data, len);
			return true;
		}
		case SYBBIT:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			sb->AppendU16((colBuff[0] != 0)?1:0);
			return true;
		case SYBINT1:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			sb->AppendI16((Int8)colBuff[0]);
			return true;
		case SYBINT2:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			sb->AppendI16(ReadNInt16(&colBuff[0]));
			return true;
		case SYBINT4:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			sb->AppendI32(ReadNInt32(&colBuff[0]));
			return true;
		case SYBINT8:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			sb->AppendI64(ReadNInt64(&colBuff[0]));
			return true;
		case SYBREAL:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			sb->AppendDouble(ReadLFloat(&colBuff[0]));
			return true;
		case SYBDECIMAL:
		case SYBNUMERIC:
		case SYBFLT8:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			sb->AppendDouble(ReadLDouble(&colBuff[0]));
			return true;
#if defined(SYBMSDATE)
		case SYBMSDATE:
			sb->AppendDate(this->GetDate(colIndex));
			return true;
		case SYBMSTIME:
		case SYBMSDATETIME2:
			sb->AppendTSNoZone(this->GetTimestamp(colIndex));
			return true;
#endif
		case SYBDATETIME:
			sb->AppendTSNoZone(this->GetTimestamp(colIndex));
			return true;
		case SYBGEOMETRY:
			{
				NN<Math::Geometry::Vector2D> vec;
				if (this->GetVector(colIndex).SetTo(vec))
				{
					Math::WKTWriter wkt;
					wkt.ToText(sb, vec);
					vec.Delete();
				}
			}
			return true;
		case SYBUUID:
		{
			Data::UUID uuid;
			this->GetUUID(colIndex, uuid);
			uuid.ToString(sb);
			return true;
		}
		case SYBBINARY:
		case SYBIMAGE:
			return false;
		default:
			printf("TDS: Unsupported type %d to str(sb)\r\n", cols[colIndex].type);
			return false;
		}
	}

	virtual Optional<Text::String> GetNewStr(UIntOS colIndex)
	{
		UTF8Char sbuff[64];
		UnsafeArray<UTF8Char> sptr;
		UnsafeArray<ColInfo> cols;
		UnsafeArray<UInt8> colBuff;
		if (colIndex > this->nCols || !this->cols.SetTo(cols))
			return nullptr;
		if (cols[colIndex].status == -1)
			return nullptr;
		switch (cols[colIndex].type)
		{
		case SYBTEXT:
		case SYBCHAR:
		{
			UIntOS len = (UInt32)dbdatlen(this->dbproc, (int)colIndex + 1);
			UInt8 *data = dbdata(this->dbproc, (int)colIndex + 1);
			return Text::String::New(data, len);
		}
		case SYBBIT:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			return Text::String::New((colBuff[0] != 0)?CSTR("1"):CSTR("0"));
		case SYBINT1:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			sptr = Text::StrInt16(sbuff, (Int8)colBuff[0]);
			return Text::String::NewP(sbuff, sptr);
		case SYBINT2:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			sptr = Text::StrInt16(sbuff, ReadNInt16(&colBuff[0]));
			return Text::String::NewP(sbuff, sptr);
		case SYBINT4:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			sptr = Text::StrInt32(sbuff, ReadNInt32(&colBuff[0]));
			return Text::String::NewP(sbuff, sptr);
		case SYBINT8:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			sptr = Text::StrInt64(sbuff, ReadNInt64(&colBuff[0]));
			return Text::String::NewP(sbuff, sptr);
		case SYBREAL:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			sptr = Text::StrDouble(sbuff, ReadLFloat(&colBuff[0]));
			return Text::String::NewP(sbuff, sptr);
		case SYBDECIMAL:
		case SYBNUMERIC:
		case SYBFLT8:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			sptr = Text::StrDouble(sbuff, ReadLDouble(&colBuff[0]));
			return Text::String::NewP(sbuff, sptr);
#if defined(SYBMSDATE)
		case SYBMSDATE:
		case SYBMSTIME:
		case SYBMSDATETIME2:
#endif
		case SYBDATETIME:
			sptr = this->GetTimestamp(colIndex).ToString(sbuff);
			return Text::String::NewP(sbuff, sptr);
		case SYBGEOMETRY:
			{
				NN<Math::Geometry::Vector2D> vec;
				if (this->GetVector(colIndex).SetTo(vec))
				{
					Text::StringBuilderUTF8 sb;
					Math::WKTWriter wkt;
					wkt.ToText(sb, vec);
					vec.Delete();
					return Text::String::New(sb.ToString(), sb.GetLength());
				}
			}
			return nullptr;
		case SYBUUID:
		{
			Data::UUID uuid;
			this->GetUUID(colIndex, uuid);
			sptr = uuid.ToString(sbuff);
			return Text::String::NewP(sbuff, sptr);
		}
		case SYBBINARY:
		case SYBIMAGE:
			return nullptr;
		default:
			printf("TDS: Unsupported type %d to new str\r\n", cols[colIndex].type);
			return nullptr;
		}
	}

	virtual UnsafeArrayOpt<UTF8Char> GetStr(UIntOS colIndex, UnsafeArray<UTF8Char> buff, UIntOS buffSize)
	{
		UnsafeArray<ColInfo> cols;
		UnsafeArray<UInt8> colBuff;
		if (colIndex > this->nCols || !this->cols.SetTo(cols))
			return nullptr;
		if (cols[colIndex].status == -1)
			return nullptr;
		switch (cols[colIndex].type)
		{
		case SYBTEXT:
		case SYBCHAR:
		{
			UIntOS len = (UInt32)dbdatlen(this->dbproc, (int)colIndex + 1);
			UInt8 *data = dbdata(this->dbproc, (int)colIndex + 1);
			return Text::StrConcatCS(buff, data, len, buffSize);
		}
		case SYBBIT:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			buff[0] = (colBuff[0] != 0)?'1':'0';
			buff[1] = 0;
			return buff + 1;
		case SYBINT1:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			return Text::StrInt16(buff, (Int8)colBuff[0]);
		case SYBINT2:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			return Text::StrInt16(buff, ReadNInt16(&colBuff[0]));
		case SYBINT4:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			return Text::StrInt32(buff, ReadNInt32(&colBuff[0]));
		case SYBINT8:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			return Text::StrInt64(buff, ReadNInt64(&colBuff[0]));
		case SYBREAL:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			return Text::StrDouble(buff, ReadLFloat(&colBuff[0]));
		case SYBDECIMAL:
		case SYBNUMERIC:
		case SYBFLT8:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return nullptr;
			return Text::StrDouble(buff, ReadLDouble(&colBuff[0]));
#if defined(SYBMSDATE)
		case SYBMSDATE:
		case SYBMSTIME:
		case SYBMSDATETIME2:
#endif
		case SYBDATETIME:
			return this->GetTimestamp(colIndex).ToString(buff);
		case SYBUUID:
		{
			Data::UUID uuid;
			this->GetUUID(colIndex, uuid);
			return uuid.ToString(buff);
		}
		case SYBGEOMETRY:
			printf("TDS: Geometry to string not supported\r\n");
			return nullptr;
		case SYBBINARY:
		case SYBIMAGE:
			return nullptr;
		default:
			printf("TDS: Unsupported type %d to str(s)\r\n", cols[colIndex].type);
			return nullptr;
		}
	}

	virtual Data::Timestamp GetTimestamp(UIntOS colIndex)
	{
		UnsafeArray<ColInfo> cols;
		UnsafeArray<UInt8> colBuff;
		if (colIndex >= this->nCols || !this->cols.SetTo(cols) || !cols[colIndex].buff.SetTo(colBuff))
			return nullptr;
		if (cols[colIndex].status == -1)
			return nullptr;
		if (cols[colIndex].type == SYBDATETIME)
		{
			Int64 secs = (-25567 + ReadLInt32(&colBuff[0])) * 86400;
			UInt32 t = ReadLUInt32(&colBuff[4]);
			secs += t / 300;
			t = (t % 300) * 10000000 / 3;
			return Data::Timestamp(Data::TimeInstant(secs - this->tzQhr * 900, t), this->tzQhr);
		}
#if defined(SYBMSDATE)
		else if (cols[colIndex].type == SYBMSDATETIME2 || cols[colIndex].type == SYBMSDATE || cols[colIndex].type == SYBMSTIME || cols[colIndex].type == SYBMSDATETIMEOFFSET)
		{
			DBDATETIMEALL *t = (DBDATETIMEALL *)colBuff.Ptr();
			Int64 secs = (-25567 + t->date) * 86400;
			UInt32 ns = (UInt32)(t->time % 10000000) * 100;
			secs += (Int64)(t->time / 10000000);
			Int8 tzQhr;
			if (t->has_offset)
				tzQhr = (Int8)(t->offset / 15);
			else
				tzQhr = this->tzQhr;
			return Data::Timestamp(Data::TimeInstant(secs - tzQhr * 900, ns), tzQhr);
		}
#endif
		else
		{

			return nullptr;
		}
	}

	virtual Double GetDblOrNAN(UIntOS colIndex)
	{
		Data::VariItem item;
		if (this->GetVariItem(colIndex, item))
			return item.GetAsF64();
		return NAN;
	}

	virtual Bool GetBool(UIntOS colIndex)
	{
		Data::VariItem item;
		if (this->GetVariItem(colIndex, item))
			return item.GetAsBool();
		return 0;
	}

	virtual UIntOS GetBinarySize(UIntOS colIndex)
	{
		UnsafeArray<ColInfo> cols;
		if (colIndex >= this->nCols || !this->cols.SetTo(cols))
			return 0;
		if (cols[colIndex].status == -1)
		{
			return 0;
		}
		if (cols[colIndex].type != SYBBINARY && cols[colIndex].type != SYBIMAGE)
			return 0;
		return (UInt32)dbdatlen(this->dbproc, (int)colIndex + 1);
	}

	virtual UIntOS GetBinary(UIntOS colIndex, UnsafeArray<UInt8> buff)
	{
		UnsafeArray<ColInfo> cols;
		if (colIndex >= this->nCols || !this->cols.SetTo(cols))
			return 0;
		if (cols[colIndex].status == -1)
		{
			return 0;
		}
		if (cols[colIndex].type != SYBBINARY && cols[colIndex].type != SYBIMAGE)
			return 0;
		UIntOS dataSize = (UInt32)dbdatlen(this->dbproc, (int)colIndex + 1);
		UInt8 *buffPtr = dbdata(this->dbproc, (int)colIndex + 1);
		MemCopyNO(buff.Ptr(), buffPtr, dataSize);
		return dataSize;
	}

	virtual Optional<Math::Geometry::Vector2D> GetVector(UIntOS colIndex)
	{
		UnsafeArray<ColInfo> cols;
		if (colIndex >= this->nCols || !this->cols.SetTo(cols))
			return nullptr;
		if (cols[colIndex].status == -1)
		{
			return nullptr;
		}
		if (cols[colIndex].type != SYBGEOMETRY)
			return nullptr;
		UIntOS dataSize = (UInt32)dbdatlen(this->dbproc, (int)colIndex + 1);
		UInt8 *buffPtr = dbdata(this->dbproc, (int)colIndex + 1);
		UInt32 srId;
		return Math::MSGeography::ParseBinary(buffPtr, dataSize, srId);
	}

	virtual Bool GetUUID(UIntOS colIndex, NN<Data::UUID> uuid)
	{
		UnsafeArray<ColInfo> cols;
		if (colIndex >= this->nCols || !this->cols.SetTo(cols))
			return false;
		if (cols[colIndex].status == -1)
		{
			return false;
		}
		if (cols[colIndex].type != SYBUUID)
			return false;
		uuid->SetValue(dbdata(this->dbproc, (int)colIndex + 1));
		return true;
	}

	virtual Bool GetVariItem(UIntOS colIndex, NN<Data::VariItem> item)
	{
		UnsafeArray<ColInfo> cols;
		UnsafeArray<UInt8> colBuff;
		if (colIndex >= this->nCols || !this->cols.SetTo(cols))
			return false;
		if (cols[colIndex].status == -1)
		{
			item->SetNull();
			return true;
		}
		switch (cols[colIndex].type)
		{
		case SYBBIT:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			item->SetBool(colBuff[0] != 0);
			return true;
		case SYBINT1:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			item->SetI8((Int8)colBuff[0]);
			return true;
		case SYBINT2:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			item->SetI16(ReadNInt16(&colBuff[0]));
			return true;
		case SYBINT4:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			item->SetI32(ReadNInt32(&colBuff[0]));
			return true;
		case SYBINT8:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			item->SetI64(ReadNInt64(&colBuff[0]));
			return true;
		case SYBREAL:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			item->SetF32(ReadLFloat(&colBuff[0]));
			return true;
		case SYBDECIMAL:
		case SYBNUMERIC:
		case SYBFLT8:
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			item->SetF64(ReadLDouble(&colBuff[0]));
			return true;
		case SYBDATETIME:
		{
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			Int64 secs = (-25567 + ReadLInt32(&colBuff[0])) * 86400;
			UInt32 t = ReadLUInt32(&colBuff[4]);
			secs += t / 300;
			t = (t % 300) * 10000000 / 3;
			item->SetDate(Data::Timestamp(Data::TimeInstant(secs - this->tzQhr * 900, t), this->tzQhr));
			return true;
		}
#if defined(SYBMSDATE)
		case SYBMSDATE:
		case SYBMSTIME:
		case SYBMSDATETIME2:
		{
			if (!cols[colIndex].buff.SetTo(colBuff))
				return false;
			DBDATETIMEALL *t = (DBDATETIMEALL *)colBuff.Ptr();
			Int64 secs = (-25567 + t->date) * 86400;
			UInt32 ns = (UInt32)(t->time % 10000000) * 100;
			secs += (Int64)(t->time / 10000000);
			Int8 tzQhr;
			if (t->has_offset)
				tzQhr = (Int8)(t->offset / 15);
			else
				tzQhr = this->tzQhr;
			item->SetDate(Data::Timestamp(Data::TimeInstant(secs - tzQhr * 900, ns), tzQhr));
			return true;
		}
#endif
		case SYBTEXT:
		case SYBCHAR:
		{
			UIntOS dataSize = (UInt32)dbdatlen(this->dbproc, (int)colIndex + 1);
			UnsafeArrayOpt<const UInt8> buffPtr = dbdata(this->dbproc, (int)colIndex + 1);
			item->SetStr(buffPtr, dataSize);
			return true;
		}
		case SYBGEOMETRY:
		{
			UIntOS dataSize = (UInt32)dbdatlen(this->dbproc, (int)colIndex + 1);
			UInt8 *buffPtr = dbdata(this->dbproc, (int)colIndex + 1);
			UInt32 srId;
			NN<Math::Geometry::Vector2D> vec;
			if (Math::MSGeography::ParseBinary(buffPtr, dataSize, srId).SetTo(vec))
			{
				item->SetVectorDirect(vec);
				return true;
			}
			return false;
		}
		case SYBBINARY:
		case SYBIMAGE:
		{
			UIntOS dataSize = (UInt32)dbdatlen(this->dbproc, (int)colIndex + 1);
			UInt8 *buffPtr = dbdata(this->dbproc, (int)colIndex + 1);
			item->SetByteArr(buffPtr, dataSize);
			return true;
		}
		case SYBUUID:
		{
			NN<Data::UUID> uuid;
			NEW_CLASSNN(uuid, Data::UUID(dbdata(this->dbproc, (int)colIndex + 1)));
			item->SetUUIDDirect(uuid);
			return true;
		}
		default:
			item->SetNull();
			return true;
		}
	}

	virtual Bool IsNull(UIntOS colIndex)
	{
		UnsafeArray<ColInfo> cols;
		if (colIndex >= this->nCols || !this->cols.SetTo(cols))
			return true;
		return cols[colIndex].status == -1;
	}

	virtual UnsafeArrayOpt<UTF8Char> GetName(UIntOS colIndex, UnsafeArray<UTF8Char> buff)
	{
		UnsafeArray<ColInfo> cols;
		if (colIndex >= this->nCols || !this->cols.SetTo(cols))
			return nullptr;
		return Text::StrConcat(buff, (const UTF8Char*)cols[colIndex].name);
	}

	virtual DB::DBUtil::ColType GetColType(UIntOS colIndex, OptOut<UIntOS> colSize)
	{
		UnsafeArray<ColInfo> cols;
		if (colIndex >= this->nCols || !this->cols.SetTo(cols))
			return DB::DBUtil::ColType::CT_Unknown;
		colSize.Set((UInt32)cols[colIndex].size);
		switch (cols[colIndex].type)
		{
		case SYBBIT:
			return DB::DBUtil::ColType::CT_Bool;
		case SYBINT1:
			return DB::DBUtil::ColType::CT_Byte;
		case SYBINT2:
			return DB::DBUtil::ColType::CT_Int16;
		case SYBINT4:
			return DB::DBUtil::ColType::CT_Int32;
		case SYBINT8:
			return DB::DBUtil::ColType::CT_Int64;
		case SYBDATETIME:
			return DB::DBUtil::ColType::CT_DateTime;
#if defined(SYBMSDATE)
		case SYBMSDATE:
			return DB::DBUtil::ColType::CT_Date;
		case SYBMSTIME:
		case SYBMSDATETIME2:
			return DB::DBUtil::ColType::CT_DateTimeTZ;
#endif
		case SYBREAL:
			return DB::DBUtil::ColType::CT_Float;
		case SYBFLT8:
			return DB::DBUtil::ColType::CT_Double;
		case SYBDECIMAL:
		case SYBNUMERIC:
			return DB::DBUtil::ColType::CT_Decimal;
		case SYBTEXT:
		case SYBCHAR:
			return DB::DBUtil::ColType::CT_VarUTF8Char;
		case SYBGEOMETRY:
			return DB::DBUtil::ColType::CT_Vector;
		case SYBBINARY:
		case SYBIMAGE:
			return DB::DBUtil::ColType::CT_Binary;
		case SYBUUID:
			return DB::DBUtil::ColType::CT_UUID;
		default:
			return DB::DBUtil::ColType::CT_Unknown;
		}
	}

	virtual Bool GetColDef(UIntOS colIndex, NN<DB::ColDef> colDef)
	{
		UnsafeArray<ColInfo> cols;
		if (colIndex >= this->nCols || !this->cols.SetTo(cols))
			return false;
		UnsafeArray<const UTF8Char> colName;
		if (!colName.Set((const UTF8Char*)cols[colIndex].name)) colName.Set((const UTF8Char*)"");
		colDef->SetColName(colName);
		colDef->SetColType(this->GetColType(colIndex, 0));
		colDef->SetColSize((UInt32)cols[colIndex].size);
		return true;
	}
};

struct DB::TDSConn::ClassData
{
	DBPROCESS* dbproc;
	Int8 tzQhr;

	Optional<Text::StringBuilderUTF8> errMsg;
	NN<IO::LogTool> log;
	NN<Text::String> host;
	NN<Text::String> username;
	NN<Text::String> password;
	Optional<Text::String> database;
};

int TDSConnErrHdlr(DBPROCESS * dbproc, int severity, int dberr, int oserr, char *dberrstr, char *oserrstr)
{
#if defined(VERBOSE)
	printf("TDS: Error occurs, severity = %d, dberr = %d, oserr = %d, msg: %s\r\n", severity, dberr, oserr, dberrstr);
#endif
	return INT_CANCEL;
}

int TDSConnMsgHdlr(DBPROCESS * dbproc, DBINT msgno, int msgstate, int severity, char *msgtext, char *srvname, char *proc, int line)
{
	DB::TDSConn *conn = (DB::TDSConn*)dbgetuserdata(dbproc);
	if (severity >= 10)
	{
		conn->SetErrorMessage(msgno, msgtext);
	}
#if defined(VERBOSE)
	printf("TDS: Messages, msgno = %d, msgstate = %d, severity = %d, server = %s, msg: %s\r\n", msgno, msgstate, severity, srvname, msgtext);
#endif
	return INT_CONTINUE;
}

DB::TDSConn::TDSConn(Text::CStringNN serverHost, UInt16 port, Bool encrypt, Text::CString database, Text::CStringNN userName, Text::CStringNN password, NN<IO::LogTool> log, Optional<Text::StringBuilderUTF8> errMsg) : DBConn(serverHost)
{
	if (!inited)
	{
		dbinit();
		dberrhandle(TDSConnErrHdlr);
		dbmsghandle(TDSConnMsgHdlr);
		inited = true;
	}
	this->lastError = nullptr;
	this->sqlType = SQLType::MSSQL;
	this->clsData = MemAllocNN(ClassData);
	this->clsData->dbproc = 0;
	this->clsData->tzQhr = Data::DateTimeUtil::GetLocalTzQhr();
	Text::StringBuilderUTF8 sb;
	sb.Append(serverHost);
	sb.AppendUTF8Char(':');
	sb.AppendU16(port);
	this->clsData->host = Text::String::New(sb.ToCString());
	this->clsData->username = Text::String::New(userName);
	this->clsData->password = Text::String::New(password);
	this->clsData->database = Text::String::NewOrNull(database);
	this->clsData->errMsg = errMsg;
	this->clsData->log = log;
	this->Reconnect();
	if (this->clsData->dbproc != 0)
	{
		NN<DB::DBReader> r;
		if (this->ExecuteReader(CSTR("select SYSDATETIME(), GETUTCDATE()")).SetTo(r))
		{
			if (r->ReadNext())
			{
				Data::Timestamp ts1 = r->GetTimestamp(0);
				Data::Timestamp ts2 = r->GetTimestamp(1);
				this->clsData->tzQhr = (Int8)((ts1.inst.sec + 1 - ts2.inst.sec) / 900);
			}
			this->CloseReader(r);
		}
	}
}

DB::TDSConn::~TDSConn()
{
	this->Close();
	this->clsData->host->Release();
	this->clsData->username->Release();
	this->clsData->password->Release();
	OPTSTR_DEL(this->clsData->database);
	MemFreeNN(this->clsData);
	OPTSTR_DEL(this->lastError);
}

Bool DB::TDSConn::IsConnected() const
{
	return this->clsData->dbproc != 0;
}

NN<Text::String> DB::TDSConn::GetConnHost() const
{
	return this->clsData->host;
}

Optional<Text::String> DB::TDSConn::GetConnDB() const
{
	return this->clsData->database;
}

NN<Text::String> DB::TDSConn::GetConnUID() const
{
	return this->clsData->username;
}

NN<Text::String> DB::TDSConn::GetConnPWD() const
{
	return this->clsData->password;
}

void DB::TDSConn::SetErrorMessage(Int32 msgNo, UnsafeArray<Char> msg)
{
	OPTSTR_DEL(this->lastError);
	this->lastError = Text::String::NewNotNullSlow(UnsafeArray<UTF8Char>::ConvertFrom(msg));
}

DB::SQLType DB::TDSConn::GetSQLType() const
{
	return this->sqlType;
}

DB::DBConn::ConnType DB::TDSConn::GetConnType() const
{
	return DB::DBConn::ConnType::TDSConn;
}

void DB::TDSConn::GetConnName(NN<Text::StringBuilderUTF8> sb)
{
	sb->AppendC(UTF8STRC("TDS:"));
	sb->Append(this->clsData->host);
	sb->AppendUTF8Char(',');
	sb->Append(this->clsData->username);
	NN<Text::String> s;
	if (this->clsData->database.SetTo(s))
	{
		sb->AppendUTF8Char(',');
		sb->Append(s);
	}
}

void DB::TDSConn::Close()
{
	if (this->clsData->dbproc)
	{
		dbclose(this->clsData->dbproc);
		this->clsData->dbproc = 0;
	}
}

IntOS DB::TDSConn::ExecuteNonQuery(Text::CStringNN sql)
{
	NN<DBReader> r;
	if (!this->ExecuteReader(sql).SetTo(r))
		return -2;
	IntOS rows = r->GetRowChanged();
	this->CloseReader(r);
	return rows;
}

Optional<DB::DBReader> DB::TDSConn::ExecuteReader(Text::CStringNN sql)
{
	if (this->clsData->dbproc == 0)
		return nullptr;
	this->cmdMut.Lock();
#if defined(VERBOSE)
	printf("TDS: Execute SQL: %s\r\n", sql.v.Ptr());
#endif
	dbcmd(this->clsData->dbproc, (const Char*)sql.v.Ptr());
	RETCODE ret = dbsqlexec(this->clsData->dbproc);
	if (ret == FAIL)
	{
		this->cmdMut.Unlock();
#if defined(VERBOSE)
		printf("TDS: Execute SQL Error\r\n");
#endif
		return nullptr;
	}
	NN<TDSConnReader> r;
	NEW_CLASSNN(r, TDSConnReader(this->clsData->dbproc, this->clsData->tzQhr));
	return r;
}

void DB::TDSConn::CloseReader(NN<DBReader> r)
{
	TDSConnReader *reader = (TDSConnReader*)r.Ptr();
	DEL_CLASS(reader);
	this->cmdMut.Unlock();
}

void DB::TDSConn::GetLastErrorMsg(NN<Text::StringBuilderUTF8> str)
{
	str->AppendOpt(this->lastError);
}

Bool DB::TDSConn::IsLastDataError()
{
	///////////////////////////////////////
	return false;
}

void DB::TDSConn::Reconnect()
{
	NN<Text::StringBuilderUTF8> errMsg;
	this->Close();
	LOGINREC *login = dblogin();
	if (login == 0)
	{
		if (this->clsData->errMsg.SetTo(errMsg))
			errMsg->AppendC(UTF8STRC("Error in allocating login structure"));
		this->clsData->log->LogMessage(CSTR("TDS: Error in allocating login structure"), IO::LogHandler::LogLevel::Error);
		return;
	}
	DBSETLUSER(login, (const Char*)this->clsData->username->v.Ptr());
	DBSETLPWD(login, (const Char*)this->clsData->password->v.Ptr());
	DBSETLAPP(login, "SSWRTDS");
	DBSETLCHARSET(login, "utf8");
	NN<Text::String> s;
	if (this->clsData->database.SetTo(s))
		DBSETLDBNAME(login, (const Char*)s->v.Ptr());

	this->clsData->dbproc = dbopen(login, (const Char*)this->clsData->host->v.Ptr());
	dbloginfree(login);
	if (this->clsData->dbproc == 0)
	{
		if (this->clsData->errMsg.SetTo(errMsg))
		{
			errMsg->AppendC(UTF8STRC("Error in connecting to "));
			errMsg->Append(this->clsData->host);
		}
		if (this->clsData->log->HasHandler())
		{
			Text::StringBuilderUTF8 sb;
			sb.AppendC(UTF8STRC("TDS: Error in connecting to "));
			sb.Append(this->clsData->host);
			this->clsData->log->LogMessage(sb.ToCString(), IO::LogHandler::LogLevel::Error);
		}
		return;
	}
	dbsetuserdata(this->clsData->dbproc, (BYTE*)this);
}

Int8 DB::TDSConn::GetTzQhr() const
{
	return this->clsData->tzQhr;
}

void DB::TDSConn::ForceTzQhr(Int8 tzQhr)
{
	this->clsData->tzQhr = tzQhr;
}

Optional<DB::DBTransaction> DB::TDSConn::BeginTransaction()
{
	///////////////////////////////////////
	return nullptr;
}

void DB::TDSConn::Commit(NN<DB::DBTransaction> tran)
{
	///////////////////////////////////////
}

void DB::TDSConn::Rollback(NN<DB::DBTransaction> tran)
{
	///////////////////////////////////////
}

UIntOS DB::TDSConn::QueryTableNames(Text::CString schemaName, NN<Data::ArrayListStringNN> names)
{
	if (this->sqlType == DB::SQLType::MSSQL)
	{
		UIntOS ret = 0;
		DB::SQLBuilder sql(DB::SQLType::MSSQL, false, this->GetTzQhr());
		sql.AppendCmdC(CSTR("select TABLE_SCHEMA, TABLE_NAME from INFORMATION_SCHEMA.TABLES where TABLE_TYPE='BASE TABLE' and TABLE_SCHEMA="));
		if (schemaName.leng == 0)
		{
			sql.AppendStr(CSTR("dbo"));
		}
		else
		{
			sql.AppendStrOptC(schemaName);
		}
		NN<DB::DBReader> r;
		if (this->ExecuteReader(sql.ToCString()).SetTo(r))
		{
			Text::StringBuilderUTF8 sb;
			while (r->ReadNext())
			{
				sb.ClearStr();
				if (r->GetStr(1, sb))
				{
					names->Add(Text::String::New(sb.ToCString()));
					ret++;
				}
			}
			this->CloseReader(r);
		}
		return ret;
	}
	return 0;
}

Optional<DB::DBReader> DB::TDSConn::QueryTableData(Text::CString schemaName, Text::CStringNN tableName, Optional<Data::ArrayListStringNN> columnNames, UIntOS ofst, UIntOS maxCnt, Text::CString ordering, Optional<Data::QueryConditions> condition)
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	Text::StringBuilderUTF8 sb;
	NN<Data::ArrayListStringNN> nncolumnNames;
	sb.AppendC(UTF8STRC("select "));
	if (this->sqlType == DB::SQLType::MSSQL || this->sqlType == DB::SQLType::Access)
	{
		if (maxCnt > 0)
		{
			sb.AppendC(UTF8STRC("TOP "));
			sb.AppendUIntOS(maxCnt);
			sb.AppendUTF8Char(' ');
		}
	}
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
				sb.AppendC(UTF8STRC(","));
			sptr = DB::DBUtil::SDBColUTF8(sbuff, it.Next()->v, this->sqlType);
			sb.AppendC(sbuff, (UIntOS)(sptr - sbuff));
			found = true;
		}
	}
	sb.AppendC(UTF8STRC(" from "));
	Text::CStringNN nnschemaName;
	if (schemaName.SetTo(nnschemaName) && schemaName.leng > 0 && DB::DBUtil::HasSchema(this->sqlType))
	{
		sptr = DB::DBUtil::SDBColUTF8(sbuff, nnschemaName.v, this->sqlType);
		sb.AppendP(sbuff, sptr);
		sb.AppendUTF8Char('.');
	}
	sptr = DB::DBUtil::SDBColUTF8(sbuff, tableName.v, this->sqlType);
	sb.AppendP(sbuff, sptr);
	NN<Data::QueryConditions> nncondition;
	if (condition.SetTo(nncondition))
	{
		Data::ArrayListNN<Data::Conditions::BooleanObject> condList;
		sb.AppendC(UTF8STRC(" where "));
		nncondition->ToWhereClause(sb, this->sqlType, this->GetTzQhr(), 100, condList);
	}
	if (this->sqlType == DB::SQLType::SQLite || this->sqlType == DB::SQLType::MySQL)
	{
		if (maxCnt > 0)
		{
			sb.AppendC(UTF8STRC(" LIMIT "));
			sb.AppendUIntOS(maxCnt);
		}
	}
	return this->ExecuteReader(sb.ToCString());
}

Bool DB::TDSConn::IsSupported()
{
	return true;
}