#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/MyString.h"
#include "Text/Doc/DocLink.h"

Text::Doc::DocLink::DocLink(Text::CStringNZ url)
{
	this->url = Text::String::New(url);
}

Text::Doc::DocLink::~DocLink()
{
	this->url->Release();
}

Text::Doc::DocItem::DocItemType Text::Doc::DocLink::GetItemType()
{
	return Text::Doc::DocItem::DIT_URL;
}

UIntOS Text::Doc::DocLink::Add(NN<Text::Doc::DocItem> item)
{
	if (item->GetItemType() == Text::Doc::DocItem::DIT_URL)
	{
		item.Delete();
		return (UIntOS)-1;
	}
	return this->items.Add(item);
}

NN<Text::String> Text::Doc::DocLink::GetLink()
{
	return this->url;
}
