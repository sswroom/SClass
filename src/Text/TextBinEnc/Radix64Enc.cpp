#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/TextBinEnc/Radix64Enc.h"

Text::TextBinEnc::Radix64Enc::Radix64Enc(const Char *encArr)
{
	UIntOS i = 256;
	UIntOS j;
	while (i-- > 0)
	{
		this->decArr[i] = 0xFF;
	}
	Char c;
	i = 0;
	j = 64;
	while (i < j)
	{
		c = encArr[i];
		this->encArr[i] = c;
		this->decArr[(UInt8)c] = (UInt8)i;
		i++;
	}
}

Text::TextBinEnc::Radix64Enc::~Radix64Enc()
{
}

UIntOS Text::TextBinEnc::Radix64Enc::EncodeBin(NN<Text::StringBuilderUTF8> sb, UnsafeArray<const UInt8> dataBuff, UIntOS buffSize) const
{
	UIntOS outSize;
	UTF8Char sptr[4];
	UIntOS tmp1 = buffSize % 3;
	UIntOS tmp2 = buffSize / 3;
	if (tmp1)
	{
		outSize = tmp2 * 4 + 4;
	}
	else
	{
		outSize = tmp2 * 4;
	}
	if (outSize == 0)
		return 0;
	sb->AllocLeng(outSize);
	while (tmp2-- > 0)
	{
		sptr[0] = (UTF8Char)encArr[dataBuff[0] >> 2];
		sptr[1] = (UTF8Char)encArr[((dataBuff[0] << 4) | (dataBuff[1] >> 4)) & 0x3f];
		sptr[2] = (UTF8Char)encArr[((dataBuff[1] << 2) | (dataBuff[2] >> 6)) & 0x3f];
		sptr[3] = (UTF8Char)encArr[dataBuff[2] & 0x3f];
		sb->AppendC(sptr, 4);
		dataBuff += 3;
	}
	if (tmp1 == 1)
	{
		sptr[0] = (UTF8Char)encArr[dataBuff[0] >> 2];
		sptr[1] = (UTF8Char)encArr[(dataBuff[0] << 4) & 0x3f];
		sb->AppendC(sptr, 2);
	}
	else if (tmp1 == 2)
	{
		sptr[0] = (UTF8Char)encArr[dataBuff[0] >> 2];
		sptr[1] = (UTF8Char)encArr[((dataBuff[0] << 4) | (dataBuff[1] >> 4)) & 0x3f];
		sptr[2] = (UTF8Char)encArr[(dataBuff[1] << 2) & 0x3f];
		sb->AppendC(sptr, 3);
	}
	return outSize;
}

UIntOS Text::TextBinEnc::Radix64Enc::CalcBinSize(Text::CStringNZ str) const
{
	UIntOS cnt = 0;
	UTF8Char c;
	UnsafeArray<const UTF8Char> sbuff = str.v;
	UIntOS len = str.leng;
	while (len-- > 0)
	{
		c = *sbuff++;
		if (c < 0x80 && decArr[c] != 0xff)
		{
			cnt++;
		}
	}
	return cnt * 3 / 4;
}

UIntOS Text::TextBinEnc::Radix64Enc::CalcBinSize(const WChar *sbuff) const
{
	UIntOS cnt = 0;
	WChar c;
	while ((c = *sbuff++) != 0)
	{
		if (c < 0x80 && decArr[c] != 0xff)
		{
			cnt++;
		}
	}
	return cnt * 3 / 4;
}

UIntOS Text::TextBinEnc::Radix64Enc::DecodeBin(Text::CStringNZ str, UnsafeArray<UInt8> dataBuff) const
{
	UIntOS decSize = 0;
	UInt8 b = 0;
	UInt8 b2 = 0;
	UInt8 code;
	UTF8Char c;
	UIntOS len = str.leng;
	UnsafeArray<const UTF8Char> b64Str = str.v;
	while (len-- > 0)
	{
		c = *b64Str++;
		if (c < 0x80)
		{
			code = decArr[c];
			if (code != 0xff)
			{
				switch (b)
				{
				case 0:
					b2 = (UInt8)(code << 2);
					b = 1;
					break;
				case 1:
					*dataBuff = (UInt8)(b2 | (code >> 4));
					b2 = (UInt8)(code << 4);
					dataBuff++;
					decSize++;
					b = 2;
					break;
				case 2:
					*dataBuff = (UInt8)(b2 | (code >> 2));
					b2 = (UInt8)(code << 6);
					dataBuff++;
					decSize++;
					b = 3;
					break;
				case 3:
					*dataBuff = (UInt8)(b2 | code);
					dataBuff++;
					decSize++;
					b = 0;
					break;
				}
			}
		}
	}
	return decSize;
}

UIntOS Text::TextBinEnc::Radix64Enc::DecodeBin(const WChar *b64Str, UnsafeArray<UInt8> dataBuff) const 
{
	UIntOS decSize = 0;
	UInt8 b = 0;
	UInt8 b2 = 0;
	UInt8 code;
	WChar c;
	while ((c = *b64Str++) != 0)
	{
		if (c < 0x80)
		{
			code = decArr[c];
			if (code != 0xff)
			{
				switch (b)
				{
				case 0:
					b2 = (UInt8)(code << 2);
					b = 1;
					break;
				case 1:
					*dataBuff = (UInt8)(b2 | (code >> 4));
					b2 = (UInt8)(code << 4);
					dataBuff++;
					decSize++;
					b = 2;
					break;
				case 2:
					*dataBuff = (UInt8)(b2 | (code >> 2));
					b2 = (UInt8)(code << 6);
					dataBuff++;
					decSize++;
					b = 3;
					break;
				case 3:
					*dataBuff = (UInt8)(b2 | code);
					dataBuff++;
					decSize++;
					b = 0;
					break;
				}
			}
		}
	}
	return decSize;
}

Text::CStringZ Text::TextBinEnc::Radix64Enc::GetName() const
{
	return CSTR("Radix64");
}
