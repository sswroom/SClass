#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/MyString.h"
#include "Text/MyStringW.h"
#include "Text/String.h"
#include "Text/StringBuilderUTF8.h"

#define STRINGBUILDER_ALLOCLENG(leng) this->AllocLeng(leng)

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::Append(NN<Text::StringBase<UTF8Char>> s)
{
	STRINGBUILDER_ALLOCLENG(s->leng);
	MemCopyNO(&this->v[this->leng], s->v.Ptr(), s->leng + 1);
	this->leng += s->leng;
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::Append(NN<Text::StringBase<const UTF8Char>> s)
{
	if (s->leng > 0)
	{
		STRINGBUILDER_ALLOCLENG(s->leng);
		MemCopyNO(&this->v[this->leng], s->v.Ptr(), s->leng + 1);
		this->leng += s->leng;
	}
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::Append(NN<Text::String> s)
{
	if (s->leng > 0)
	{
		STRINGBUILDER_ALLOCLENG(s->leng);
		MemCopyNO(&this->v[this->leng], s->v.Ptr(), s->leng + 1);
		this->leng += s->leng;
	}
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::Append(const Text::StringBase<UTF8Char> &s)
{
	if (s.leng > 0)
	{
		STRINGBUILDER_ALLOCLENG(s.leng);
		MemCopyNO(&this->v[this->leng], s.v.Ptr(), s.leng + 1);
		this->leng += s.leng;
	}
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::Append(const Text::CStringZ &s)
{
	if (s.leng > 0)
	{
		STRINGBUILDER_ALLOCLENG(s.leng);
		MemCopyNO(&this->v[this->leng], s.v.Ptr(), s.leng + 1);
		this->leng += s.leng;
	}
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::Append(const Text::CStringNZ &s)
{
	if (s.leng > 0)
	{
		STRINGBUILDER_ALLOCLENG(s.leng);
		MemCopyNO(&this->v[this->leng], s.v.Ptr(), s.leng);
		this->v[this->leng + s.leng] = 0;
		this->leng += s.leng;
	}
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendOpt(Optional<Text::String> s)
{
	NN<Text::String> ns;
	if (!s.SetTo(ns))
	{
		return *this;
	}
	if (ns->leng > 0)
	{
		STRINGBUILDER_ALLOCLENG(ns->leng);
		MemCopyNO(&this->v[this->leng], ns->v.Ptr(), ns->leng + 1);
		this->leng += ns->leng;
	}
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendOpt(Text::CStringOptNZ s)
{
	Text::CStringNZ ns;
	if (!s.SetTo(ns))
	{
		return *this;
	}
	if (ns.leng > 0)
	{
		STRINGBUILDER_ALLOCLENG(ns.leng);
		MemCopyNO(&this->v[this->leng], ns.v.Ptr(), ns.leng);
		this->v[this->leng + ns.leng] = 0;
		this->leng += ns.leng;
	}
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendW(UnsafeArray<const WChar> s)
{
	UIntOS charCnt = Text::StrWChar_UTF8Cnt(s);
	STRINGBUILDER_ALLOCLENG(charCnt);
	Text::StrWChar_UTF8(&this->v[this->leng], s);
	this->leng += charCnt;
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendW(UnsafeArray<const WChar> s, UIntOS len)
{
	UIntOS charCnt = Text::StrWChar_UTF8CntC(s, len);
	STRINGBUILDER_ALLOCLENG(charCnt);
	Text::StrWChar_UTF8C(&this->v[this->leng], s, len);
	this->leng += charCnt;
	this->v[this->leng] = 0;
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendUTF16(UnsafeArray<const UTF16Char> s)
{
	UIntOS charCnt = Text::StrUTF16_UTF8Cnt(s);
	STRINGBUILDER_ALLOCLENG(charCnt);
	Text::StrUTF16_UTF8(&this->v[this->leng], s);
	this->leng += charCnt;
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendUTF16(UnsafeArray<const UTF16Char> s, UIntOS utf16Cnt)
{
	UIntOS charCnt = Text::StrUTF16_UTF8CntC(s, utf16Cnt);
	STRINGBUILDER_ALLOCLENG(charCnt);
	Text::StrUTF16_UTF8C(&this->v[this->leng], s, utf16Cnt);
	this->leng += charCnt;
	this->v[this->leng] = 0;
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendUTF16LE(UnsafeArray<const UInt8> s, UIntOS utf16Cnt)
{
	UIntOS charCnt = Text::StrUTF16LE_UTF8CntC(s, utf16Cnt);
	STRINGBUILDER_ALLOCLENG(charCnt);
	Text::StrUTF16LE_UTF8C(&this->v[this->leng], s, utf16Cnt);
	this->leng += charCnt;
	this->v[this->leng] = 0;
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendUTF16LES(UnsafeArray<const UInt8> s, UIntOS maxUTF16Cnt)
{
	UIntOS utf16Cnt = 0;
	while (utf16Cnt < maxUTF16Cnt)
	{
		if (s[utf16Cnt * 2] == 0 && s[utf16Cnt * 2 + 1] == 0)
		{
			break;
		}
		utf16Cnt++;
	}
#if IS_BYTEORDER_LE
	return this->AppendUTF16(UnsafeArray<const UTF16Char>::ConvertFrom(s), utf16Cnt);
#else
	return this->AppendUTF16LE(s, utf16Cnt);
#endif
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendUTF16BE(UnsafeArray<const UInt8> s, UIntOS utf16Cnt)
{
	UIntOS charCnt = Text::StrUTF16BE_UTF8CntC(s, utf16Cnt);
	STRINGBUILDER_ALLOCLENG(charCnt);
	Text::StrUTF16BE_UTF8C(&this->v[this->leng], s, utf16Cnt);
	this->leng += charCnt;
	this->v[this->leng] = 0;
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendUTF32(UnsafeArray<const UTF32Char> s)
{
	UIntOS charCnt = Text::StrUTF32_UTF8Cnt(s);
	STRINGBUILDER_ALLOCLENG(charCnt);
	Text::StrUTF32_UTF8(&this->v[this->leng], s);
	this->leng += charCnt;
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendUTF32(UnsafeArray<const UTF32Char> s, UIntOS utf32Cnt)
{
	UIntOS charCnt = Text::StrUTF32_UTF8CntC(s, utf32Cnt);
	STRINGBUILDER_ALLOCLENG(charCnt);
	Text::StrUTF32_UTF8C(&this->v[this->leng], s, utf32Cnt);
	this->leng += charCnt;
	this->v[this->leng] = 0;
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendSlow(UnsafeArrayOpt<const UTF8Char> s)
{
	UnsafeArray<const UTF8Char> nns;
	if (!s.SetTo(nns))
	{
		return *this;
	}
	UIntOS len = Text::StrCharCnt(nns);
	if (len > 0)
	{
		STRINGBUILDER_ALLOCLENG(len);
		this->leng = (UIntOS)(Text::StrConcatC(this->v + this->leng, nns, len) - this->v);
	}
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendS(UnsafeArray<const UTF8Char> s, UIntOS maxLen)
{
	if (maxLen > 0)
	{
		STRINGBUILDER_ALLOCLENG(maxLen);
		this->leng = (UIntOS)(Text::StrConcatS(this->v + this->leng, s, maxLen) - this->v);
	}
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendChar(UTF32Char c, UIntOS repCnt)
{
	UTF8Char oc[6];
	UnsafeArray<UTF8Char> buffEnd;
	if (c < 0x80)
	{
		STRINGBUILDER_ALLOCLENG(repCnt);
		buffEnd = &this->v[this->leng];
		UTF8Char b = (UInt8)c;
		while (repCnt-- > 0)
		{
			buffEnd[0] = b;
			buffEnd += 1;
		}
	}
	else if (c < 0x800)
	{
		STRINGBUILDER_ALLOCLENG(2 * repCnt);
		buffEnd = &this->v[this->leng];
		oc[0] = (UTF8Char)(0xc0 | (c >> 6));
		oc[1] = (UTF8Char)(0x80 | (c & 0x3f));
		UInt16 b = ReadNUInt16(oc);
		while (repCnt-- > 0)
		{
			WriteNUInt16(&buffEnd[0], b);
			buffEnd += 2;
		}
	}
	else if (c < 0x10000)
	{
		STRINGBUILDER_ALLOCLENG(3 * repCnt);
		buffEnd = &this->v[this->leng];
		oc[0] = (UTF8Char)(0xe0 | (c >> 12));
		oc[1] = (UTF8Char)(0x80 | ((c >> 6) & 0x3f));
		oc[2] = (UTF8Char)(0x80 | (c & 0x3f));
		UInt16 b = ReadNUInt16(oc);
		while (repCnt-- > 0)
		{
			WriteNUInt16(&buffEnd[0], b);
			buffEnd[2] = oc[2];
			buffEnd += 3;
		}
	}
	else if (c < 0x200000)
	{
		STRINGBUILDER_ALLOCLENG(4 * repCnt);
		buffEnd = &this->v[this->leng];
		oc[0] = (UTF8Char)(0xf0 | (c >> 18));
		oc[1] = (UTF8Char)(0x80 | ((c >> 12) & 0x3f));
		oc[2] = (UTF8Char)(0x80 | ((c >> 6) & 0x3f));
		oc[3] = (UTF8Char)(0x80 | (c & 0x3f));
		UInt32 b = ReadNUInt32(oc);
		while (repCnt-- > 0)
		{
			WriteNUInt32(&buffEnd[0], b);
			buffEnd += 4;
		}
	}
	else if (c < 0x4000000)
	{
		STRINGBUILDER_ALLOCLENG(5 * repCnt);
		buffEnd = &this->v[this->leng];
		oc[0] = (UTF8Char)(0xf8 | (c >> 24));
		oc[1] = (UTF8Char)(0x80 | ((c >> 18) & 0x3f));
		oc[2] = (UTF8Char)(0x80 | ((c >> 12) & 0x3f));
		oc[3] = (UTF8Char)(0x80 | ((c >> 6) & 0x3f));
		oc[4] = (UTF8Char)(0x80 | (c & 0x3f));
		UInt32 b = ReadNUInt32(oc);
		while (repCnt-- > 0)
		{
			WriteNUInt32(&buffEnd[0], b);
			buffEnd[4] = oc[4];
			buffEnd += 5;
		}
	}
	else
	{
		STRINGBUILDER_ALLOCLENG(6 * repCnt);
		buffEnd = &this->v[this->leng];
		oc[0] = (UTF8Char)(0xfc | (c >> 30));
		oc[1] = (UTF8Char)(0x80 | ((c >> 24) & 0x3f));
		oc[2] = (UTF8Char)(0x80 | ((c >> 18) & 0x3f));
		oc[3] = (UTF8Char)(0x80 | ((c >> 12) & 0x3f));
		oc[4] = (UTF8Char)(0x80 | ((c >> 6) & 0x3f));
		oc[5] = (UTF8Char)(0x80 | (c & 0x3f));
		UInt32 b1 = ReadNUInt32(oc);
		UInt16 b2 = ReadNUInt16(&oc[4]);
		while (repCnt-- > 0)
		{
			WriteNUInt32(&buffEnd[0], b1);
			WriteNUInt16(&buffEnd[4], b2);
			buffEnd += 6;
		}
	}
	buffEnd[0] = 0;
	this->leng = (UIntOS)(buffEnd - this->v);
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendCSV(UnsafeArray<UnsafeArrayOpt<const UTF8Char>> sarr, UIntOS nStr)
{
	NN<Text::String> s;
	UIntOS i;
	i = 0;
	while (i < nStr)
	{
		if (i > 0)
			this->AppendUTF8Char(',');
		s = Text::String::NewCSVRec(sarr[i].Or(U8STR("")));
		this->AppendC(s->v, s->leng);
		s->Release();
		i++;
	}
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendCSV(UnsafeArray<Text::CStringOptNZ> sarr, UIntOS nStr)
{
	Text::CStringNZ cstr;
	NN<Text::String> s;
	UIntOS i;
	i = 0;
	while (i < nStr)
	{
		if (i > 0)
			this->AppendUTF8Char(',');
		if (sarr[i].SetTo(cstr))
		{
			s = Text::String::NewCSVRec(cstr);
			this->Append(s);
			s->Release();
		}
		i++;
	}
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendToUpper(UnsafeArray<const UTF8Char> s, UIntOS len)
{
	STRINGBUILDER_ALLOCLENG(len);
	this->leng = (UIntOS)(Text::StrToUpperC(this->v + this->leng, s, len) - this->v);
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::AppendToLower(UnsafeArray<const UTF8Char> s, UIntOS len)
{
	STRINGBUILDER_ALLOCLENG(len);
	this->leng = (UIntOS)(Text::StrToLowerC(this->v + this->leng, s, len) - this->v);
	return *this;
}

NN<Text::StringBuilderUTF8> Text::StringBuilderUTF8::RemoveANSIEscapes()
{
	this->leng = (UIntOS)(Text::StrRemoveANSIEscapes(this->v) - this->v);
	return *this;
}
