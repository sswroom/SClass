#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/Sort/ArtificialQuickSort.h"
#include "DB/DBReader.h"
#include "Map/DBAssistedReverseGeocoderPL.h"
#include "Math/Math_C.h"
#include "Manage/HiResClock.h"
#include "Sync/MutexUsage.h"
#include <stdio.h>

Map::DBAssistedReverseGeocoderPL::AddressComparator::~AddressComparator()
{
}

IntOS Map::DBAssistedReverseGeocoderPL::AddressComparator::Compare(NN<AddressEntry> a, NN<AddressEntry> b) const
{
	if (a->keyx > b->keyx)
	{
		return 1;
	}
	else if (a->keyx < b->keyx)
	{
		return -1;
	}
	else if (a->keyy > b->keyy)
	{
		return 1;
	}
	else if (a->keyy < b->keyy)
	{
		return -1;
	}
	else
	{
		return 0;
	}
}

Map::DBAssistedReverseGeocoderPL::DBAssistedReverseGeocoderPL(NN<DB::DBTool> db, NN<IO::Writer> errWriter)
{
	this->conn = db;
	this->errWriter = errWriter;
	this->nextCoder = 0;

	NN<DB::DBReader> r;
	Manage::HiResClock clk;
	Double t1 = clk.GetTimeDiff();
	if (this->conn->ExecuteReader(CSTR("select lcid, keyx, keyy, address from addrdb")).SetTo(r))// order by lcid, keyx, keyy
	{
		UInt32 lcid;
		Text::String *addr;
		NN<LCIDInfo> lcidInfo;
		NN<AddressEntry> entry;
		Text::StringBuilderUTF8 sb;
		while (r->ReadNext())
		{
			lcid = (UInt32)r->GetInt32(0);
			entry = MemAllocNN(AddressEntry);
			entry->keyx = r->GetInt32(1);
			entry->keyy = r->GetInt32(2);
			sb.ClearStr();
			r->GetStr(3, sb);
			addr = this->strMap.Get(sb.ToCString());
			if (addr == 0)
			{
				NN<Text::String> s = Text::String::New(sb.ToCString());
				addr = s.Ptr();
				this->strMap.Put(s, addr);
			}
			entry->address = addr;
			
			if (!this->lcidMap.Get(lcid).SetTo(lcidInfo))
			{
				NEW_CLASSNN(lcidInfo, LCIDInfo());
				lcidInfo->lcid = lcid;
				this->lcidMap.Put(lcid, lcidInfo);
			}
			lcidInfo->mainList.Add(entry);
		}
		this->conn->CloseReader(r);

		AddressComparator comparator;
		UIntOS i = this->lcidMap.GetCount();
		while (i-- > 0)
		{
			Data::Sort::ArtificialQuickSort::Sort<NN<AddressEntry>>(this->lcidMap.GetItemNoCheck(i)->mainList, comparator);
		}
	}
	printf("Time used = %lf, t1 = %lf\r\n", clk.GetTimeDiff(), t1);
}

Map::DBAssistedReverseGeocoderPL::~DBAssistedReverseGeocoderPL()
{
	UIntOS i;
	UIntOS j;
	NN<LCIDInfo> lcid;
	this->revGeos.DeleteAll();
	this->conn.Delete();
	UnsafeArray<Text::String*> strArr = this->strMap.ToArray(j);
	i = 0;
	while (i < j)
	{
		strArr[i]->Release();
		i++;
	}
	MemFreeArr(strArr);
	i = this->lcidMap.GetCount();
	while (i-- > 0)
	{
		lcid = this->lcidMap.GetItemNoCheck(i);
		lcid->mainList.MemFreeAll();
		lcid.Delete();
	}
}

