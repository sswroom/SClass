#ifndef _SM_DATA_FASTSTRINGMAPNN
#define _SM_DATA_FASTSTRINGMAPNN
#include "MyMemory.h"
#include "Crypto/Hash/CRC32RC.h"
#include "Data/ListMapNN.hpp"
#include "Text/MyString.h"
#include "Text/String.h"

namespace Data
{
	template <class T> struct FastStringNNItem
	{
		UInt32 hash;
		NN<Text::String> s;
		NN<T> val;
	};

	template <class T> class FastStringNNKeyIterator
	{
	private:
		UnsafeArray<const FastStringNNItem<T>> arr;
		UIntOS cnt;
	public:
		FastStringNNKeyIterator(UnsafeArray<const FastStringNNItem<T>> arr, UIntOS cnt)
		{
			this->arr = arr;
			this->cnt = cnt;
		}

		Bool HasNext() const
		{
			return this->cnt > 0;
		}

		NN<Text::String> Next()
		{
			this->cnt--;
			NN<Text::String> ret = arr[0].s;
			this->arr++;
			return ret;
		}
	};

	template <class T, Bool IgnoreCase = false> class FastStringMapNN : public ListMapNN<Optional<Text::String>, T>
	{
	private:
		UIntOS capacity;
		UIntOS cnt;
		UnsafeArray<FastStringNNItem<T>> items;
		Crypto::Hash::CRC32RC crc;

		void Insert(UIntOS index, UInt32 hash, NN<Text::String> s, NN<T> val);
	public:
		FastStringMapNN();
		FastStringMapNN(NN<const FastStringMapNN<T, IgnoreCase>> map);
		virtual ~FastStringMapNN();

		virtual UIntOS GetCount() const;
		virtual Optional<T> GetItem(UIntOS index) const;
		virtual NN<T> GetItemNoCheck(UIntOS index) const;
		virtual Optional<Text::String> GetKey(UIntOS index) const;
		virtual IntOS IndexOf(UInt32 hash, UnsafeArray<const UTF8Char> s, UIntOS len) const;
		IntOS IndexOf(NN<Text::String> s) const;
		IntOS IndexOfC(Text::CStringNN s) const;

		virtual Optional<T> Put(Optional<Text::String> key, NN<T> val);
		Optional<T> PutNN(NN<Text::String> key, NN<T> val);
		Optional<T> PutC(Text::CStringNN key, NN<T> val);
		virtual Optional<T> Get(Optional<Text::String> key) const;
		Optional<T> GetNN(NN<Text::String> key) const;
		Optional<T> GetC(Text::CStringNN key) const;
		virtual Optional<T> Remove(Optional<Text::String> key);
		Optional<T> RemoveNN(NN<Text::String> key);
		Optional<T> RemoveC(Text::CStringNN key);
		Optional<T> RemoveAt(UIntOS index);
		virtual Bool IsEmpty() const;
		virtual void Clear();
		FastStringNNKeyIterator<T> KeyIterator() const;
		
		UInt32 CalcHash(UnsafeArray<const UTF8Char> s, UIntOS len) const;
	};

	template <class T, Bool IgnoreCase> void FastStringMapNN<T, IgnoreCase>::Insert(UIntOS index, UInt32 hash, NN<Text::String> s, NN<T> val)
	{
		if (index > this->cnt)
		{
			index = this->cnt;
		}
		if (this->cnt == this->capacity)
		{
			this->capacity = this->capacity << 1;
			UnsafeArray<FastStringNNItem<T>> newItems = MemAllocArr(FastStringNNItem<T>, this->capacity);
			if (index > 0)
			{
				MemCopyNO(newItems.Ptr(), this->items.Ptr(), sizeof(FastStringNNItem<T>) * index);
			}
			newItems[index].hash = hash;
			newItems[index].s = s;
			newItems[index].val = val;
			if (index < this->cnt)
			{
				MemCopyNO(&newItems[index + 1], &this->items[index], sizeof(FastStringNNItem<T>) * (this->cnt - index));
			}
			MemFreeArr(this->items);
			this->items = newItems;
			this->cnt++;
		}
		else
		{
			if (index < this->cnt)
			{
				MemCopyO(&this->items[index + 1], &this->items[index], sizeof(FastStringNNItem<T>) * (this->cnt - index));
			}
			this->items[index].hash = hash;
			this->items[index].s = s;
			this->items[index].val = val;
			this->cnt++;
		}
	}

	template <class T, Bool IgnoreCase> FastStringMapNN<T, IgnoreCase>::FastStringMapNN()
	{
		this->capacity = 64;
		this->cnt = 0;
		this->items = MemAllocArr(FastStringNNItem<T>, this->capacity);
	}

