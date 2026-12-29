#include "Stdafx.h"
#include "Core/Core.h"
//#include "Data/BTreeMapNative.hpp"
#include "Data/FastStringMapNative.hpp"
#include "Data/ICaseBTreeStringMapNative.hpp"
#include "Data/StringHashMap.hpp"
#include "Data/StringMapNative.hpp"
#include "Text/MyString.h"

#include <stdio.h>

#define DATACNT 10000
Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
//	Data::StringMapNative<UInt32> map;
	Data::FastStringMapNative<UInt32> map;
//	Data::BTreeMapNative<UInt32> map;
//	Data::StringHashMap<UInt32> map;
	UTF8Char sbuff[16];
	UnsafeArray<UTF8Char> sptr;
	UInt32 val;
	UInt32 val2;
	NN<Text::String> s;
	val = 0;
	while (val < DATACNT)
	{
		sptr = Text::StrUInt32(Text::StrConcatC(sbuff, UTF8STRC("Text")), val);
		s = Text::String::New(sbuff, (UIntOS)(sptr - sbuff));
		map.PutNN(s, val);
		s->Release();
		val++;
	}

	val = 0;
	while (val < DATACNT)
	{
		sptr = Text::StrUInt32(Text::StrConcatC(sbuff, UTF8STRC("Text")), val);
		val2 = map.GetC(CSTRZP(sbuff, sptr));
		if (val != val2)
		{
			return 1;
		}
		val++;
	}

	Data::ICaseBTreeStringMapNative<UInt32> caseMap;
	UTF8Char key[] = {'A', 'b', 'C', 'X'};
	UTF8Char lookup[] = {'a', 'B', 'c', 'Y'};
	if (caseMap.Put(Text::CStringNZ(key, 3), 123) != 0 ||
		caseMap.Get(Text::CStringNZ(lookup, 3)) != 123 ||
		caseMap.Get(Text::CStringNZ(lookup, 4)) != 0 ||
		caseMap.Put(Text::CStringNZ(lookup, 3), 456) != 123 ||
		caseMap.Remove(Text::CStringNZ(key, 3)) != 456 ||
		!caseMap.IsEmpty())
	{
		return 1;
	}

	return 0;
}