#include "Stdafx.h"
#include "Data/VariObject.h"
#include "Text/JSText.h"

Data::VariObject::~VariObject()
{
	NN<const Data::ArrayListObj<Data::VariItem*>> itemList = this->items.GetValues();
	UIntOS i = itemList->GetCount();
	while (i-- > 0)
	{
		VariItem *item = itemList->GetItem(i);
		DEL_CLASS(item);
	}
}

void Data::VariObject::ToString(NN<Text::StringBuilderUTF8> sb) const
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	sb->AppendUTF8Char('{');
	NN<Data::ArrayListObj<Optional<Text::String>>> keys = this->items.GetKeys();
	NN<const Data::ArrayListObj<VariItem*>> values = this->items.GetValues();
	UIntOS i = 0;
	UIntOS j = keys->GetCount();
	while (i < j)
	{
		if (i > 0)
		{
			sb->AppendUTF8Char(',');
		}
		sptr = Text::JSText::ToJSTextDQuote(sbuff, keys->GetItem(i).Or(Text::String::NewEmpty())->ToCString());
		sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
		sb->AppendUTF8Char(':');
		values->GetItem(i)->ToString(sb);
		i++;
	}
	sb->AppendUTF8Char('}');
}

NN<Data::Class> Data::VariObject::CreateClass() const
{
	NN<Data::Class> cls;
	IntOS currPos = 0;
	NEW_CLASSNN(cls, Data::Class(0));
	NN<Data::ArrayListObj<Optional<Text::String>>> keys = this->items.GetKeys();
	NN<const Data::ArrayListObj<VariItem*>> values = this->items.GetValues();
	UIntOS i = 0;
	UIntOS j = keys->GetCount();
	while (i < j)
	{
		currPos += (IntOS)cls->AddField(keys->GetItem(i).Or(Text::String::NewEmpty())->ToCString(), currPos, values->GetItem(i)->GetItemType(), false);
		i++;
	}
	return cls;
}
