#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"
#include "Text/TextBinEnc/FormEncoding.h"

UInt8 Text::TextBinEnc::FormEncoding::URIAllow[] = {
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
	0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0,
	0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1,
	1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 1,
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

void Text::TextBinEnc::FormEncoding::FormEncode(NN<Text::StringBuilderUTF8> sb, Text::CStringNZ uri)
{
	UInt8 b;
	UIntOS uriLen = uri.leng;
	UnsafeArray<const UTF8Char> uriPtr = uri.v;
	while (uriLen-- > 0)
	{
		b = *uriPtr++;
		if (URIAllow[b])
		{
			sb->AppendChar(b, 1);
		}
		else
		{
			if (b == ' ')
			{
				sb->AppendUTF8Char('+');
			}
			else
			{
				sb->AppendUTF8Char('%');
				sb->AppendHex8(b);
			}
		}
	}
}

void Text::TextBinEnc::FormEncoding::FormDecode(NN<Text::StringBuilderUTF8> sb, Text::CStringNZ uri)
{
	UInt8 v;
	UIntOS uriLen = uri.leng;
	UnsafeArray<const UTF8Char> uriPtr = uri.v;
	UTF8Char c;
	while (uriLen-- > 0)
	{
		c = *uriPtr++;
		if (c == '+')
		{
			sb->AppendUTF8Char(' ');
		}
		else if (c == '%')
		{
			if (uriLen < 2)
			{
				sb->AppendUTF8Char(c);
			}
			else
			{
				c = *uriPtr++;
				uriLen--;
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
					sb->AppendUTF8Char('%');
					sb->AppendUTF8Char(c);
					c = 0;
				}
				if (c)
				{
					c = *uriPtr++;
					uriLen--;
					if (c >= 0x30 && c <= 0x39)
					{
						sb->AppendUTF8Char((UInt8)((v << 4) + (c - 0x30)));
					}
					else if (c >= 0x41 && c <= 0x46)
					{
						sb->AppendUTF8Char((UInt8)((v << 4) + (c - 0x37)));
					}
					else if (c >= 0x61 && c <= 0x66)
					{
						sb->AppendUTF8Char((UInt8)((v << 4) + (c - 0x57)));
					}
					else
					{
						sb->AppendUTF8Char('%');
						sb->AppendUTF8Char(uriPtr[-2]);
						sb->AppendUTF8Char(c);
					}
				}
			}
		}
		else
		{
			sb->AppendUTF8Char(c);
		}
	}
}

UnsafeArray<UTF8Char> Text::TextBinEnc::FormEncoding::FormEncode(UnsafeArray<UTF8Char> buff, Text::CStringNZ uri)
{
	UnsafeArray<const UTF8Char> src = uri.v;
	UIntOS srcLen = uri.leng;
	UInt8 b;
	UnsafeArray<UTF8Char> dest;

	dest = buff;
	while (srcLen-- > 0)
	{
		b = *src++;
		if (URIAllow[b])
		{
			*dest++ = b;
		}
		else
		{
			if (b == ' ')
			{
				*dest++ = '+';
			}
			else
			{
				*dest++ = '%';
				*dest++ = (UTF8Char)MyString_STRHEXARR[b >> 4];
				*dest++ = (UTF8Char)MyString_STRHEXARR[b & 15];
			}
		}
	}
	*dest = 0;
	return dest;
}

UnsafeArray<UTF8Char> Text::TextBinEnc::FormEncoding::FormDecode(UnsafeArray<UTF8Char> buff, Text::CStringNZ uri)
{
	UnsafeArray<UInt8> dest;
	UIntOS srcLen = uri.leng;
	UnsafeArray<const UTF8Char> src = uri.v;
	UInt8 v;
	UTF8Char c;
	dest = buff;

	while (srcLen-- > 0)
	{
		c = *src++;
		if (c == '+')
		{
			*dest++ = ' ';
		}
		else if (c == '%')
		{
			if (srcLen < 2)
			{
				*dest++ = (UInt8)c;
			}
			else
			{
				c = *src++;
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
					*dest++ = '%';
					src--;
					c = 0;
				}
				if (c)
				{
					c = *src++;
					srcLen -= 2;
					if (c >= 0x30 && c <= 0x39)
					{
						*dest++ = (UInt8)((v << 4) + (c - 0x30));
					}
					else if (c >= 0x41 && c <= 0x46)
					{
						*dest++ = (UInt8)((v << 4) + (c - 0x37));
					}
					else if (c >= 0x61 && c <= 0x66)
					{
						*dest++ = (UInt8)((v << 4) + (c - 0x57));
					}
					else
					{
						*dest++ = '%';
						*dest++ = (UInt8)src[-2];
						src--;
						srcLen++;
					}
				}
			}
		}
		else
		{
			*dest++ = (UInt8)c;
		}
	}
	*dest = 0;
	return dest;
}

Text::TextBinEnc::FormEncoding::FormEncoding()
{
}

Text::TextBinEnc::FormEncoding::~FormEncoding()
{
}

UIntOS Text::TextBinEnc::FormEncoding::EncodeBin(NN<Text::StringBuilderUTF8> sb, UnsafeArray<const UInt8> dataBuff, UIntOS buffSize) const
{
	UIntOS initLen = sb->GetCharCnt();
	FormEncode(sb, Text::CStringNN(dataBuff, buffSize));
	return sb->GetCharCnt() - initLen;
}

UIntOS Text::TextBinEnc::FormEncoding::CalcBinSize(Text::CStringNZ s) const
{
	UTF8Char c;
	UIntOS retSize = 0;
	UIntOS strLen = s.leng;
	UnsafeArray<const UTF8Char> str = s.v;
	while (strLen-- > 0)
	{
		c = *str++;
		if (c == '+')
		{
		}
		else if (c == '%' && strLen >= 2)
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

UIntOS Text::TextBinEnc::FormEncoding::DecodeBin(Text::CStringNZ s, UnsafeArray<UInt8> dataBuff) const
{
	UInt8 v;
	UTF8Char c;
	UIntOS retSize = 0;
	UIntOS strLen = s.leng;
	UnsafeArray<const UTF8Char> str = s.v;

	while (strLen-- > 0)
	{
		c = *str++;
		if (c == '+')
		{
			*dataBuff++ = ' ';
		}
		else if (c == '%' && strLen >= 2)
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

Text::CStringZ Text::TextBinEnc::FormEncoding::GetName() const
{
	return CSTR("Form Encoding");
}
