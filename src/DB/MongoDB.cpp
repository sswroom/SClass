#include "Stdafx.h"
#include "MyMemory.h"
#include "DB/ColDef.h"
#include "DB/MongoDB.h"
#include "DB/TableDef.h"
#include "Sync/Interlocked.h"
#include "Text/MyString.h"
#include "Text/MyStringW.h"
#include "Text/TextBinEnc/URIEncoding.h"

#if defined(__FreeBSD__) || defined(CPU_X86_32) || (defined(__GNUC__) && __GNUC__ <= 6)
#include <bson.h>
#include <mongoc.h>
#if !MONGOC_CHECK_VERSION(1, 9, 0)
#define mongoc_database_get_collection_names_with_opts(a, b, c) mongoc_database_get_collection_names(a, c)
#define mongoc_client_get_database_names_with_opts(a, b, c) mongoc_client_get_database_names(a, c)
#endif
#if !MONGOC_CHECK_VERSION(1, 5, 0)
#define mongoc_collection_find_with_opts(a, b, c, d) mongoc_collection_find(a, MONGOC_QUERY_NONE, 0, 0, 0, b, 0, d)
#endif
#if !BSON_CHECK_VERSION(1, 7, 0)
#define bson_as_canonical_extended_json(a, b) bson_as_json(a, b)
#endif
#else
#include <bson/bson.h>
#include <mongoc/mongoc.h>
#endif

Int32 DB::MongoDB::initCnt = 0;

DB::MongoDB::MongoDB(Text::CStringNZ url, Text::CString database, Optional<IO::LogTool> log) : DB::ReadingDB(url)
{
	mongoc_client_t *client;
	this->log = log;
	this->errorMsg = nullptr;
	if (Sync::Interlocked::IncrementI32(initCnt) == 1)
	{
		mongoc_init();
	}
	client = mongoc_client_new((const Char*)this->sourceName->v.Ptr());
	this->client = client;
	this->database = Text::String::NewOrNull(database);
}

DB::MongoDB::~MongoDB()
{
	if (this->client)
	{
		mongoc_client_destroy((mongoc_client_t*)this->client);
	}
	OPTSTR_DEL(this->database);
	if (Sync::Interlocked::DecrementI32(initCnt) == 0)
	{
		mongoc_cleanup();
	}
}

UIntOS DB::MongoDB::QueryTableNames(Text::CString schemaName, NN<Data::ArrayListStringNN> names)
{
	NN<Text::String> database;
	if (!this->database.SetTo(database) || this->client == 0 || schemaName.leng != 0)
		return 0;

	UIntOS initCnt = names->GetCount();
	bson_error_t error;
	mongoc_database_t *db = mongoc_client_get_database((mongoc_client_t*)this->client, (const Char*)database->v.Ptr());
	char **strv;
	strv = mongoc_database_get_collection_names_with_opts(db, 0, &error);
	OPTSTR_DEL(this->errorMsg);
	if (strv == 0)
	{
		this->errorMsg = Text::String::NewNotNullSlow((const UTF8Char*)error.message);
	}
	else
	{
		IntOS i = 0;
		while (strv[i])
		{
			names->Add(Text::String::NewNotNullSlow((const UTF8Char*)strv[i]));
			i++;
		}
		bson_strfreev(strv);
	}		
	mongoc_database_destroy(db);
	return names->GetCount() - initCnt;
}

Optional<DB::DBReader> DB::MongoDB::QueryTableData(Text::CString schemaName, Text::CStringNZ tableName, Optional<Data::ArrayListStringNN> columNames, UIntOS ofst, UIntOS maxCnt, Text::CString ordering, Optional<Data::QueryConditions> condition)
{
	NN<Text::String> database;
	if (this->database.SetTo(database) && this->client)
	{
		Text::StringBuilderUTF8 sb(tableName);
		mongoc_collection_t *coll = mongoc_client_get_collection((mongoc_client_t*)this->client, (const Char*)database->v.Ptr(), (const Char*)sb.v.Ptr());
		if (coll)
		{
			NN<DB::MongoDBReader> reader;
			NEW_CLASSNN(reader, DB::MongoDBReader(*this, coll));
			return reader;
		}
	}
	return nullptr;
}

