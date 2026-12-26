#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/CharUtil.h"
#include "Text/JSText.h"
#include "Text/MyStringW.h"
#include "Text/StringTool.h"

//#define VERBOSE

void Text::StringTool::BuildJSONString(NN<Text::StringBuilderUTF8> sb, Optional<Text::String> s)
{
	NN<Text::String> nns;
	if (!s.SetTo(nns))
	{
		sb->AppendC(UTF8STRC("null"));
	}
	else
	{
		Text::JSText::ToJSTextDQuote(sb, nns->v);
	}
}

void Text::StringTool::BuildJSONString(NN<Text::StringBuilderUTF8> sb, Data::StringMapObj<Text::String*> *map)
{
	if (map == 0)
	{
		sb->AppendC(UTF8STRC("null"));
		return;
	}
	sb->AppendUTF8Char('{');
	NN<Data::ArrayListObj<Optional<Text::String>>> keys = map->GetKeys();
	NN<const Data::ArrayListObj<Text::String *>> vals = map->GetValues();
	UIntOS i = 0;
	UIntOS j = keys->GetCount();
	while (i < j)
	{
		if (i > 0)
		{
			sb->AppendUTF8Char(',');
			sb->AppendUTF8Char(' ');
		}
		BuildJSONString(sb, keys->GetItem(i));
		sb->AppendUTF8Char(':');
		BuildJSONString(sb, vals->GetItem(i));
		i++;
	}
	sb->AppendUTF8Char('}');
}

void Text::StringTool::BuildJSONString(NN<Text::StringBuilderUTF8> sb, Data::ReadingList<Text::String*> *list)
{
	if (list == 0)
	{
		sb->AppendC(UTF8STRC("null"));
		return;
	}
	sb->AppendUTF8Char('[');
	UIntOS i = 0;
	UIntOS j = list->GetCount();
	while (i < j)
	{
		if (i > 0)
		{
			sb->AppendUTF8Char(',');
			sb->AppendUTF8Char(' ');
		}
		BuildJSONString(sb, list->GetItem(i));
		i++;
	}
	sb->AppendUTF8Char(']');
}

void Text::StringTool::Int32Join(NN<Text::StringBuilderUTF8> sb, NN<const Data::List<Int32>> list, Text::CStringNZ seperator)
{
	UIntOS i = 0;
	UIntOS j = list->GetCount();
	while (i < j)
	{
		if (i > 0)
		{
			sb->Append(seperator);
		}
		sb->AppendI32(list->GetItem(i));
		i++;
	}
}

Bool Text::StringTool::IsNonASCII(UnsafeArray<const UTF8Char> s)
{
	UTF8Char c;
	while ((c = *s++) != 0)
	{
		if (c >= 0x80)
		{
			return true;
		}
	}
	return false;
}

Bool Text::StringTool::IsNonASCII(Text::CStringNZ s)
{
	UIntOS len = s.leng;
	UnsafeArray<const UTF8Char> arr = s.v;
	UTF8Char c;
	while (len-- > 0)
	{
		c = *arr++;
		if (c == 0 || c >= 0x80)
		{
			return true;
		}
	}
	return false;
}

Bool Text::StringTool::IsTextASCII(const Data::ByteArrayR &buff)
{
	UInt8 b;
	UIntOS index = 0;
	while (index < buff.GetSize())
	{
		b = buff[index++];
		if ((b >= 0x20 && b < 0x7F) || b == 13 || b == 10 || b == 9)
		{

		}
		else
		{
			return false;
		}
	}
	return true;
}

Bool Text::StringTool::IsTextUTF8(const Data::ByteArrayR &buff)
{
	UInt8 b;
	UIntOS index = 0;
	while (index < buff.GetSize())
	{
		b = buff[index++];
		if ((b >= 0x20 && b < 0x7F) || b == 13 || b == 10 || b == 9)
		{

		}
		else if ((b & 0x80) != 0)
		{
			if ((b & 0xE0) == 0xC0)
			{
				if ((buff[index] & 0xC0) != 0x80)
					return false;
				index++;
			}
			else if ((b & 0xF0) == 0xE0)
			{
				if ((buff[index] & 0xC0) != 0x80)
					return false;
				if ((buff[index + 1] & 0xC0) != 0x80)
					return false;
				index += 2;
			}
			else if ((b & 0xF8) == 0xF0)
			{
				if ((buff[index] & 0xC0) != 0x80)
					return false;
				if ((buff[index + 1] & 0xC0) != 0x80)
					return false;
				if ((buff[index + 2] & 0xC0) != 0x80)
					return false;
				index += 3;
			}
			else
			{
				return false;
			}
		}
		else
		{
			return false;
		}
	}
	return true;
}

