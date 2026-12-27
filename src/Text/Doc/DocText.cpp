#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/MyString.h"
#include "Text/Doc/DocText.h"

Text::Doc::DocText::DocText(Text::CStringNZ text)
{
	this->text = Text::String::New(text);
}

Text::Doc::DocText::~DocText()
{
	this->text->Release();
}

Text::Doc::DocItem::DocItemType Text::Doc::DocText::GetItemType()
{
	return Text::Doc::DocItem::DIT_TEXT;
}

UIntOS Text::Doc::DocText::Add(NN<Text::Doc::DocItem> item)
{
	item.Delete();
	return (UIntOS)-1;
}

NN<Text::String> Text::Doc::DocText::GetText()
{
	return this->text;
}
