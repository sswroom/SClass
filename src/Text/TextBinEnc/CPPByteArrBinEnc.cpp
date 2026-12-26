#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/TextBinEnc/CPPByteArrBinEnc.h"

Text::TextBinEnc::CPPByteArrBinEnc::CPPByteArrBinEnc()
{
}

Text::TextBinEnc::CPPByteArrBinEnc::~CPPByteArrBinEnc()
{
}

UIntOS Text::TextBinEnc::CPPByteArrBinEnc::EncodeBin(NN<Text::StringBuilderUTF8> sb, UnsafeArray<const UInt8> dataBuff, UIntOS buffSize) const
{
	UIntOS size = sb->GetCharCnt();
	UIntOS i = 0;
	while (i < buffSize)
	{
		if (i > 0)
		{
			sb->AppendC(UTF8STRC(", "));
			if ((i & 15) == 0)
			{
				sb->AppendC(UTF8STRC("\r\n"));
			}
		}
		sb->AppendC(UTF8STRC("0x"));
		sb->AppendHex8(dataBuff[i]);
		i++;
	}
	return sb->GetCharCnt() - size;
}

UIntOS Text::TextBinEnc::CPPByteArrBinEnc::CalcBinSize(Text::CStringNZ s) const
{
	UIntOS cnt = 0;
	UTF8Char c;
	UnsafeArray<const UTF8Char> str = s.v;
	UnsafeArray<const UTF8Char> end = s.GetEndPtr();
	while (str < end)
	{
		c = *str++;
		if (c == '0' && str < end && str[0] == 'x')
		{
			str++;
			if (str == end)
			{
				cnt++;
				break;
			}
			c = *str++;
			if (c >= '0' && c <= '9')
			{
			}
			else if (c >= 'A' && c <= 'F')
			{
			}
			else if (c >= 'a' && c <= 'f')
			{
			}
			else
			{
				str--;
				continue;
			}
			if (str == end)
			{
				cnt++;
				break;
			}
			c = *str++;
			if (c >= '0' && c <= '9')
			{
			}
			else if (c >= 'A' && c <= 'F')
			{
			}
			else if (c >= 'a' && c <= 'f')
			{
			}
			else
			{
				str--;
				cnt++;
				continue;
			}
			cnt++;
			continue;
		}
		else if (c >= '0' && c <= '9')
		{
			while (str < end)
			{
				c = *str;
				if (c >= '0' && c <= '9')
				{
					str++;
				}
				else
				{
					break;
				}
			}
			cnt++;
		}
	}
	return cnt;
}

UIntOS Text::TextBinEnc::CPPByteArrBinEnc::DecodeBin(Text::CStringNZ s, UnsafeArray<UInt8> dataBuff) const
{
	UnsafeArray<UInt8> startPtr = dataBuff;
	UTF8Char c;
	UInt8 b = 0;
	UnsafeArray<const UTF8Char> str = s.v;
	UnsafeArray<const UTF8Char> end = s.GetEndPtr();
	while (str < end)
	{
		c = *str++;
		if (c == '0' && str < end && str[0] == 'x')
		{
			str++;
			if (str == end)
			{
				break;
			}
			c = *str++;
			if (c >= '0' && c <= '9')
			{
				b = (UInt8)(c - 0x30);
			}
			else if (c >= 'A' && c <= 'F')
			{
				b = (UInt8)(c - 0x37);
			}
			else if (c >= 'a' && c <= 'f')
			{
				b = (UInt8)(c - 0x57);
			}
			else
			{
				str--;
				continue;
			}
			if (str == end)
			{
				*dataBuff++ = b;
				break;
			}
			c = *str++;
			if (c >= '0' && c <= '9')
			{
				b = (UInt8)((b << 4) | (c - 0x30));
			}
			else if (c >= 'A' && c <= 'F')
			{
				b = (UInt8)((b << 4) | (c - 0x37));
			}
			else if (c >= 'a' && c <= 'f')
			{
				b = (UInt8)((b << 4) | (c - 0x57));
			}
			else
			{
				*dataBuff++ = b;
				str--;
				continue;
			}
			*dataBuff++ = b;
			continue;
		}
		else if (c >= '0' && c <= '9')
		{
			b = (UInt8)(c - 0x30);
			while (str < end)
			{
				c = *str;
				if (c >= '0' && c <= '9')
				{
					b = (UInt8)(b * 10 + (c - 0x30));
					str++;
				}
				else
				{
					break;
				}
			}
			*dataBuff++ = b;
		}
	}
	return (UIntOS)(dataBuff - startPtr);
}

Text::CStringZ Text::TextBinEnc::CPPByteArrBinEnc::GetName() const
{
	return CSTR("CPP Byte Arr");
}