Bool Text::StringTool::IsEmailAddress(UnsafeArray<const UTF8Char> s)
{
	UIntOS atPos = INVALID_INDEX;
	UnsafeArrayOpt<const UTF8Char> dotPtr = nullptr;
	UnsafeArray<const UTF8Char> nndotPtr;
	UnsafeArray<const UTF8Char> startPtr = s;
	UTF8Char c;
	while ((c = *s++) != 0)
	{
		if (Text::CharUtil::IsAlphaNumeric(c) || c == '-')
		{

		}
		else if (c == '_')
		{
			if (atPos != INVALID_INDEX)
			{
				return false;
			}
		}
		else if (c == '.')
		{
			if (atPos != INVALID_INDEX)
			{
				dotPtr = s;
			}
		}
		else if (c == '@')
		{
			if (atPos != INVALID_INDEX)
			{
				return false;
			}
			atPos = (UIntOS)(s - startPtr - 1);
			dotPtr = nullptr;

		}
		else
		{
			return false;
		}
	}
	if (atPos == INVALID_INDEX || atPos == 0 || !dotPtr.SetTo(nndotPtr) || (s - nndotPtr) < 3)
	{
		return false;
	}
	return true;
}

Bool Text::StringTool::IsUInteger(UnsafeArray<const UTF8Char> s)
{
	UTF8Char c;
	while ((c = *s++) != 0)
	{
		if (!Text::CharUtil::IsDigit(c))
			return false;
	}
	return true;
}

Bool Text::StringTool::IsInteger(UnsafeArray<const UTF8Char> s)
{
	if (*s == '-')
		s++;
	return IsUInteger(s);
}

Bool Text::StringTool::IsHKID(Text::CStringNZ hkid)
{
	UTF8Char sbuff[9];
	UIntOS idLen;
	UTF8Char chk;
	UIntOS ichk;
	if (hkid.EndsWith(')'))
	{
		if (hkid.leng == 10)
		{
			if (hkid.v[7] == '(')
			{
				Text::StrConcatC(sbuff, hkid.v, 7);
				idLen = 7;
				chk = hkid.v[8];
			}
			else
			{
				return false;
			}
		}
		else if (hkid.leng == 11)
		{
			if (hkid.v[8] == '(')
			{
				Text::StrConcatC(sbuff, hkid.v, 8);
				idLen = 8;
				chk = hkid.v[9];
			}
			else
			{
				return false;
			}
		}
		else
		{
			return false;
		}
	}
	else
	{
		if (hkid.leng == 8)
		{
			Text::StrConcatC(sbuff, hkid.v, 7);
			idLen = 7;
			chk = hkid.v[7];
		}
		else if (hkid.leng == 9)
		{
			Text::StrConcatC(sbuff, hkid.v, 8);
			idLen = 8;
			chk = hkid.v[8];
		}
		else
		{
			return false;
		}
	}

	if (Text::CharUtil::IsDigit(chk))
		ichk = (UIntOS)chk - 0x30;
	else if (chk == 'A')
		ichk = 10;
	else
		return false;

	UIntOS thisChk;
	if (idLen == 8)
	{
		if (!Text::CharUtil::IsUpperCase(sbuff[0]) ||
			!Text::CharUtil::IsUpperCase(sbuff[1]) ||
			!Text::CharUtil::IsDigit(sbuff[2]) ||
			!Text::CharUtil::IsDigit(sbuff[3]) ||
			!Text::CharUtil::IsDigit(sbuff[4]) ||
			!Text::CharUtil::IsDigit(sbuff[5]) ||
			!Text::CharUtil::IsDigit(sbuff[6]) ||
			!Text::CharUtil::IsDigit(sbuff[7]))
				return false;
		
		thisChk = 0;
		thisChk += (UIntOS)(sbuff[0] - 'A' + 10) * 9;
		thisChk += (UIntOS)(sbuff[1] - 'A' + 10) * 8;
		thisChk += (UIntOS)(sbuff[2] - '0') * 7;
		thisChk += (UIntOS)(sbuff[3] - '0') * 6;
		thisChk += (UIntOS)(sbuff[4] - '0') * 5;
		thisChk += (UIntOS)(sbuff[5] - '0') * 4;
		thisChk += (UIntOS)(sbuff[6] - '0') * 3;
		thisChk += (UIntOS)(sbuff[7] - '0') * 2;
		thisChk += ichk;
		if ((thisChk % 11) != 0)
			return false;
		return true;
	}
	else
	{
		if (!Text::CharUtil::IsUpperCase(sbuff[0]) ||
			!Text::CharUtil::IsDigit(sbuff[1]) ||
			!Text::CharUtil::IsDigit(sbuff[2]) ||
			!Text::CharUtil::IsDigit(sbuff[3]) ||
			!Text::CharUtil::IsDigit(sbuff[4]) ||
			!Text::CharUtil::IsDigit(sbuff[5]) ||
			!Text::CharUtil::IsDigit(sbuff[6]))
				return false;

		thisChk = 36 * 9;
		thisChk += (UIntOS)(sbuff[0] - 'A' + 10) * 8;
		thisChk += (UIntOS)(sbuff[1] - '0') * 7;
		thisChk += (UIntOS)(sbuff[2] - '0') * 6;
		thisChk += (UIntOS)(sbuff[3] - '0') * 5;
		thisChk += (UIntOS)(sbuff[4] - '0') * 4;
		thisChk += (UIntOS)(sbuff[5] - '0') * 3;
		thisChk += (UIntOS)(sbuff[6] - '0') * 2;
#if defined(VERBOSE)
		printf("%c: %d * 9 = %d\r\n", ' ', 36, 36 * 9);
		printf("%c: %d * 8 = %d\r\n", sbuff[0], sbuff[0] - 'A' + 10, (sbuff[0] - 'A' + 10) * 8);
		printf("%c: %d * 7 = %d\r\n", sbuff[1], sbuff[1] - '0', (sbuff[1] - '0') * 7);
		printf("%c: %d * 6 = %d\r\n", sbuff[2], sbuff[2] - '0', (sbuff[2] - '0') * 6);
		printf("%c: %d * 5 = %d\r\n", sbuff[3], sbuff[3] - '0', (sbuff[3] - '0') * 5);
		printf("%c: %d * 4 = %d\r\n", sbuff[4], sbuff[4] - '0', (sbuff[4] - '0') * 4);
		printf("%c: %d * 3 = %d\r\n", sbuff[5], sbuff[5] - '0', (sbuff[5] - '0') * 3);
		printf("%c: %d * 2 = %d\r\n", sbuff[6], sbuff[6] - '0', (sbuff[6] - '0') * 2);
		printf("Total = %d, Mod = %d, Check = %d\r\n", (UInt32)thisChk, (UInt32)(thisChk % 11), (UInt32)ichk);
#endif
		thisChk += ichk;
		if ((thisChk % 11) != 0)
			return false;
		return true;
	}
}