	template <class T, Bool IgnoreCase> FastStringMapNN<T, IgnoreCase>::FastStringMapNN(NN<const FastStringMapNN<T, IgnoreCase>> map)
	{
		this->capacity = map->capacity;
		this->cnt = map->cnt;
		this->items = MemAllocArr(FastStringNNItem<T>, this->capacity);
		UIntOS i = 0;
		UIntOS j = this->cnt;
		while (i < j)
		{
			this->items[i].hash = map->items[i].hash;
			this->items[i].s = map->items[i].s->Clone();
			this->items[i].val = map->items[i].val;
			i++;
		}
	}

	template <class T, Bool IgnoreCase> FastStringMapNN<T, IgnoreCase>::~FastStringMapNN()
	{
		UIntOS i = this->cnt;
		while (i-- > 0)
		{
			this->items[i].s->Release();
		}
		MemFreeArr(this->items);
	}

	template <class T, Bool IgnoreCase> UIntOS FastStringMapNN<T, IgnoreCase>::GetCount() const
	{
		return this->cnt;
	}

	template <class T, Bool IgnoreCase> Optional<T> FastStringMapNN<T, IgnoreCase>::GetItem(UIntOS index) const
	{
		if (index >= this->cnt)
		{
			return nullptr;
		}
		return this->items[index].val;
	}

	template <class T, Bool IgnoreCase> NN<T> FastStringMapNN<T, IgnoreCase>::GetItemNoCheck(UIntOS index) const
	{
		return this->items[index].val;
	}

	template <class T, Bool IgnoreCase> Optional<Text::String> FastStringMapNN<T, IgnoreCase>::GetKey(UIntOS index) const
	{
		if (index >= this->cnt)
		{
			return nullptr;
		}
		return this->items[index].s;
	}

	template <class T, Bool IgnoreCase> IntOS FastStringMapNN<T, IgnoreCase>::IndexOf(UInt32 hash, UnsafeArray<const UTF8Char> s, UIntOS len) const
	{
		IntOS i;
		IntOS j;
		IntOS k;
//		IntOS l;
		i = 0;
		j = (IntOS)this->cnt - 1;
		while (i <= j)
		{
			k = (i + j) >> 1;
			if (this->items[k].hash == hash)
			{
				while (k > 0 && this->items[k - 1].hash == hash)
				{
					k--;
				}
				while (true)
				{
					if (IgnoreCase ? Text::StrEqualsICaseC(this->items[k].s->v, this->items[k].s->leng, s, len) : this->items[k].s->Equals(s, len))
					{
						return k;
					}
					if (++k >= (IntOS)this->cnt || this->items[k].hash != hash)
					{
						return ~k;
					}
				}
/*				l = this->items[k].s->CompareToFast({s, len});
				if (l > 0)
				{
					j = k - 1;
				}
				else if (l < 0)
				{
					i = k + 1;
				}
				else
				{
					return k;
				}*/
/*				if (this->items[k].s->Equals(s, len))
				{
					return k;
				}
				i = k;
				while (i > 0 && this->items[i - 1].hash == hash)
				{
					i--;
					if (this->items[i].s->Equals(s, len))
					{
						return i;
					}
				}
				while (++k < j && this->items[k].hash == hash)
				{
					if (this->items[k].s->Equals(s, len))
					{
						return k;
					}
				}
				return ~k;*/
			}
			else if (this->items[k].hash > hash)
			{
				j = k - 1;
			}
			else
			{
				i = k + 1;
			}
		}
		return -i - 1;
	}

	template <class T, Bool IgnoreCase> IntOS FastStringMapNN<T, IgnoreCase>::IndexOf(NN<Text::String> s) const
	{
		UInt32 hash = this->CalcHash(s->v, s->leng);
		return IndexOf(hash, s->v, s->leng);
	}

	template <class T, Bool IgnoreCase> IntOS FastStringMapNN<T, IgnoreCase>::IndexOfC(Text::CStringNN s) const
	{
		UInt32 hash = this->CalcHash(s.v, s.leng);
		return IndexOf(hash, s.v, s.leng);
	}

	template <class T, Bool IgnoreCase> Optional<T> FastStringMapNN<T, IgnoreCase>::Put(Optional<Text::String> key, NN<T> val)
	{
		return PutNN(Text::String::OrEmpty(key), val);
	}

	template <class T, Bool IgnoreCase> Optional<T> FastStringMapNN<T, IgnoreCase>::PutNN(NN<Text::String> key, NN<T> val)
	{
		UInt32 hash = this->CalcHash(key->v, key->leng);
		IntOS index = this->IndexOf(hash, key->v, key->leng);
		if (index < 0)
		{
			this->Insert((UIntOS)~index, hash, key->Clone(), val);
			return nullptr;
		}
		else
		{
			NN<T> oldVal = this->items[index].val;
			this->items[index].val = val;
			return oldVal;
		}
	}

