#ifndef _SM_DATA_ARRAYLISTCSTR
#define _SM_DATA_ARRAYLISTCSTR
#include "Data/SortableArrayListObj.hpp"
#include "Text/CString.h"

namespace Data
{
	class ArrayListCStr : public Data::SortableArrayListObj<Text::CStringZ>
	{
	public:
		ArrayListCStr();
		ArrayListCStr(UIntOS capacity);

		virtual NN<Data::ArrayListObj<Text::CStringZ>> Clone() const;
		virtual IntOS Compare(Text::CStringZ obj1, Text::CStringZ obj2) const;
	};
}
#endif
