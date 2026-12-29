#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/DateTime.h"
#include "DB/ColDef.h"
#include "DB/DBConn.h"
#include "DB/DBTool.h"
#include "DB/SQLiteFile.h"
#include "IO/FileStream.h"
#include "IO/LogTool.h"
#include "IO/Path.h"
#include "IO/StreamReader.h"
#include "Math/WKBReader.h"
#include "Math/WKTWriter.h"
#include "Text/MyString.h"
#include "Text/MyStringW.h"
#include "Text/StringBuilderUTF8.h"
#include "sqlite3.h"

void DB::SQLiteFile::Init()
{
	sqlite3 *db;
	Int32 ret;
	this->delOnClose = false;
	this->lastErrMsg = nullptr;
	db = 0;
	sqlite3_initialize();
	ret = sqlite3_open_v2((const Char*)fileName->v.Ptr(), &db, SQLITE_OPEN_READWRITE | SQLITE_OPEN_CREATE | SQLITE_OPEN_SHAREDCACHE, 0);
	
	if (SQLITE_OK == ret)
	{
		Text::StringBuilderUTF8 sb;
		this->db = db;
	}
	else
	{
		if (db)
		{
			sqlite3_close(db);
		}
		this->db = 0;
	}
}

DB::SQLiteFile::SQLiteFile(NN<Text::String> fileName) : DB::DBConn(fileName)
{
	this->fileName = fileName->Clone();
	this->Init();
}

DB::SQLiteFile::SQLiteFile(Text::CStringNZ fileName) : DB::DBConn(fileName)
{
	this->fileName = Text::String::New(fileName);
	this->Init();
}

DB::SQLiteFile::~SQLiteFile()
{
	if (this->db.NotNull())
	{
		sqlite3_close((sqlite3*)this->db.p);
		this->db = 0;
	}
	sqlite3_shutdown();
	if (this->delOnClose)
	{
		IO::Path::DeleteFile(this->fileName->ToCString());
	}
	this->fileName->Release();
	OPTSTR_DEL(this->lastErrMsg);
}

DB::SQLType DB::SQLiteFile::GetSQLType() const
{
	return DB::SQLType::SQLite;
}

DB::DBConn::ConnType DB::SQLiteFile::GetConnType() const
{
	return DB::DBConn::ConnType::SQLite;
}

Int8 DB::SQLiteFile::GetTzQhr() const
{
	return Data::DateTimeUtil::GetLocalTzQhr();
}

void DB::SQLiteFile::ForceTzQhr(Int8 tzQhr)
{
	
}

void DB::SQLiteFile::GetConnName(NN<Text::StringBuilderUTF8> sb)
{
	sb->AppendC(UTF8STRC("SQLite:"));
	sb->Append(this->fileName);
}

void DB::SQLiteFile::Close()
{
	if (this->db.NotNull())
	{
		sqlite3_close((sqlite3*)this->db.p);
		this->db = 0;
	}
}

IntOS DB::SQLiteFile::ExecuteNonQuery(Text::CStringZ sql)
{
	IntOS chg = -2;
	if (this->db.NotNull())
	{
		sqlite3_stmt *stmt;
		const char *tmp;
		if (sqlite3_prepare_v2((sqlite3*)this->db.p, (const Char*)sql.v.Ptr(), (Int32)sql.leng + 1, &stmt, &tmp) == SQLITE_OK)
		{
			if (sqlite3_step(stmt) == SQLITE_DONE)
			{
				chg = sqlite3_changes((sqlite3*)this->db.p);
				this->lastDataError = DB::DBConn::DataError::NoError;
			}
			else
			{
				this->lastDataError = DB::DBConn::DataError::ExecSQLError;
				OPTSTR_DEL(this->lastErrMsg);
				this->lastErrMsg = Text::String::NewNotNullSlow((const UTF8Char*)sqlite3_errmsg((sqlite3*)this->db.p));
				chg = -2;
			}
			sqlite3_finalize(stmt);
			return chg;
		}
		else
		{
			OPTSTR_DEL(this->lastErrMsg);
			this->lastErrMsg = Text::String::NewNotNullSlow((const UTF8Char*)sqlite3_errmsg((sqlite3*)this->db.p));
			this->lastDataError = DB::DBConn::DataError::InitSQLError;
			return -2;
		}
	}
	else
	{
		this->lastDataError = DB::DBConn::DataError::ConnError;
		return -2;
	}
}