Optional<DB::TableDef> DB::MongoDB::GetTableDef(Text::CString schemaName, Text::CStringNZ tableName)
{
	NN<DB::ColDef> colDef;
	NN<DB::TableDef> tab;
	NEW_CLASSNN(tab, DB::TableDef(schemaName, tableName));
	NEW_CLASSNN(colDef, DB::ColDef(CSTR("Data")));
	colDef->SetColType(DB::DBUtil::CT_VarUTF8Char);
	colDef->SetColSize(65536);
	colDef->SetColDP(0);
	colDef->SetDefVal(Text::CString(nullptr));
	colDef->SetAttr(Text::CString(nullptr));
	colDef->SetAutoIncNone();
	colDef->SetNotNull(true);
	colDef->SetPK(false);
	tab->AddCol(colDef);
	return tab;
}

void DB::MongoDB::CloseReader(NN<DBReader> r)
{
	DB::MongoDBReader *reader = (DB::MongoDBReader*)r.Ptr();
	DEL_CLASS(reader);
}

void DB::MongoDB::GetLastErrorMsg(NN<Text::StringBuilderUTF8> str)
{
	str->AppendOpt(this->errorMsg);
}

void DB::MongoDB::Reconnect()
{

}

Int8 DB::MongoDB::GetTzQhr() const
{
	return 0;
}

void DB::MongoDB::ForceTzQhr(Int8 tzQhr)
{
}

UIntOS DB::MongoDB::GetDatabaseNames(NN<Data::ArrayListStringNN> names)
{
	bson_error_t error;
	OPTSTR_DEL(this->errorMsg);
	if (this->client == 0)
		return 0;
	char **strv = mongoc_client_get_database_names_with_opts((mongoc_client_t*)this->client, 0, &error);
	if (strv == 0)
	{
		this->errorMsg = Text::String::NewNotNullSlow((const UTF8Char*)error.message);
		return 0;
	}
	else
	{
		UIntOS i = 0;
		while (strv[i])
		{
			names->Add(Text::String::NewNotNullSlow((const UTF8Char*)strv[i]));
			i++;
		}
		bson_strfreev(strv);
		return i;
	}
}

void DB::MongoDB::FreeDatabaseNames(NN<Data::ArrayListStringNN> names)
{
	UIntOS i = names->GetCount();
	while (i-- > 0)
	{
		OPTSTR_DEL(names->GetItem(i));
	}
	names->Clear();
}

void DB::MongoDB::BuildURL(NN<Text::StringBuilderUTF8> out, Text::CString userName, Text::CString password, Text::CStringNZ host, UInt16 port)
{
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	out->AppendC(UTF8STRC("mongodb://"));
	Text::CStringZ nns;
	if (userName.SetTo(nns))
	{
		sptr = Text::TextBinEnc::URIEncoding::URIEncode(sbuff, nns);
		out->AppendC(sbuff, (UIntOS)(sptr - sbuff));
		if (password.SetTo(nns))
		{
			out->AppendUTF8Char(':');
			sptr = Text::TextBinEnc::URIEncoding::URIEncode(sbuff, nns);
			out->AppendC(sbuff, (UIntOS)(sptr - sbuff));
		}
		out->AppendUTF8Char('@');
	}
	out->Append(host);
	out->AppendUTF8Char(':');
	out->AppendU16(port);
}

DB::MongoDBReader::MongoDBReader(NN<MongoDB> conn, void *coll)
{
	this->conn = conn;
	this->coll = coll;
	this->query = bson_new();
	this->cursor = mongoc_collection_find_with_opts((mongoc_collection_t*)this->coll, (bson_t*)this->query, 0, 0);
	this->doc = 0;
}

DB::MongoDBReader::~MongoDBReader()
{
	if (this->cursor)
	{
		mongoc_cursor_destroy((mongoc_cursor_t*)this->cursor);
	}
	if (this->query)
	{
		bson_destroy((bson_t*)this->query);
	}
	if (this->coll)
	{
		mongoc_collection_destroy((mongoc_collection_t*)this->coll);
	}
}

Text::CStringZ DB::MongoDBReader::GetClassName() const
{
	return CSTR("MongoDBReader");
}

Bool DB::MongoDBReader::ReadNext()
{
	const bson_t *doc;
	if (mongoc_cursor_next((mongoc_cursor_t*)this->cursor, &doc))
	{
		this->doc = doc;
		return true;
	}
	this->doc = 0;
	return false;
}

Int32 DB::MongoDBReader::GetInt32(UIntOS colIndex)
{
	return 0;
}

Int64 DB::MongoDBReader::GetInt64(UIntOS colIndex)
{
	return 0;
}

