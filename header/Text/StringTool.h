#ifndef _SM_TEXT_STRINGTOOL
#define _SM_TEXT_STRINGTOOL
#include "Data/ArrayListStringNN.h"
#include "Data/ByteArray.h"
#include "Data/NamedClass.hpp"
#include "Data/StringMapObj.hpp"
#include "Data/StringUTF8Map.hpp"
#include "Math/Size2D.h"
#include "Text/CString.h"
#include "Text/JSText.h"
#include "Text/String.h"
#include "Text/StringBuilderUTF8.h"

namespace Text
{
	class StringTool
	{
	public:
		static void BuildJSONString(NN<Text::StringBuilderUTF8> sb, Optional<Text::String> s);
		static void BuildJSONString(NN<Text::StringBuilderUTF8> sb, Data::StringMapObj<Text::String*> *map);
		static void BuildJSONString(NN<Text::StringBuilderUTF8> sb, Data::ReadingList<Text::String*> *list);
		template <class T> static void BuildJSONString(NN<Text::StringBuilderUTF8> sb, T *obj, NN<Data::NamedClass<T>> cls);
		template <class T> static void BuildJSONString(NN<Text::StringBuilderUTF8> sb, Data::List<T*> *list, NN<Data::NamedClass<T>> cls, UnsafeArray<const UTF8Char> clsName, UIntOS nameLen);
		static void Int32Join(NN<Text::StringBuilderUTF8> sb, NN<const Data::List<Int32>> list, Text::CStringNZ seperator);
		static Bool IsNonASCII(UnsafeArray<const UTF8Char> s);
		static Bool IsNonASCII(Text::CStringNZ s);
		static Bool IsTextASCII(const Data::ByteArrayR &buff);
		static Bool IsTextUTF8(const Data::ByteArrayR &buff);
		static Bool IsEmailAddress(UnsafeArray<const UTF8Char> s);
		static Bool IsUInteger(UnsafeArray<const UTF8Char> s);
		static Bool IsInteger(UnsafeArray<const UTF8Char> s);
		static Bool IsHKID(Text::CStringNZ hkid);
		static UnsafeArray<const UTF8Char> Null2Empty(UnsafeArrayOpt<const UTF8Char> s);
		static Bool SplitAsDouble(Text::CStringNZ str, UTF8Char splitChar, NN<Data::ArrayListNative<Double>> outArr);
		static UIntOS SplitAsNewString(Text::CStringNZ str, UTF8Char splitChar, NN<Data::ArrayListStringNN> outArr);
		static Bool Equals(Optional<Text::String> s1, Optional<Text::String> s2);
		static IntOS Compare(Optional<Text::String> s1, Optional<Text::String> s2);
		static IntOS CompareICase(Optional<Text::String> s1, Optional<Text::String> s2);
		static Math::Size2D<UIntOS> GetMonospaceSize(UnsafeArray<const UTF8Char> s);
		static void RemoveEmptyOrWS(NN<Data::ArrayListStringNN> strList);
		static void FixUTF8String(UnsafeArray<UTF8Char> s, UIntOS len);
	};
}

template <class T> void Text::StringTool::BuildJSONString(NN<Text::StringBuilderUTF8> sb, T *obj, NN<Data::NamedClass<T>> cls)
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	sb->AppendUTF8Char('{');
	Bool found = false;
	UIntOS i = 0;
	UIntOS j = cls->GetFieldCount();
	while (i < j)
	{
		if (found)
		{
			sb->AppendUTF8Char(',');
		}
		found = true;
		sptr = Text::JSText::ToJSTextDQuote(sbuff, cls->GetFieldName(i));
		sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
		sb->AppendUTF8Char(':');
		NN<Data::VariItem> item;
		if (cls->GetNewValue(i, obj).SetTo(item))
		{
			item->ToString(sb);
			DEL_CLASS(item);
		}
		else
		{
			sb->AppendC(UTF8STRC("null"));
		}
		i++;
	}
	sb->AppendUTF8Char('}');
}

template <class T> void Text::StringTool::BuildJSONString(NN<Text::StringBuilderUTF8> sb, Data::List<T*> *list, NN<Data::NamedClass<T>> cls, UnsafeArray<const UTF8Char> clsName, UIntOS nameLen)
{
	if (list == 0)
	{
		sb->AppendC(UTF8STRC("null"));
		return;
	}
	UIntOS i;
	UIntOS j;
	sb->AppendUTF8Char('[');
	i = 0;
	j = list->GetCount();
	while (i < j)
	{
		if (i > 0)
		{
			sb->AppendUTF8Char(',');
		}
		sb->AppendC(clsName, nameLen);
		BuildJSONString(sb, list->GetItem(i), cls);
		i++;
	}
	sb->AppendUTF8Char(']');
}
#endif
