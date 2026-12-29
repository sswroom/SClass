#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/ArrayListCStrFast.h"
#include "Text/MyString.h"

Data::ArrayListCStrFast::ArrayListCStrFast() : Data::SortableArrayListObj<Text::CStringZ>()
{
}

Data::ArrayListCStrFast::ArrayListCStrFast(UIntOS capacity) : Data::SortableArrayListObj<Text::CStringZ>(capacity)
{
}

NN<Data::ArrayListObj<Text::CStringZ>> Data::ArrayListCStrFast::Clone() const
{
	NN<Data::ArrayListObj<Text::CStringZ>> newArr;
	NEW_CLASSNN(newArr, Data::ArrayListCStrFast(this->capacity));
	newArr->AddAll(*this);
	return newArr;
}

IntOS Data::ArrayListCStrFast::Compare(Text::CStringZ obj1, Text::CStringZ obj2) const
{
	return obj1.CompareToFast(obj2);
}
