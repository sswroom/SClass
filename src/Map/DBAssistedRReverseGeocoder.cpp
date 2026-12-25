#include "Stdafx.h"
#include "MyMemory.h"
#include "DB/DBReader.h"
#include "DB/ODBCConn.h"
#include "Map/DBAssistedRReverseGeocoder.h"
#include "Math/Math_C.h"
#include "Sync/MutexUsage.h"

IntOS Map::DBAssistedRReverseGeocoder::GetLangIndex(UInt32 lcid)
{
	IntOS i = 0;
	IntOS j = this->langMaps.GetCount() - 1;
	IntOS k;
	NN<LangMap> langMap;
	while (i <= j)
	{
		k = (i + j) >> 1;
		langMap = this->langMaps.GetItemNoCheck(k);
		if (langMap->lcid > lcid)
		{
			j = k - 1;
		}
		else if (langMap->lcid < lcid)
		{
			i = k + 1;
		}
		else
		{
			return k;
		}
	}
	return -i - 1;
}

Map::DBAssistedRReverseGeocoder::DBAssistedRReverseGeocoder(Text::CStringNN dsn, Text::CString uid, Text::CString pwd, NN<IO::LogTool> log, Optional<IO::Writer> errWriter)
{
	this->conn = DB::ODBCConn::CreateDBTool(dsn, uid, pwd, nullptr, log, CSTR("MAPDB: "));
	this->errWriter = errWriter;
	this->nextCoder = 0;
}

Map::DBAssistedRReverseGeocoder::~DBAssistedRReverseGeocoder()
{
	this->revGeos.DeleteAll();
	NN<LangMap> langMap;
	UIntOS i = this->langMaps.GetCount();
	while (i-- > 0)
	{
		if (this->langMaps.RemoveAt(i).SetTo(langMap))
		{
			MemFreeNN(langMap);
		}
	}
	this->conn.Delete();
}

UnsafeArrayOpt<UTF8Char> Map::DBAssistedRReverseGeocoder::SearchName(UnsafeArray<UTF8Char> buff, UIntOS buffSize, Math::Coord2DDbl pos, UInt32 lcid)
{
	NN<DB::SQLBuilder> sql;
	NN<DB::DBReader> r;
	UnsafeArrayOpt<UTF8Char> sptr = nullptr;
	UnsafeArray<UTF8Char> nnsptr;
	IntOS i;
	Int32 lang;
	NN<DB::DBTool> conn;
	if (!this->conn.SetTo(conn))
		return nullptr;

	i = GetLangIndex(lcid);
	if (i < 0)
		return nullptr;
	lang = this->langMaps.GetItemNoCheck(i)->lang;
	Int32 xind = Double2Int32(pos.x * 5000);
	Int32 yind = Double2Int32(pos.y * 5000);

	Sync::MutexUsage mutUsage(this->mut);
	NEW_CLASSNN(sql, DB::SQLBuilder(conn));
	sql->AppendCmdC(CSTR("select name from mapaddr where lang = "));
	sql->AppendInt32(lang);
	sql->AppendCmdC(CSTR(" and xind = "));
	sql->AppendInt32(xind);
	sql->AppendCmdC(CSTR(" and yind = "));
	sql->AppendInt32(yind);
	if (conn->ExecuteReader(sql->ToCString()).SetTo(r))
	{
		if (r->ReadNext())
		{
			sptr = r->GetStr(0, buff, buffSize);
			conn->CloseReader(r);
			sql.Delete();
			return sptr;
		}
		conn->CloseReader(r);
	}


	i = this->revGeos.GetCount();
	while (i-- > 0)
	{
		sptr = this->revGeos.GetItemNoCheck(this->nextCoder)->SearchName(buff, buffSize, pos, lcid);
		if (sptr.IsNull() || buff[0] == 0)
		{
			this->nextCoder = (this->nextCoder + 1) % this->revGeos.GetCount();
		}
		else 
		{
			break;
		}
	}
	if (sptr.SetTo(nnsptr) && buff[0])
	{
		Data::DateTime dt;
		dt.SetCurrTimeUTC();
		sql->Clear();
		sql->AppendCmdC(CSTR("insert into mapaddr (lang, xind, yind, name, createTime) values ("));
		sql->AppendInt32(lang);
		sql->AppendCmdC(CSTR(", "));
		sql->AppendInt32(xind);
		sql->AppendCmdC(CSTR(", "));
		sql->AppendInt32(yind);
		sql->AppendCmdC(CSTR(", "));
		sql->AppendStrC(CSTRZP(buff, nnsptr));
		sql->AppendCmdC(CSTR(", "));
		sql->AppendDateTime(&dt);
		sql->AppendCmdC(CSTR(")"));
		conn->ExecuteNonQuery(sql->ToCString());

		sql.Delete();
		return sptr;
	}
	else
	{
		sql.Delete();
		return nullptr;
	}
}

