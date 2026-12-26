#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"
#include "Text/TextBinEnc/URIEncoding.h"

static UInt8 URIAllowRes[] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 1, 1, 0, 1, 0, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 0, 1,
	0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 1, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

UnsafeArray<UTF8Char> Text::TextBinEnc::URIEncoding::URIEncode(UnsafeArray<UTF8Char> buff, UnsafeArray<const UTF8Char> uri)
{
	UIntOS b;
	UnsafeArray<UTF8Char> dest;

	dest = buff;
	while ((b = *uri) != 0)
	{
		if (URIAllowRes[b])
		{
			*dest++ = (UTF8Char)b;
		}
		else
		{
			dest[0] = '%';
			dest[1] = (UTF8Char)MyString_STRHEXARR[b >> 4];
			dest[2] = (UTF8Char)MyString_STRHEXARR[b & 15];
			dest += 3;
		}
		uri++;
	}
	*dest = 0;
	return dest;
}

UnsafeArray<UTF8Char> Text::TextBinEnc::URIEncoding::URIDecode(UnsafeArray<UTF8Char> buff, UnsafeArray<const UTF8Char> uri)
{
	UnsafeArray<UTF8Char> dest;
	UTF8Char v;
	UTF8Char c;
	dest = buff;

	while ((c = *uri++) != 0)
	{
		if (c == '%')
		{
			if (uri[0] == 0 || uri[1] == 0)
			{
				*dest++ = (UInt8)c;
			}
			else
			{
				c = *uri++;
				if (c >= 0x30 && c <= 0x39)
				{
					v = (UTF8Char)(c - 0x30);
				}
				else if (c >= 0x41 && c <= 0x46)
				{
					v = (UTF8Char)(c - 0x37);
				}
				else if (c >= 0x61 && c <= 0x66)
				{
					v = (UTF8Char)(c - 0x57);
				}
				else
				{
					dest[0] = '%';
					dest[1] = c;
					c = 0;
					dest += 2;
				}
				if (c)
				{
					c = *uri++;
					if (c >= 0x30 && c <= 0x39)
					{
						*dest++ = (UTF8Char)((v << 4) + (c - 0x30));
					}
					else if (c >= 0x41 && c <= 0x46)
					{
						*dest++ = (UTF8Char)((v << 4) + (c - 0x37));
					}
					else if (c >= 0x61 && c <= 0x66)
					{
						*dest++ = (UTF8Char)((v << 4) + (c - 0x57));
					}
					else
					{
						dest[0] = '%';
						dest[1] = uri[-2];
						dest[2] = c;
						dest += 3;
					}
				}
			}
		}
		else
		{
			*dest++ = c;
		}
	}
	*dest = 0;
	return dest;
}


UnsafeArray<UTF8Char> Text::TextBinEnc::URIEncoding::URIEncode(UnsafeArray<UTF8Char> buff, Text::CStringNZ uri)
{
	UIntOS b;
	UnsafeArray<UTF8Char> dest;
	UnsafeArray<const UTF8Char> u = uri.v;
	UIntOS len = uri.leng;
	dest = buff;
	while (len-- > 0)
	{
		b = *u;
		if (URIAllowRes[b])
		{
			*dest++ = (UTF8Char)b;
		}
		else
		{
			dest[0] = '%';
			dest[1] = (UTF8Char)MyString_STRHEXARR[b >> 4];
			dest[2] = (UTF8Char)MyString_STRHEXARR[b & 15];
			dest += 3;
		}
		u++;
	}
	*dest = 0;
	return dest;
}

