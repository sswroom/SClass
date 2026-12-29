#include "Stdafx.h"
#include "MyMemory.h"
#include "Math/Math_C.h"
#include "Text/MyString.h"
#include "Text/MyStringW.h"
#include "UI/JavaUI/JUIListBox.h"

UI::JavaUI::JUIListBox::JUIListBox(NN<UI::GUICore> ui, NN<UI::GUIClientControl> parent, Bool multiSelect) : UI::GUIListBox(ui, parent)
{
}

UI::JavaUI::JUIListBox::~JUIListBox()
{
}

UIntOS UI::JavaUI::JUIListBox::AddItem(NN<Text::String> itemText, AnyType itemObj)
{
	return 0;
}

UIntOS UI::JavaUI::JUIListBox::AddItem(Text::CStringZ itemText, AnyType itemObj)
{
	return 0;
}

UIntOS UI::JavaUI::JUIListBox::InsertItem(UIntOS index, NN<Text::String> itemText, AnyType itemObj)
{
	return 0;
}

UIntOS UI::JavaUI::JUIListBox::InsertItem(UIntOS index, Text::CStringZ itemText, AnyType itemObj)
{
	return 0;
}

AnyType UI::JavaUI::JUIListBox::RemoveItem(UIntOS index)
{
	return 0;
}

AnyType UI::JavaUI::JUIListBox::GetItem(UIntOS index)
{
	return 0;
}

void UI::JavaUI::JUIListBox::ClearItems()
{
}

UIntOS UI::JavaUI::JUIListBox::GetCount()
{
	return 0;
}

void UI::JavaUI::JUIListBox::SetSelectedIndex(UIntOS index)
{
}

UIntOS UI::JavaUI::JUIListBox::GetSelectedIndex()
{
	return INVALID_INDEX;
}

Bool UI::JavaUI::JUIListBox::GetSelectedIndices(NN<Data::ArrayListNative<UInt32>> indices)
{
	return false;
}

AnyType UI::JavaUI::JUIListBox::GetSelectedItem()
{
	return 0;
}

UnsafeArrayOpt<UTF8Char> UI::JavaUI::JUIListBox::GetSelectedItemText(UnsafeArray<UTF8Char> buff)
{
	return nullptr;
}

Optional<Text::String> UI::JavaUI::JUIListBox::GetSelectedItemTextNew()
{
	return nullptr;
}

UnsafeArrayOpt<UTF8Char> UI::JavaUI::JUIListBox::GetItemText(UnsafeArray<UTF8Char> buff, UIntOS index)
{
	return nullptr;
}

void UI::JavaUI::JUIListBox::SetItemText(UIntOS index, Text::CStringZ text)
{
}

Optional<Text::String> UI::JavaUI::JUIListBox::GetItemTextNew(UIntOS index)
{
	return nullptr;
}

IntOS UI::JavaUI::JUIListBox::GetItemHeight()
{
	return 24;
}

IntOS UI::JavaUI::JUIListBox::OnNotify(UInt32 code, IntOS lParam)
{
	return 0;
}
