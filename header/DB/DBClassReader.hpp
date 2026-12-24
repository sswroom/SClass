#ifndef _SM_DB_DBCLASSREADER
#define _SM_DB_DBCLASSREADER
#include "Data/NamedClass.hpp"
#include "Data/StringMapNative.hpp"
#include "DB/DBReader.h"

namespace DB
{
	template <class T> class DBClassReader
	{
	private:
		NN<DB::DBReader> reader;
		NN<Data::NamedClass<T>> cls;
		UnsafeArrayOpt<UIntOS> colIndex;

	public:
		DBClassReader(NN<DB::DBReader> reader, NN<Data::NamedClass<T>> cls);
		~DBClassReader();

		Bool IsError();
		Optional<T> ReadNext();
		Bool ReadNext(NN<T> obj);
		Bool ReadAll(NN<Data::ArrayListNN<T>> outList);
	};


	template <class T> DBClassReader<T>::DBClassReader(NN<DB::DBReader> reader, NN<Data::NamedClass<T>> cls)
	{
		this->reader = reader;
		this->cls = cls;
		this->colIndex = nullptr;

		UTF8Char sbuff[256];
		UTF8Char sbuff2[256];
		UnsafeArray<UTF8Char> sptr;
		Data::StringMapNative<UIntOS> colMap2;
		Bool clsValid = true;
		UIntOS i = 0;
		UIntOS j = this->reader->ColCount();
		while (i < j)
		{
			this->reader->GetName(i, sbuff);
			sptr = DB::DBUtil::DB2FieldName(sbuff2, sbuff);
			colMap2.Put(CSTRZP(sbuff2, sptr), i);

			i++;
		}

		i = 0;
		j = cls->GetFieldCount();
		while (i < j)
		{
			if (!colMap2.ContainsKey(cls->GetFieldName(i).OrNull()))
			{
				clsValid = false;
			}
			i++;
		}

		if (!clsValid)
		{
			return;
		}

		UnsafeArray<UIntOS> colIndex;
		this->colIndex = colIndex = MemAllocArr(UIntOS, j);
		i = 0;
		while (i < j)
		{
			colIndex[i] = colMap2.Get(cls->GetFieldName(i).OrNull());
			i++;
		}
	}

	template <class T> DBClassReader<T>::~DBClassReader()
	{
		UnsafeArray<UIntOS> colIndex;
		if (this->colIndex.SetTo(colIndex))
		{
			MemFreeArr(colIndex);
			this->colIndex = nullptr;
		}
	}

	template <class T> Bool DBClassReader<T>::IsError()
	{
		return this->colIndex.IsNull();
	}

	template <class T> Optional<T> DBClassReader<T>::ReadNext()
	{
		UnsafeArray<UIntOS> colIndex;
		if (this->colIndex.SetTo(colIndex) && this->reader->ReadNext())
		{
			NN<T> o = this->cls->CreateObject();
			Data::VariItem item;
			UIntOS i = 0;
			UIntOS j = this->cls->GetFieldCount();
			while (i < j)
			{
				this->reader->GetVariItem(colIndex[i], item);
				this->cls->SetFieldClearItem(o, i, item);
				i++;
			}
			return o;
		}
		return nullptr;
	}

	template <class T> Bool DBClassReader<T>::ReadNext(NN<T> obj)
	{
		UnsafeArray<UIntOS> colIndex;
		if (this->colIndex.SetTo(colIndex) && this->reader->ReadNext())
		{
			Data::VariItem item;
			UIntOS i = 0;
			UIntOS j = this->cls->GetFieldCount();
			while (i < j)
			{
				this->reader->GetVariItem(colIndex[i], item);
				this->cls->SetFieldClearItem(obj, i, item);
				i++;
			}
			return true;
		}
		return false;
	}

	template <class T> Bool DBClassReader<T>::ReadAll(NN<Data::ArrayListNN<T>> outList)
	{
		if (this->colIndex.NotNull())
		{
			NN<T> o;
			while (this->ReadNext().SetTo(o))
			{
				outList->Add(o);
			}
			return true;
		}
		return false;
	}
}
#endif