UnsafeArrayOpt<UTF8Char> Map::DBAssistedRReverseGeocoder::CacheName(UnsafeArray<UTF8Char> buff, UIntOS buffSize, Math::Coord2DDbl pos, UInt32 lcid)
{
	NN<DB::SQLBuilder> sql;
	NN<DB::DBReader> r;
	UnsafeArrayOpt<UTF8Char> sptr = nullptr;
	UnsafeArray<UTF8Char> nnsptr;
	NN<DB::DBTool> conn;
	IntOS i;
	Int32 lang;
	if (!this->conn.SetTo(conn))
		return nullptr;

	i = GetLangIndex(lcid);
	if (i < 0)
		return nullptr;
	lang = this->langMaps.GetItemNoCheck(i)->lang;
	Int32 xind = Double2Int32(pos.x * 5000);
	Int32 yind = Double2Int32(pos.y * 5000);

	Sync::MutexUsage mutUsage(this->mut);
	NEW_CLASSNN(sql, DB::SQLBuilder(conn));
	sql->AppendCmdC(CSTR("select name from mapaddr where lang = "));
	sql->AppendInt32(lang);
	sql->AppendCmdC(CSTR(" and xind = "));
	sql->AppendInt32(xind);
	sql->AppendCmdC(CSTR(" and yind = "));
	sql->AppendInt32(yind);
	if (conn->ExecuteReader(sql->ToCString()).SetTo(r))
	{
		if (r->ReadNext())
		{
			sptr = r->GetStr(0, buff, buffSize);
			conn->CloseReader(r);
			sql.Delete();
			return sptr;
		}
		conn->CloseReader(r);
	}

	i = this->revGeos.GetCount();
	while (i-- > 0)
	{
		sptr = this->revGeos.GetItemNoCheck(this->nextCoder)->CacheName(buff, buffSize, pos, lcid);
		if (sptr.IsNull() || buff[0] == 0)
		{
			this->nextCoder = (this->nextCoder + 1) % this->revGeos.GetCount();
		}
		else 
		{
			break;
		}
	}
	if (sptr.SetTo(nnsptr) && buff[0])
	{
		Data::DateTime dt;
		dt.SetCurrTimeUTC();
		sql->Clear();
		sql->AppendCmdC(CSTR("insert into mapaddr (lang, xind, yind, name, createTime) values ("));
		sql->AppendInt32(lang);
		sql->AppendCmdC(CSTR(", "));
		sql->AppendInt32(xind);
		sql->AppendCmdC(CSTR(", "));
		sql->AppendInt32(yind);
		sql->AppendCmdC(CSTR(", "));
		sql->AppendStrC(CSTRZP(buff, nnsptr));
		sql->AppendCmdC(CSTR(", "));
		sql->AppendDateTime(&dt);
		sql->AppendCmdC(CSTR(")"));
		conn->ExecuteNonQuery(sql->ToCString());

		sql.Delete();
		return sptr;
	}
	else
	{
		sql.Delete();
		return nullptr;
	}
}

void Map::DBAssistedRReverseGeocoder::AddReverseGeocoder(NN<Map::ReverseGeocoder> revGeo)
{
	if (this->conn.NotNull())
	{
		this->revGeos.Add(revGeo);
	}
	else
	{
		revGeo.Delete();
	}
}

void Map::DBAssistedRReverseGeocoder::AddLangMap(Int32 lcid, Int32 lang)
{
	IntOS index = GetLangIndex(lcid);
	if (index < 0)
	{
		NN<LangMap> langMap = MemAllocNN(LangMap);
		langMap->lcid = lcid;
		langMap->lang = lang;
		this->langMaps.Insert(~index, langMap);
	}
}

Int32 Map::DBAssistedRReverseGeocoder::ToLang(UnsafeArray<const UTF8Char> name)
{
	Char sbuff[4];
	IntOS i = 4;
	while (i-- > 0)
	{
		if ((sbuff[3 - i] = (Char)*name++) == 0)
			break;
	}
	while (i-- > 0)
	{
		sbuff[3 - i] = 0;
	}
	return *(Int32*)sbuff;
}