Optional<DB::DBReader> DB::SQLiteFile::ExecuteReader(Text::CStringZ sql)
{
	if (this->db.NotNull())
	{
		sqlite3_stmt *stmt;
		const char *tmp;
		if (sqlite3_prepare_v2((sqlite3*)this->db.p, (const Char*)sql.v.Ptr(), (Int32)sql.leng + 1, &stmt, &tmp) == SQLITE_OK)
		{
			this->lastDataError = DB::DBConn::DataError::NoError;
			NN<DB::SQLiteReader> r;
			NEW_CLASSNN(r, DB::SQLiteReader(*this, stmt));
			return r;
		}
		else
		{
			this->lastDataError = DB::DBConn::DataError::ExecSQLError;
			OPTSTR_DEL(this->lastErrMsg);
			this->lastErrMsg = Text::String::NewNotNullSlow((const UTF8Char*)sqlite3_errmsg((sqlite3*)this->db.p));
			return nullptr;
		}
	}
	else
	{
		this->lastDataError = DB::DBConn::DataError::ConnError;
		return nullptr;
	}
}

void DB::SQLiteFile::CloseReader(NN<DBReader> r)
{
	DB::SQLiteReader *rdr = (DB::SQLiteReader*)r.Ptr();
	DEL_CLASS(rdr);
}

void DB::SQLiteFile::GetLastErrorMsg(NN<Text::StringBuilderUTF8> str)
{
	NN<Text::String> s;
	if (this->lastErrMsg.SetTo(s))
	{
		str->Append(s);
	}
}

Bool DB::SQLiteFile::IsLastDataError()
{
	return this->lastDataError == DB::DBConn::DataError::ExecSQLError;
}

void DB::SQLiteFile::Reconnect()
{
	sqlite3 *db;
	if (this->db.NotNull())
	{
		sqlite3_close((sqlite3*)this->db.p);
		this->db = 0;
	}

	Int32 ret;
	ret = sqlite3_open((const Char*)this->fileName->v.Ptr(), &db);
	if (SQLITE_OK == ret)
	{
		this->db = db;
	}
}

Optional<DB::DBTransaction> DB::SQLiteFile::BeginTransaction()
{
	if (ExecuteNonQuery(CSTR("begin")) >= -1)
	{
		return (DB::DBTransaction*)-1;
	}
	return nullptr;
}

void DB::SQLiteFile::Commit(NN<DB::DBTransaction> tran)
{
	ExecuteNonQuery(CSTR("end"));
}

void DB::SQLiteFile::Rollback(NN<DB::DBTransaction> tran)
{
	ExecuteNonQuery(CSTR("rollback"));
}

UIntOS DB::SQLiteFile::QueryTableNames(Text::CString schemaName, NN<Data::ArrayListStringNN> names)
{
	if (schemaName.leng > 0)
		return 0;
	UIntOS initCnt = names->GetCount();
	NN<DB::DBReader> r;
	if (ExecuteReader(CSTR("SELECT name FROM sqlite_master WHERE type='table'")).SetTo(r))
	{
		Text::StringBuilderUTF8 sb;
		NN<Text::String> name;
		while (r->ReadNext())
		{
			name = r->GetNewStrBNN(0, sb);
			names->Add(name);
		}
		this->CloseReader(r);
	}
	return names->GetCount() - initCnt;
}

Optional<DB::DBReader> DB::SQLiteFile::QueryTableData(Text::CString schemaName, Text::CStringNZ tableName, Optional<Data::ArrayListStringNN> columnNames, UIntOS ofst, UIntOS maxCnt, Text::CString ordering, Optional<Data::QueryConditions> condition)
{
	Text::StringBuilderUTF8 sb;
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	sb.AppendC(UTF8STRC("select "));
	NN<Data::ArrayListStringNN> nncolumnNames;
	if (!columnNames.SetTo(nncolumnNames) || nncolumnNames->GetCount() == 0)
	{
		sb.AppendC(UTF8STRC("*"));
	}
	else
	{
		Bool found = false;
		Data::ArrayIterator<NN<Text::String>> it = nncolumnNames->Iterator();
		while (it.HasNext())
		{
			if (found) sb.AppendC(UTF8STRC(","));
			sptr = DB::DBUtil::SDBCol(sbuff, it.Next()->ToCString(), DB::SQLType::SQLite);
			sb.Append(CSTRZP(sbuff, sptr));
			found = true;
		}
	}
	sb.AppendC(UTF8STRC(" from "));
	sptr = DB::DBUtil::SDBCol(sbuff, tableName, DB::SQLType::SQLite);
	sb.Append(CSTRZP(sbuff, sptr));
	if (maxCnt > 0)
	{
		sb.AppendC(UTF8STRC(" LIMIT "));
		sb.AppendIntOS((IntOS)maxCnt);
	}
	return ExecuteReader(sb.ToCString());
}