	template <class T, Bool IgnoreCase> Optional<T> FastStringMapNN<T, IgnoreCase>::PutC(Text::CStringNN key, NN<T> val)
	{
		UInt32 hash = this->CalcHash(key.v, key.leng);
		IntOS index = this->IndexOf(hash, key.v, key.leng);
		if (index < 0)
		{
			this->Insert((UIntOS)~index, hash, Text::String::New(key.v, key.leng), val);
			return nullptr;
		}
		else
		{
			NN<T> oldVal = this->items[index].val;
			this->items[index].val = val;
			return oldVal;
		}
	}

	template <class T, Bool IgnoreCase> Optional<T> FastStringMapNN<T, IgnoreCase>::Get(Optional<Text::String> key) const
	{
		return GetNN(Text::String::OrEmpty(key));
	}

	template <class T, Bool IgnoreCase> Optional<T> FastStringMapNN<T, IgnoreCase>::GetNN(NN<Text::String> key) const
	{
		UInt32 hash = this->CalcHash(key->v, key->leng);
		IntOS index = this->IndexOf(hash, key->v, key->leng);
		if (index >= 0)
		{
			return this->items[index].val;
		}
		return nullptr;
	}

	template <class T, Bool IgnoreCase> Optional<T> FastStringMapNN<T, IgnoreCase>::GetC(Text::CStringNN key) const
	{
		UInt32 hash = this->CalcHash(key.v, key.leng);
		IntOS index = this->IndexOf(hash, key.v, key.leng);
		if (index >= 0)
		{
			return this->items[index].val;
		}
		return nullptr;
	}

	template <class T, Bool IgnoreCase> Optional<T> FastStringMapNN<T, IgnoreCase>::Remove(Optional<Text::String> key)
	{
		return RemoveNN(Text::String::OrEmpty(key));
	}

	template <class T, Bool IgnoreCase> Optional<T> FastStringMapNN<T, IgnoreCase>::RemoveNN(NN<Text::String> key)
	{
		UInt32 hash = this->CalcHash(key->v, key->leng);
		IntOS index = this->IndexOf(hash, key->v, key->leng);
		if (index >= 0)
		{
			NN<T> oldVal = this->items[index].val;
			this->items[index].s->Release();
			this->cnt--;
			if ((UIntOS)index < this->cnt)
			{
				MemCopyO(&this->items[index], &this->items[index + 1], sizeof(FastStringNNItem<T>) * (this->cnt - (UIntOS)index));
			}
			return oldVal;
		}
		return nullptr;
	}

	template <class T, Bool IgnoreCase> Optional<T> FastStringMapNN<T, IgnoreCase>::RemoveC(Text::CStringNN key)
	{
		UInt32 hash = this->CalcHash(key.v, key.leng);
		IntOS index = this->IndexOf(hash, key.v, key.leng);
		if (index >= 0)
		{
			NN<T> oldVal = this->items[index].val;
			this->items[index].s->Release();
			this->cnt--;
			if ((UIntOS)index < this->cnt)
			{
				MemCopyO(&this->items[index], &this->items[index + 1], sizeof(FastStringNNItem<T>) * (this->cnt - (UIntOS)index));
			}
			return oldVal;
		}
		return nullptr;
	}

	template <class T, Bool IgnoreCase> Optional<T> FastStringMapNN<T, IgnoreCase>::RemoveAt(UIntOS index)
	{
		if (index < this->cnt)
		{
			NN<T> oldVal = this->items[index].val;
			this->items[index].s->Release();
			this->cnt--;
			if ((UIntOS)index < this->cnt)
			{
				MemCopyO(&this->items[index], &this->items[index + 1], sizeof(FastStringNNItem<T>) * (this->cnt - (UIntOS)index));
			}
			return oldVal;
		}
		return nullptr;
	}

	template <class T, Bool IgnoreCase> Bool FastStringMapNN<T, IgnoreCase>::IsEmpty() const
	{
		return this->cnt == 0;
	}

	template <class T, Bool IgnoreCase> void FastStringMapNN<T, IgnoreCase>::Clear()
	{
		UIntOS i = this->cnt;
		while (i-- > 0)
		{
			this->items[i].s->Release();
		}
		this->cnt = 0;
	}

	template <class T, Bool IgnoreCase> FastStringNNKeyIterator<T> FastStringMapNN<T, IgnoreCase>::KeyIterator() const
	{
		return FastStringNNKeyIterator<T>(this->items, this->cnt);
	}

	template <class T, Bool IgnoreCase> UInt32 FastStringMapNN<T, IgnoreCase>::CalcHash(UnsafeArray<const UTF8Char> s, UIntOS len) const
	{
		if (IgnoreCase)
		{
			UInt32 hash = 0x811c9dc5;
			while (len-- > 0)
			{
				hash = (hash ^ MyString_StrLowerArr[*s++]) * 16777619;
			}
			return hash;
		}
		return this->crc.CalcDirect(s, len);
	}
}

#endif