UnsafeArrayOpt<WChar> DB::MongoDBReader::GetStr(UIntOS colIndex, UnsafeArray<WChar> buff)
{
	if (colIndex != 0)
		return nullptr;
	if (this->doc)
	{
		char *str = bson_as_canonical_extended_json((const bson_t*)this->doc, 0);
		buff = Text::StrUTF8_WChar(buff, (const UTF8Char*)str, 0);
		bson_free(str);
		return buff;
	}
	else
	{
		return nullptr;
	}
}

Bool DB::MongoDBReader::GetStr(UIntOS colIndex, NN<Text::StringBuilderUTF8> sb)
{
	if (colIndex != 0)
		return false;
	if (this->doc)
	{
		char *str = bson_as_canonical_extended_json((const bson_t*)this->doc, 0);
		sb->AppendSlow((const UTF8Char*)str);
		bson_free(str);
		return true;
	}
	else
	{
		return false;
	}
}

Optional<Text::String> DB::MongoDBReader::GetNewStr(UIntOS colIndex)
{
	if (colIndex != 0)
		return nullptr;
	if (this->doc)
	{
		char *str = bson_as_canonical_extended_json((const bson_t*)this->doc, 0);
		NN<Text::String> ret = Text::String::NewNotNullSlow((const UTF8Char*)str);
		bson_free(str);
		return ret;
	}
	else
	{
		return nullptr;
	}
}

UnsafeArrayOpt<UTF8Char> DB::MongoDBReader::GetStr(UIntOS colIndex, UnsafeArray<UTF8Char> buff, UIntOS buffSize)
{
	if (colIndex != 0)
		return nullptr;
	if (this->doc)
	{
		char *str = bson_as_canonical_extended_json((const bson_t*)this->doc, 0);
		buff = Text::StrConcatS(buff, (const UTF8Char*)str, buffSize);
		bson_free(str);
		return buff;
	}
	else
	{
		return nullptr;
	}
}

Data::Timestamp DB::MongoDBReader::GetTimestamp(UIntOS colIndex)
{
	return Data::Timestamp(nullptr);
}

Double DB::MongoDBReader::GetDblOrNAN(UIntOS colIndex)
{
	return NAN;
}

Bool DB::MongoDBReader::GetBool(UIntOS colIndex)
{
	return 0;
}

UIntOS DB::MongoDBReader::GetBinarySize(UIntOS colIndex)
{
	return 0;
}

UIntOS DB::MongoDBReader::GetBinary(UIntOS colIndex, UnsafeArray<UInt8> buff)
{
	return 0;
}

Optional<Math::Geometry::Vector2D> DB::MongoDBReader::GetVector(UIntOS colIndex)
{
	return nullptr;
}

Bool DB::MongoDBReader::GetUUID(UIntOS colIndex, NN<Data::UUID> uuid)
{
	return false;
}

UIntOS DB::MongoDBReader::ColCount()
{
	return 1;
}

IntOS DB::MongoDBReader::GetRowChanged()
{
	return 0;
}

UnsafeArrayOpt<UTF8Char> DB::MongoDBReader::GetName(UIntOS colIndex, UnsafeArray<UTF8Char> buff)
{
	if (colIndex != 0)
		return nullptr;
	return Text::StrConcatC(buff, UTF8STRC("Data"));
}

Bool DB::MongoDBReader::IsNull(UIntOS colIndex)
{
	if (colIndex != 0)
		return true;
	return false;
}

DB::DBUtil::ColType DB::MongoDBReader::GetColType(UIntOS colIndex, OptOut<UIntOS> colSize)
{
	if (colIndex != 0)
		return DB::DBUtil::CT_Unknown;
	colSize.Set(0xffffffff);
	return DB::DBUtil::CT_VarUTF8Char;
}

Bool DB::MongoDBReader::GetColDef(UIntOS colIndex, NN<DB::ColDef> colDef)
{
	if (colIndex != 0)
		return false;
	colDef->SetColName(CSTR("Data"));
	colDef->SetColType(DB::DBUtil::CT_VarUTF8Char);
	colDef->SetColSize(65536);
	colDef->SetColDP(0);
	colDef->SetDefVal(Text::CString(nullptr));
	colDef->SetAttr(Text::CString(nullptr));
	colDef->SetAutoIncNone();
	colDef->SetNotNull(true);
	colDef->SetPK(false);
	return true;
}