void DB::SQLiteFile::SetDeleteOnClose(Bool delOnClose)
{
	this->delOnClose = delOnClose;
}

Bool DB::SQLiteFile::IsError()
{
	return this->db == 0;
}

NN<Text::String> DB::SQLiteFile::GetFileName()
{
	return this->fileName;
}

void DB::SQLiteReader::UpdateColTypes()
{
	UIntOS i;
	i = this->colCnt;
	while (i-- > 0)
	{
		if (this->colTypes[i] == DB::DBUtil::CT_Unknown)
		{
			int colType = sqlite3_column_type((sqlite3_stmt*)this->hStmt.p, (int)i);
			if (colType == SQLITE_INTEGER)
			{
				this->colTypes[i] = DB::DBUtil::CT_Int32;
			}
			else if (colType == SQLITE_FLOAT)
			{
				this->colTypes[i] = DB::DBUtil::CT_Double;
			}
			else if (colType == SQLITE_TEXT)
			{
				this->colTypes[i] = DB::DBUtil::CT_VarUTF8Char;
			}
			else if (colType == SQLITE_BLOB)
			{
				this->colTypes[i] = DB::DBUtil::CT_Binary;
			}
			else if (colType == SQLITE_NULL)
			{
				this->colTypes[i] = DB::DBUtil::CT_Unknown;
			}
			else
			{
				this->colTypes[i] = DB::DBUtil::CT_Unknown;
			}
		}
	}
}

Optional<Math::Geometry::Vector2D> DB::SQLiteFile::GPGeometryParse(UnsafeArray<const UInt8> buff, UIntOS buffSize)
{
	if (buffSize < 8 || buff[0] != 'G' || buff[1] != 'P')
	{
		return nullptr;
	}

	UIntOS ofst;
	switch ((buff[3] & 0xE) >> 1)
	{
	case 0:
		ofst = 8;
		break;
	case 1:
		ofst = 40;
		break;
	case 2:
		ofst = 56;
		break;
	case 3:
		ofst = 56;
		break;
	case 4:
		ofst = 72;
		break;
	default:
		return nullptr;
	}

	if (buffSize <= ofst)
	{
		return nullptr;
	}
	UInt32 srsId;
	if (buff[3] & 1)
	{
		srsId = ReadLUInt32(&buff[4]);
	}
	else
	{
		srsId = ReadMUInt32(&buff[4]);
	}
	Math::WKBReader reader(srsId);
	return reader.ParseWKB(buff + ofst, buffSize - ofst, 0);
}

Optional<DB::DBTool> DB::SQLiteFile::CreateDBTool(NN<Text::String> fileName, NN<IO::LogTool> log, Text::CString logPrefix)
{
	NN<DB::SQLiteFile> conn;
	NEW_CLASSNN(conn, DB::SQLiteFile(fileName));
	if (conn->IsError())
	{
		conn.Delete();
		return nullptr;
	}
	NN<DB::DBTool> db;
	NEW_CLASSNN(db, DBTool(conn, true, log, logPrefix));
	return db;
}

Optional<DB::DBTool> DB::SQLiteFile::CreateDBTool(Text::CStringNZ fileName, NN<IO::LogTool> log, Text::CString logPrefix)
{
	NN<DB::SQLiteFile> conn;
	NEW_CLASSNN(conn, DB::SQLiteFile(fileName));
	if (conn->IsError())
	{
		conn.Delete();
		return nullptr;
	}
	NN<DB::DBTool> db;
	NEW_CLASSNN(db, DBTool(conn, true, log, logPrefix));
	return db;
}

DB::SQLiteReader::SQLiteReader(NN<DB::SQLiteFile> conn, AnyType hStmt)
{
	UIntOS i;
	this->conn = conn;
	this->hStmt = hStmt;
	this->isFirst = true;
	this->firstResult = (sqlite3_step((sqlite3_stmt*)this->hStmt.p) == SQLITE_ROW);
	this->colCnt = ColCount();
	this->colTypes = MemAllocArr(DB::DBUtil::ColType, this->colCnt);
	i = this->colCnt;
	while (i-- > 0)
	{
		this->colTypes[i] = DB::DBUtil::CT_Unknown;
	}
	this->UpdateColTypes();
}

DB::SQLiteReader::~SQLiteReader()
{
	sqlite3_finalize((sqlite3_stmt*)this->hStmt.p);
	MemFreeArr(this->colTypes);
}

