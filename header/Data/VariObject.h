#ifndef _SM_DATA_VARIOBJECT
#define _SM_DATA_VARIOBJECT
//#include "Data/BTreeUTF8Map.hpp"
#include "Data/Class.h"
#include "Data/StringMapObj.hpp"
#include "Data/VariItem.h"

namespace Data
{
	class VariObject
	{
	public:
		enum class NameType
		{
			Database,
			Field
		};
	private:
		Data::StringMapObj<Data::VariItem*> items;
		NameType nameType;

		void SetItem(Text::CStringNZ name, NN<Data::VariItem> item) { if (item.Set(this->items.Put(name, item.Ptr()))) item.Delete(); }
	public:
		VariObject(NameType nameType) { this->nameType = nameType; }
		~VariObject();

		NameType GetNameType() const { return this->nameType; }
		Bool HasItem(Text::CStringNZ name) const { return this->items.Get(name) != 0; }
		Optional<Data::VariItem> GetItem(Text::CStringNZ name) const { return this->items.Get(name); }
		void SetItemNull(Text::CStringNZ name) { this->SetItem(name, Data::VariItem::NewNull()); }
		void SetItemStr(Text::CStringNZ name, UnsafeArrayOpt<const UTF8Char> str) { this->SetItem(name, Data::VariItem::NewStrSlow(str)); }
		void SetItemStr(Text::CStringNZ name, Optional<Text::String> str) { this->SetItem(name, Data::VariItem::NewStr(str)); }
		void SetItemDateTime(Text::CStringNZ name, Data::DateTime *dt) { this->SetItem(name, Data::VariItem::NewDateTime(dt)); }
		void SetItemTS(Text::CStringNZ name, const Data::Timestamp &ts) { this->SetItem(name, Data::VariItem::NewTS(ts)); }
		void SetItemF32(Text::CStringNZ name, Single val) { this->SetItem(name, Data::VariItem::NewF32(val)); }
		void SetItemF64(Text::CStringNZ name, Double val) { this->SetItem(name, Data::VariItem::NewF64(val)); }
		void SetItemI8(Text::CStringNZ name, Int8 val) { this->SetItem(name, Data::VariItem::NewI8(val)); }
		void SetItemU8(Text::CStringNZ name, UInt8 val) { this->SetItem(name, Data::VariItem::NewU8(val)); }
		void SetItemI16(Text::CStringNZ name, Int16 val) { this->SetItem(name, Data::VariItem::NewI16(val)); }
		void SetItemU16(Text::CStringNZ name, UInt16 val) { this->SetItem(name, Data::VariItem::NewU16(val)); }
		void SetItemI32(Text::CStringNZ name, Int32 val) { this->SetItem(name, Data::VariItem::NewI32(val)); }
		void SetItemU32(Text::CStringNZ name, UInt32 val) { this->SetItem(name, Data::VariItem::NewU32(val)); }
		void SetItemI64(Text::CStringNZ name, Int64 val) { this->SetItem(name, Data::VariItem::NewI64(val)); }
		void SetItemU64(Text::CStringNZ name, UInt64 val) { this->SetItem(name, Data::VariItem::NewU64(val)); }
		void SetItemBool(Text::CStringNZ name, Bool val) { this->SetItem(name, Data::VariItem::NewBool(val)); }
		void SetItemByteArray(Text::CStringNZ name, UnsafeArrayOpt<const UInt8> arr, UIntOS cnt) { this->SetItem(name, Data::VariItem::NewByteArr(arr, cnt)); }
		void SetItemVector(Text::CStringNZ name, Optional<Math::Geometry::Vector2D> vec) { this->SetItem(name, Data::VariItem::NewVector(vec)); }
		void SetItemUUID(Text::CStringNZ name, Data::UUID *uuid) { this->SetItem(name, Data::VariItem::NewUUID(uuid)); }
		void SetItemVectorDirect(Text::CStringNZ name, Optional<Math::Geometry::Vector2D> vec) { this->SetItem(name, Data::VariItem::NewVectorDirect(vec)); }
		void SetItemUUIDDirect(Text::CStringNZ name, Data::UUID *uuid) { this->SetItem(name, Data::VariItem::NewUUIDDirect(uuid)); }

		void ToString(NN<Text::StringBuilderUTF8> sb) const;
		NN<Class> CreateClass() const;
	};
}
#endif