UnsafeArray<const UTF8Char> Text::StringTool::Null2Empty(UnsafeArrayOpt<const UTF8Char> s)
{
	UnsafeArray<const UTF8Char> nns;
	if (s.SetTo(nns)) return nns;
	return U8STR("");
}

Bool Text::StringTool::SplitAsDouble(Text::CStringNZ str, UTF8Char splitChar, NN<Data::ArrayListNative<Double>> outArr)
{
	Double v;
	UIntOS i = 0;
	UIntOS j;
	while (true)
	{
		j = str.IndexOf(splitChar, i);
		if (j == INVALID_INDEX)
		{
			if (!str.Substring(i).ToDouble(v))
				return false;
			outArr->Add(v);
			return true;
		}
		if (!str.Substring(i, j - i).ToDouble(v))
			return false;
		outArr->Add(v);
		i = j + 1;
	}
}

UIntOS Text::StringTool::SplitAsNewString(Text::CStringNZ str, UTF8Char splitChar, NN<Data::ArrayListStringNN> outArr)
{
	UIntOS initCnt = outArr->GetCount();
	UIntOS i = 0;
	UIntOS j;
	while (true)
	{
		j = str.IndexOf(splitChar, i);
		if (j == INVALID_INDEX)
		{
			outArr->Add(Text::String::New(str.Substring(i)));
			return outArr->GetCount() - initCnt;
		}
		outArr->Add(Text::String::New(&str.v[i], j - i));
		i = j + 1;
	}
}

Bool Text::StringTool::Equals(Optional<Text::String> s1, Optional<Text::String> s2)
{
	if (s1 == s2)
		return true;
	NN<Text::String> str2;
	NN<Text::String> str1;
	if (!s1.SetTo(str1))
		return false;
	if (!s2.SetTo(str2))
		return false;
	return str1->Equals(str2);
}

IntOS Text::StringTool::Compare(Optional<Text::String> s1, Optional<Text::String> s2)
{
	if (s1 == s2)
		return 0;
	NN<Text::String> str1;
	NN<Text::String> str2;
	if (!s1.SetTo(str1))
		return -1;
	if (!s2.SetTo(str2))
		return 1;
	return str1->CompareTo(str2);
}

