#ifndef _SM_DATA_ARRAYLISTCSTRFAST
#define _SM_DATA_ARRAYLISTCSTRFAST
#include "Data/SortableArrayListObj.hpp"
#include "Text/CString.h"

namespace Data
{
	class ArrayListCStrFast : public Data::SortableArrayListObj<Text::CStringZ>
	{
	public:
		ArrayListCStrFast();
		ArrayListCStrFast(UIntOS capacity);

		virtual NN<Data::ArrayListObj<Text::CStringZ>> Clone() const;
		virtual IntOS Compare(Text::CStringZ obj1, Text::CStringZ obj2) const;
	};
}
#endif