Text::CStringZ DB::SQLiteReader::GetClassName() const
{
	return CSTR("SQLiteReader");
}

Bool DB::SQLiteReader::ReadNext()
{
	if (isFirst)
	{
		this->isFirst = false;
		return this->firstResult;
	}
	Bool ret = sqlite3_step((sqlite3_stmt*)this->hStmt.p) == SQLITE_ROW;
	if (ret)
	{
		this->UpdateColTypes();
	}
	return ret;
}

UIntOS DB::SQLiteReader::ColCount()
{
	return (UIntOS)sqlite3_column_count((sqlite3_stmt*)this->hStmt.p);
}

IntOS DB::SQLiteReader::GetRowChanged()
{
	return -1;
}

Int32 DB::SQLiteReader::GetInt32(UIntOS colIndex)
{
	return sqlite3_column_int((sqlite3_stmt*)this->hStmt.p, (int)colIndex);
}

Int64 DB::SQLiteReader::GetInt64(UIntOS colIndex)
{
	return sqlite3_column_int64((sqlite3_stmt*)this->hStmt.p, (int)colIndex);
}

UnsafeArrayOpt<WChar> DB::SQLiteReader::GetStr(UIntOS colIndex, UnsafeArray<WChar> buff)
{
#if _WCHAR_SIZE == 2
	const void *outp = sqlite3_column_text16((sqlite3_stmt*)this->hStmt.p, (int)colIndex);
	if (outp == 0)
		return nullptr;
	else
		return Text::StrConcat(buff, (const WChar *)outp);
#else
	const void *outp = sqlite3_column_text16((sqlite3_stmt*)this->hStmt.p, (int)colIndex);
	if (outp == 0)
		return nullptr;
	else
	{
		return Text::StrUTF16_UTF32(buff, (const UTF16Char*)outp);
	}
#endif
}

Optional<Text::String> DB::SQLiteReader::GetNewStr(UIntOS colIndex)
{
	if (colIndex >= this->colCnt)
		return nullptr;
	Text::StringBuilderUTF8 sb;
	if (!this->GetStr(colIndex, sb))
		return nullptr;
	return Text::String::New(sb.ToCString());
}

Bool DB::SQLiteReader::GetStr(UIntOS colIndex, NN<Text::StringBuilderUTF8> sb)
{
	if (colIndex >= this->colCnt)
		return false;
	if (this->colTypes[colIndex] == DB::DBUtil::CT_Binary)
	{
		UIntOS len = (UIntOS)sqlite3_column_bytes((sqlite3_stmt*)this->hStmt.p, (int)colIndex);
		if (len > 0)
		{
			const void *data = sqlite3_column_blob((sqlite3_stmt*)this->hStmt.p, (int)colIndex);
			if (data)
			{
				NN<Math::Geometry::Vector2D> vec;
				if (DB::SQLiteFile::GPGeometryParse((const UInt8 *)data, len).SetTo(vec))
				{
					Math::WKTWriter wkt;
					wkt.ToText(sb, vec);
					vec.Delete();
				}
				else
				{
					sb->AppendC(UTF8STRC("0x"));
					sb->AppendHexBuff((const UInt8*)data, len, 0, Text::LineBreakType::None);
				}
				return true;
			}
			else
			{
				return false;
			}
		}
		else
		{
			return false;
		}
	}
	else
	{
		const void *outp = sqlite3_column_text16((sqlite3_stmt*)this->hStmt.p, (int)colIndex);
		if (outp == 0)
			return false;
		else
		{
			NN<Text::String> s = Text::String::NewNotNull((const UTF16Char*)outp);
			sb->Append(s);
			s->Release();
			return true;
		}
	}
}

UnsafeArrayOpt<UTF8Char> DB::SQLiteReader::GetStr(UIntOS colIndex, UnsafeArray<UTF8Char> buff, UIntOS buffSize)
{
	UnsafeArray<const UTF8Char> outp;
	if (!outp.Set(sqlite3_column_text((sqlite3_stmt*)this->hStmt.p, (int)colIndex)))
		return nullptr;
	else
		return Text::StrConcatS(buff, outp, buffSize);
}

Data::Timestamp DB::SQLiteReader::GetTimestamp(UIntOS colIndex)
{
	Text::StringBuilderUTF8 sb;
	if (!GetStr(colIndex, sb))
		return Data::Timestamp(nullptr);
	return Data::Timestamp(sb.ToCString(), Data::DateTimeUtil::GetLocalTzQhr());
}