IntOS Text::StringTool::CompareICase(Optional<Text::String> s1, Optional<Text::String> s2)
{
	if (s1 == s2)
		return 0;
	NN<Text::String> str1;
	NN<Text::String> str2;
	if (!s1.SetTo(str1))
		return -1;
	if (!s2.SetTo(str2))
		return 1;
	return str1->CompareToICase(str2);
}

Math::Size2D<UIntOS> Text::StringTool::GetMonospaceSize(UnsafeArray<const UTF8Char> s)
{
	UIntOS h = 1;
	UIntOS w = 0;
	UIntOS maxW = 0;
	UTF32Char c;
	while (true)
	{
		s = Text::StrReadChar(s, c);
		if (c == 0)
		{
			if (w > maxW)
			{
				maxW = w;
			}
			return {maxW, h};
		}
		if (c == '\r')
		{
			if (s[0] == '\n')
			{
				s++;
			}
			if (w > maxW)
			{
				maxW = w;
			}
			w = 0;
			h++;
		}
		else if (c == '\n')
		{
			if (w > maxW)
			{
				maxW = w;
			}
			w = 0;
			h++;
		}
		else if (Text::CharUtil::IsDoubleSize(c))
			w += 2;
		else
			w += 1;
	}
}

void Text::StringTool::RemoveEmptyOrWS(NN<Data::ArrayListStringNN> strList)
{
	NN<Text::String> s;
	UIntOS i = strList->GetCount();
	while (i-- > 0)
	{
		s = strList->GetItemNoCheck(i);
		if (s->IsEmpty() || s->IsWhitespace())
		{
			s->Release();
			strList->RemoveAt(i);
		}
	}
}

void Text::StringTool::FixUTF8String(UnsafeArray<UTF8Char> s, UIntOS len)
{
	UTF32Char c;
	UTF8Char b;
	UnsafeArray<UTF8Char> sptr = s;
	UnsafeArray<UTF8Char> endPtr = &s[len];
	while (sptr < endPtr)
	{
		b = sptr[0];
		if (b & 0x80)
		{
			if (b >= 0xf8)
			{
				sptr[0] = ' ';
				sptr++;
			}
			else if ((b & 0xc0) == 0x80)
			{
				sptr[0] = ' ';
				sptr++;
			}
			else if ((b & 0xe0) == 0xc0)
			{
				if (endPtr - sptr < 2)
				{
					sptr[0] = ' ';
					sptr++;
				}
				else if ((sptr[1] & 0xc0) != 0x80)
				{
					sptr[0] = ' ';
					sptr++;
				}
				else
				{
					c = (UTF32Char)(((b & 0x1f) << 6) | (sptr[1] & 0x3f));
					if (c < 0x80)
					{
						sptr[0] = ' ';
						sptr++;
					}
					else
					{
						sptr += 2;
					}
				}
			}
			else if ((b & 0xf0) == 0xe0)
			{
				if (endPtr - sptr < 3)
				{
					sptr[0] = ' ';
					sptr++;
				}
				else if ((sptr[1] & 0xc0) != 0x80 || (sptr[2] & 0xc0) != 0x80)
				{
					sptr[0] = ' ';
					sptr++;
				}
				else
				{
					c = (UTF32Char)(((b & 0x0f) << 12) | ((sptr[1] & 0x3f) << 6) | (sptr[2] & 0x3f));
					if (c < 0x800)
					{
						sptr[0] = ' ';
						sptr++;
					}
					else if (c >= 0xd800 && c <= 0xdfff)
					{
						sptr[0] = ' ';
						sptr++;
					}
					else
					{
						sptr += 3;
					}
				}
			}
			else if ((b & 0xf8) == 0xf0)
			{
				if (endPtr - sptr < 4)
				{
					sptr[0] = ' ';
					sptr++;
				}
				else if ((sptr[1] & 0xc0) != 0x80 || (sptr[2] & 0xc0) != 0x80 || (sptr[3] & 0xc0) != 0x80)
				{
					sptr[0] = ' ';
					sptr++;
				}
				else
				{
					c = (UTF32Char)(((b & 0x07) << 18) | ((sptr[1] & 0x3f) << 12) | ((sptr[2] & 0x3f) << 6) | (sptr[3] & 0x3f));
					if (c < 0x10000)
					{
						sptr[0] = ' ';
						sptr++;
					}
					else if (c > 0x10FFFF)
					{
						sptr[0] = ' ';
						sptr++;
					}
					else
					{
						sptr += 4;
					}
				}
			}
			else
			{
				sptr[0] = ' ';
				sptr++;
			}
		}
		else if (b == 0)
		{
			sptr[0] = ' ';
			sptr++;
		}
		else
		{
			sptr++;
		}
	}
}
