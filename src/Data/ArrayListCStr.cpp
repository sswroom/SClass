#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/ArrayListCStr.h"
#include "Text/MyString.h"

Data::ArrayListCStr::ArrayListCStr() : Data::SortableArrayListObj<Text::CStringZ>()
{
}

Data::ArrayListCStr::ArrayListCStr(UIntOS capacity) : Data::SortableArrayListObj<Text::CStringZ>(capacity)
{
}

NN<Data::ArrayListObj<Text::CStringZ>> Data::ArrayListCStr::Clone() const
{
	NN<Data::ArrayListObj<Text::CStringZ>> newArr;
	NEW_CLASSNN(newArr, Data::ArrayListCStr(this->capacity));
	newArr->AddAll(*this);
	return newArr;
}

IntOS Data::ArrayListCStr::Compare(Text::CStringZ obj1, Text::CStringZ obj2) const
{
	return obj1.CompareTo(obj2);
}