Data::Date DB::SQLiteReader::GetDate(UIntOS colIndex)
{
	Text::StringBuilderUTF8 sb;
	if (!GetStr(colIndex, sb))
		return Data::Date(nullptr);
	return Data::Date(sb.ToCString());
}

Double DB::SQLiteReader::GetDblOrNAN(UIntOS colIndex)
{
	return sqlite3_column_double((sqlite3_stmt*)this->hStmt.p, (int)colIndex);
}

Bool DB::SQLiteReader::GetBool(UIntOS colIndex)
{
	return GetInt32(colIndex) != 0;
}

UIntOS DB::SQLiteReader::GetBinarySize(UIntOS colIndex)
{
	return (UIntOS)sqlite3_column_bytes((sqlite3_stmt*)this->hStmt.p, (int)colIndex);
}

Optional<Math::Geometry::Vector2D> DB::SQLiteReader::GetVector(UIntOS colIndex)
{
	UIntOS leng = GetBinarySize(colIndex);
	if (leng > 0)
	{
		const void *data = sqlite3_column_blob((sqlite3_stmt*)this->hStmt.p, (int)colIndex);
		if (data)
		{
			return DB::SQLiteFile::GPGeometryParse((const UInt8*)data, leng);
		}
		else
		{
			return nullptr;
		}
	}
	else
	{
		return nullptr;
	}
}

UIntOS DB::SQLiteReader::GetBinary(UIntOS colIndex, UnsafeArray<UInt8> buff)
{
	UIntOS leng = GetBinarySize(colIndex);
	if (leng > 0)
	{
		const void *data = sqlite3_column_blob((sqlite3_stmt*)this->hStmt.p, (int)colIndex);
		if (data)
		{
			MemCopyNO(buff.Ptr(), data, leng);
			return leng;
		}
		else
		{
			return 0;
		}
	}
	else
	{
		return 0;
	}
}

Bool DB::SQLiteReader::GetUUID(UIntOS colIndex, NN<Data::UUID> uuid)
{
	return false;
}

UnsafeArrayOpt<UTF8Char> DB::SQLiteReader::GetName(UIntOS colIndex, UnsafeArray<UTF8Char> buff)
{
	const Char *name = sqlite3_column_name((sqlite3_stmt*)this->hStmt.p, (int)colIndex);
	if (name == 0)
		return nullptr;
	return Text::StrConcat(buff, (const UTF8Char*)name);
}

Bool DB::SQLiteReader::IsNull(UIntOS colIndex)
{
	return sqlite3_column_type((sqlite3_stmt*)this->hStmt.p, (int)colIndex) == SQLITE_NULL;
}

DB::DBUtil::ColType DB::SQLiteReader::GetColType(UIntOS colIndex, OptOut<UIntOS> colSize)
{
	if (colIndex >= this->colCnt)
		return DB::DBUtil::CT_Unknown;
	DB::DBUtil::ColType colType = this->colTypes[colIndex];;
	if (colType == DB::DBUtil::CT_Int32)
	{
		colSize.Set(4);
		return DB::DBUtil::CT_Int32;
	}
	else if (colType == DB::DBUtil::CT_Double)
	{
		colSize.Set(8);
		return DB::DBUtil::CT_Double;
	}
	else if (colType == DB::DBUtil::CT_VarUTF8Char)
	{
		colSize.Set(GetBinarySize(colIndex));
		return DB::DBUtil::CT_VarUTF8Char;
	}
	else if (colType == DB::DBUtil::CT_Binary)
	{
		colSize.Set(GetBinarySize(colIndex));
		return DB::DBUtil::CT_Binary;
	}
	else
	{
		return DB::DBUtil::CT_Unknown;
	}
}

Bool DB::SQLiteReader::GetColDef(UIntOS colIndex, NN<DB::ColDef> colDef)
{
	const Char *name = sqlite3_column_name((sqlite3_stmt*)this->hStmt.p, (int)colIndex);
	UIntOS colSize;
	DB::DBUtil::ColType colType;
	UnsafeArray<const UTF8Char> colName;
	if (!colName.Set((const UTF8Char*)name))
		return false;
	colDef->SetColName(colName);
	colType = GetColType(colIndex, colSize);
	colDef->SetColType(colType);
	colDef->SetColSize(colSize);
	if (colType == DB::DBUtil::CT_Double)
		colDef->SetColDP(10);
	else
		colDef->SetColDP(0);
	colDef->SetNotNull(false);
	colDef->SetPK(false);
	colDef->SetAutoIncNone();
	colDef->SetDefVal(Text::CString(nullptr));
	colDef->SetAttr(Text::CString(nullptr));
	return true;
}
