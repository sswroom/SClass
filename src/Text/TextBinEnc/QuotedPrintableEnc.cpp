#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/TextBinEnc/QuotedPrintableEnc.h"

Text::TextBinEnc::QuotedPrintableEnc::QuotedPrintableEnc()
{
}

Text::TextBinEnc::QuotedPrintableEnc::~QuotedPrintableEnc()
{
}

UIntOS Text::TextBinEnc::QuotedPrintableEnc::EncodeBin(NN<Text::StringBuilderUTF8> sb, UnsafeArray<const UInt8> dataBuff, UIntOS buffSize) const
{
	UTF8Char sbuff[78];
	UIntOS lineCnt = 0;
	UInt8 b;
	UIntOS retCnt = 0;
	while (buffSize-- > 0)
	{
		b = *dataBuff++;
		if (b == 13 || b == 10)
		{
			sbuff[lineCnt] = b;
			sbuff[lineCnt + 1] = 0;
			sb->AppendC(sbuff, lineCnt + 1);
			retCnt += lineCnt + 1;
			lineCnt = 0;
		}
		else if (b >= 32 && b <= 126)
		{
			if (lineCnt < 75)
			{
				sbuff[lineCnt] = b;
				lineCnt++;
			}
			else
			{
				if (buffSize > 0 && (dataBuff[0] == 13 || dataBuff[0] == 10))
				{
					sbuff[lineCnt] = b;
					lineCnt++;
				}
				else
				{
					sbuff[lineCnt] = '=';
					sbuff[lineCnt + 1] = 13;
					sbuff[lineCnt + 2] = 10;
					sbuff[lineCnt + 3] = 0;
					sb->AppendC(sbuff, lineCnt + 2);
					retCnt += lineCnt + 2;
					sbuff[0] = b;
					lineCnt = 1;
				}
			}
		}
		else
		{
			if (lineCnt < 73)
			{
				sbuff[lineCnt] = '=';
				Text::StrHexByte(&sbuff[lineCnt + 1], b);
				lineCnt += 3;
			}
			else
			{
				if (buffSize > 0 && (dataBuff[0] == 13 || dataBuff[0] == 10))
				{
					sbuff[lineCnt] = '=';
					Text::StrHexByte(&sbuff[lineCnt + 1], b);
					lineCnt += 3;
				}
				else
				{
					sbuff[lineCnt] = '=';
					sbuff[lineCnt + 1] = 13;
					sbuff[lineCnt + 2] = 10;
					sbuff[lineCnt + 3] = 0;
					sb->AppendC(sbuff, lineCnt + 2);
					retCnt += lineCnt + 2;
					sbuff[0] = '=';
					Text::StrHexByte(&sbuff[1], b);
					lineCnt = 3;
				}
			}
		}
	}
	if (lineCnt != 0)
	{
		sbuff[lineCnt] = 0;
		sb->AppendC(sbuff, lineCnt);
		retCnt += lineCnt;
	}
	return retCnt;
}

UIntOS Text::TextBinEnc::QuotedPrintableEnc::CalcBinSize(Text::CStringNZ str) const
{
	UIntOS cnt = 0;
	UTF8Char c;
	UnsafeArray<const UTF8Char> sbuff = str.v;
	UIntOS len = str.leng;
	while (len-- > 0)
	{
		c = *sbuff++;
		if (c == '=')
		{
			if (len >= 2 && sbuff[0] == '\r' && sbuff[1] == '\n')
			{
				sbuff += 2;
				len -= 2;
			}
			else if (len >= 1 && (sbuff[0] == '\r' || sbuff[0] == '\n'))
			{
				sbuff += 1;
				len -= 1;
			}
			else if (len >= 2)
			{
				sbuff += 2;
				len -= 2;
				cnt++;
			}
		}
		else
		{
			cnt++;
		}
	}
	return cnt;
}

UIntOS Text::TextBinEnc::QuotedPrintableEnc::DecodeBin(Text::CStringNZ s, UnsafeArray<UInt8> dataBuff) const
{
	UIntOS cnt = 0;
	UTF8Char c;
	UnsafeArray<const UTF8Char> b64Str = s.v;
	UIntOS len = s.leng;
	while (len-- > 0)
	{
		c = *b64Str++;
		if (c == '=')
		{
			if (len >= 2 && b64Str[0] == '\r' && b64Str[1] == '\n')
			{
				b64Str += 2;
				len -= 2;
			}
			else if (len >= 1 && (b64Str[0] == '\r' || b64Str[0] == '\n'))
			{
				b64Str += 1;
				len -= 1;
			}
			else if (len >= 2)
			{
				*dataBuff++ = Text::StrHex2UInt8C(b64Str);
				b64Str += 2;
				len -= 2;
				cnt++;
			}
		}
		else
		{
			*dataBuff++ = c;
			cnt++;
		}
	}
	return cnt;
}

Text::CStringZ Text::TextBinEnc::QuotedPrintableEnc::GetName() const
{
	return CSTR("QuotedPrintable");
}
