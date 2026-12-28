#ifndef _SM_DATA_ARRAYLISTSTRFAST
#define _SM_DATA_ARRAYLISTSTRFAST
#include "Data/SortableArrayListNN.hpp"
#include "Text/String.h"

namespace Data
{
	class ArrayListStrFast : public Data::SortableArrayListNN<Text::String>
	{
	public:
		ArrayListStrFast();
		ArrayListStrFast(UIntOS capacity);

		virtual NN<Data::ArrayListNN<Text::String>> Clone() const;
		virtual IntOS Compare(NN<Text::String> obj1, NN<Text::String> obj2) const;
		IntOS SortedIndexOf(Text::CStringNZ str) const;
	};
}
#endif