UnsafeArrayOpt<UTF8Char> Map::DBAssistedReverseGeocoderPL::SearchName(UnsafeArray<UTF8Char> buff, UIntOS buffSize, Math::Coord2DDbl pos, UInt32 lcid)
{
	UnsafeArrayOpt<UTF8Char> sptr = nullptr;
	UnsafeArray<UTF8Char> nnsptr;
	Int32 keyx = Double2Int32(pos.GetLon() * 5000);
	Int32 keyy = Double2Int32(pos.GetLat() * 5000);
	if (keyx == 0 && keyy == 0)
		return nullptr;

	Text::String *addr;
	NN<LCIDInfo> lcidInfo;
	NN<AddressEntry> entry;
	IntOS index;

	Sync::MutexUsage mutUsage(this->mut);
	if (!this->lcidMap.Get(lcid).SetTo(lcidInfo))
	{
		NEW_CLASSNN(lcidInfo, LCIDInfo());
		lcidInfo->lcid = lcid;
		this->lcidMap.Put(lcid, lcidInfo);
	}
	index = AddressIndexOf(lcidInfo->mainList, keyx, keyy);
	if (index >= 0)
	{
		entry = lcidInfo->mainList.GetItemNoCheck((UIntOS)index);
		mutUsage.EndUse();
		return entry->address->ConcatToS(buff, buffSize);
	}

	UIntOS i = this->revGeos.GetCount();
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
		Data::Timestamp ts = Data::Timestamp::UtcNow();
		DB::SQLBuilder sql(this->conn);
		sql.AppendCmdC(CSTR("insert into addrdb (lcid, keyx, keyy, address, addrTime) values ("));
		sql.AppendInt32((Int32)lcid);
		sql.AppendCmdC(CSTR(", "));
		sql.AppendInt32(keyx);
		sql.AppendCmdC(CSTR(", "));
		sql.AppendInt32(keyy);
		sql.AppendCmdC(CSTR(", "));
		sql.AppendStrUTF8(UnsafeArray<const UTF8Char>(buff));
		sql.AppendCmdC(CSTR(", "));
		sql.AppendTS(ts);
		sql.AppendCmdC(CSTR(")"));
		if (this->conn->ExecuteNonQuery(sql.ToCString()) <= 0)
		{
			this->conn->ExecuteNonQuery(sql.ToCString());
		}

		addr = this->strMap.Get(CSTRZP(buff, nnsptr));
		if (addr == 0)
		{
			NN<Text::String> s = Text::String::New(buff, (UIntOS)(nnsptr - buff));
			addr = s.Ptr();
			this->strMap.Put(s, addr);
		}
		entry = MemAllocNN(AddressEntry);
		entry->keyx = keyx;
		entry->keyy = keyy;
		entry->address = addr;
		lcidInfo->mainList.Insert((UIntOS)~index, entry);
		return sptr;
	}
	else
	{
		return nullptr;
	}
}

UnsafeArrayOpt<UTF8Char> Map::DBAssistedReverseGeocoderPL::CacheName(UnsafeArray<UTF8Char> buff, UIntOS buffSize, Math::Coord2DDbl pos, UInt32 lcid)
{
	return this->SearchName(buff, buffSize, pos, lcid);
}

void Map::DBAssistedReverseGeocoderPL::AddReverseGeocoder(NN<Map::ReverseGeocoder> revGeo)
{
	this->revGeos.Add(revGeo);
}

IntOS Map::DBAssistedReverseGeocoderPL::AddressIndexOf(NN<Data::ArrayListNN<AddressEntry>> list, Int32 keyx, Int32 keyy)
{
	IntOS i = 0;
	IntOS j = (IntOS)list->GetCount() - 1;
	IntOS k;
	NN<AddressEntry> entry;
	while (i <= j)
	{
		k = (i + j) >> 1;
		entry = list->GetItemNoCheck((UIntOS)k);
		if (entry->keyx > keyx)
		{
			j = k - 1;
		}
		else if (entry->keyx < keyx)
		{
			i = k + 1;
		}
		else if (entry->keyy > keyy)
		{
			j = k - 1;
		}
		else if (entry->keyy < keyy)
		{
			i = k + 1;
		}
		else
		{
			return k;
		}
	}
	return ~i;
}