UnsafeArray<UTF8Char> Text::TextBinEnc::URIEncoding::URIDecode(UnsafeArray<UTF8Char> buff, Text::CStringNZ uri)
{
	UnsafeArray<UTF8Char> dest;
	UTF8Char v;
	UTF8Char c;
	UnsafeArray<const UTF8Char> u = uri.v;
	UIntOS len = uri.leng;
	dest = buff;

	while (len-- > 0)
	{
		c = *u++;
		if (c == '%')
		{
			if (len < 2)
			{
				*dest++ = (UInt8)c;
			}
			else
			{
				c = *u++;
				if (c >= 0x30 && c <= 0x39)
				{
					v = (UTF8Char)(c - 0x30);
				}
				else if (c >= 0x41 && c <= 0x46)
				{
					v = (UTF8Char)(c - 0x37);
				}
				else if (c >= 0x61 && c <= 0x66)
				{
					v = (UTF8Char)(c - 0x57);
				}
				else
				{
					dest[0] = '%';
					dest[1] = c;
					c = 0;
					dest += 2;
				}
				len -= 1;
				if (c)
				{
					c = *u++;
					if (c >= 0x30 && c <= 0x39)
					{
						*dest++ = (UTF8Char)((v << 4) + (c - 0x30));
					}
					else if (c >= 0x41 && c <= 0x46)
					{
						*dest++ = (UTF8Char)((v << 4) + (c - 0x37));
					}
					else if (c >= 0x61 && c <= 0x66)
					{
						*dest++ = (UTF8Char)((v << 4) + (c - 0x57));
					}
					else
					{
						dest[0] = '%';
						dest[1] = u[-2];
						dest[2] = c;
						dest += 3;
					}
					len -= 1;
				}
			}
		}
		else
		{
			*dest++ = c;
		}
	}
	*dest = 0;
	return dest;
}

Text::TextBinEnc::URIEncoding::URIEncoding()
{
}

Text::TextBinEnc::URIEncoding::~URIEncoding()
{
}

UIntOS Text::TextBinEnc::URIEncoding::EncodeBin(NN<Text::StringBuilderUTF8> sb, UnsafeArray<const UInt8> dataBuff, UIntOS buffSize) const
{
	UInt8 b;
	UIntOS initLen = sb->GetCharCnt();

	while (buffSize-- > 0)
	{
		b = *dataBuff++;
		if (URIAllowRes[b])
		{
			sb->AppendChar(b, 1);
		}
		else
		{
			sb->AppendUTF8Char('%');
			sb->AppendHex8(b);
		}
	}
	return sb->GetCharCnt() - initLen;

}

UIntOS Text::TextBinEnc::URIEncoding::CalcBinSize(Text::CStringNZ s) const
{
	UTF8Char c;
	UIntOS retSize = 0;
	UIntOS strLen = s.leng;
	UnsafeArray<const UTF8Char> str = s.v;
	while (strLen-- > 0)
	{
		c = *str++;
		if (c == '%' && strLen >= 2)
		{
			c = str[0];
			if ((c >= 0x30 && c <= 0x39) || (c >= 0x41 && c <= 0x46) || (c >= 0x61 && c <= 0x66))
			{
				c = str[1];
				if ((c >= 0x30 && c <= 0x39) || (c >= 0x41 && c <= 0x46) || (c >= 0x61 && c <= 0x66))
				{
					strLen -= 2;
					str += 2;
				}
			}
		}
		retSize++;
	}
	return retSize;

}

UIntOS Text::TextBinEnc::URIEncoding::DecodeBin(Text::CStringNZ s, UnsafeArray<UInt8> dataBuff) const
{
	UInt8 v;
	UTF8Char c;
	UIntOS retSize = 0;
	UnsafeArray<const UTF8Char> str = s.v;
	UIntOS strLen = s.leng;

	while (strLen-- > 0)
	{
		c = *str++;
		if (c == '%' && strLen >= 2)
		{
			c = str[0];
			if (c >= 0x30 && c <= 0x39)
			{
				v = (UInt8)(c - 0x30);
			}
			else if (c >= 0x41 && c <= 0x46)
			{
				v = (UInt8)(c - 0x37);
			}
			else if (c >= 0x61 && c <= 0x66)
			{
				v = (UInt8)(c - 0x57);
			}
			else
			{
				*dataBuff++ = '%';
				c = 0;
			}
			if (c)
			{
				c = str[1];
				if (c >= 0x30 && c <= 0x39)
				{
					*dataBuff++ = (UInt8)((v << 4) + (c - 0x30));
					str += 2;
					strLen -= 2;
				}
				else if (c >= 0x41 && c <= 0x46)
				{
					*dataBuff++ = (UInt8)((v << 4) + (c - 0x37));
					str += 2;
					strLen -= 2;
				}
				else if (c >= 0x61 && c <= 0x66)
				{
					*dataBuff++ = (UInt8)((v << 4) + (c - 0x57));
					str += 2;
					strLen -= 2;
				}
				else
				{
					*dataBuff++ = '%';
				}
			}
		}
		else
		{
			*dataBuff++ = (UInt8)c;
		}
		retSize++;
	}
	return retSize;
}

Text::CStringZ Text::TextBinEnc::URIEncoding::GetName() const
{
	return CSTR("URI Encoding");
}
