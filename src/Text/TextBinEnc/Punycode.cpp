#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"
#include "Text/MyStringW.h"
#include "Text/TextBinEnc/Punycode.h"

#define BASE 36
#define TMIN 1
#define TMAX 26
#define SKEW 38
#define DAMP 700

UIntOS Text::TextBinEnc::Punycode::Adapt(UIntOS delta, UIntOS numPoints, Bool firstTime)
{
	UIntOS k;

	delta = firstTime ? (delta / DAMP) : (delta >> 1);
	delta += delta / numPoints;

	k = 0;
	while (delta > ((BASE - TMIN) * TMAX) / 2)
	{
		delta /= BASE - 1;
		k += BASE;
	}

	return k + (BASE - TMIN + 1) * delta / (delta + SKEW);
}

UTF8Char Text::TextBinEnc::Punycode::EncodeDigit(UIntOS digit)
{
	if (digit < 26)
		return (UTF8Char)('a' + digit);
	return (UTF8Char)('0' + digit - 26);
}

UnsafeArray<UTF8Char> Text::TextBinEnc::Punycode::EncodeLabel(UnsafeArray<UTF8Char> buff, UnsafeArray<const UTF32Char> str, UIntOS strLen)
{
	UIntOS n = 128;
	UIntOS delta = 0;
	UIntOS bias = 72;
	UIntOS h = 0;
	UIntOS b = 0;
	UIntOS i;
	UIntOS k;
	UIntOS t;
	UIntOS m;
	UIntOS q;
	UIntOS cp;

	for (i = 0; i < strLen; i++)
	{
		cp = (UIntOS)str[i];
		if (cp < 128)
		{
			*buff++ = (UTF8Char)cp;
			b++;
		}
	}
	h = b;
	if (b > 0)
		*buff++ = '-';

	while (h < strLen)
	{
		m = 0x10FFFF;
		for (i = 0; i < strLen; i++)
		{
			cp = (UIntOS)str[i];
			if (cp >= n && cp < m)
				m = cp;
		}
		delta += (m - n) * (h + 1);
		n = m;

		for (i = 0; i < strLen; i++)
		{
			cp = (UIntOS)str[i];
			if (cp < n)
			{
				delta++;
				continue;
			}
			if (cp != n)
				continue;

			q = delta;
			k = BASE;
			while (true)
			{
				t = (k <= bias)?TMIN:((k >= bias + TMAX)?TMAX:k - bias);
				if (q < t)
					break;
				*buff++ = EncodeDigit(t + ((q - t) % (BASE - t)));
				q = (q - t) / (BASE - t);
				k += BASE;
			}
			*buff++ = EncodeDigit(q);
			bias = Adapt(delta, h + 1, h == b);
			delta = 0;
			h++;
		}

		delta++;
		n++;
	}
	return buff;
}

UnsafeArray<UTF8Char> Text::TextBinEnc::Punycode::Encode(UnsafeArray<UTF8Char> buff, Text::CStringNZ strToEnc)
{
	UIntOS cpCnt = Text::StrUTF8_UTF32CntC(strToEnc.v, strToEnc.leng);
	UnsafeArray<UTF32Char> cpBuff = MemAllocArr(UTF32Char, cpCnt + 1);
	Text::StrUTF8_UTF32C(cpBuff, strToEnc.v, strToEnc.leng, 0);

	UIntOS labelStart = 0;
	UIntOS i;
	UIntOS j;
	for (i = 0; i <= cpCnt; i++)
	{
		if (i == cpCnt || cpBuff[i] == '.')
		{
			Bool hasNonAscii = false;
			for (j = labelStart; j < i; j++)
			{
				if (cpBuff[j] >= 128)
				{
					hasNonAscii = true;
					break;
				}
			}

			if (hasNonAscii)
			{
				*buff++ = 'x';
				*buff++ = 'n';
				*buff++ = '-';
				*buff++ = '-';
				buff = EncodeLabel(buff, cpBuff + labelStart, i - labelStart);
			}
			else
			{
				for (j = labelStart; j < i; j++)
					*buff++ = (UTF8Char)cpBuff[j];
			}

			if (i < cpCnt)
				*buff++ = '.';
			labelStart = i + 1;
		}
	}
	*buff = 0;
	MemFreeArr(cpBuff);
	return buff;
}

UnsafeArray<UTF8Char> Text::TextBinEnc::Punycode::Decode(UnsafeArray<UTF8Char> buff, UnsafeArray<const UTF8Char> strToDec, UIntOS strLen)
{
	UTF8Char c;
	UnsafeArray<UTF32Char> tmpBuff = MemAllocArr(UTF32Char, strLen + 1);
	while (strLen > 0)
	{
		if (strLen >= 4 && (strToDec[0] == 'X' || strToDec[0] == 'x') && (strToDec[1] == 'n' || strToDec[1] == 'N') && strToDec[2] == '-' && strToDec[3] == '-')
		{
			strToDec += 4;
			strLen -= 4;
			UnsafeArray<const UTF8Char> sptr;
			UnsafeArray<const UTF8Char> sptrEnd;

			UIntOS n = 128;//initial_n
			UIntOS i = 0;
			UIntOS bias = 72;//initial_bias

			UIntOS destSize = 0;
			UIntOS lastMinus = 0;
			sptr = strToDec;
			sptrEnd = strToDec + strLen;
			while (sptr < sptrEnd)
			{
				c = *sptr;
				if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))
				{
					sptr++;
				}
				else if (c == '-')
				{
					lastMinus = (UIntOS)(sptr - strToDec);
					sptr++;
				}
				else
					break;
			}

			if (lastMinus > 0)
			{
				sptr = &strToDec[lastMinus];
				while (strToDec < sptr)
				{
					tmpBuff[destSize] = *strToDec++;
					destSize++;
				}
				strToDec = sptr + 1;
			}
			UIntOS digit;
			UIntOS t;
			UIntOS out = destSize;
			while (sptrEnd > strToDec)
			{
				c = *strToDec;
				if ((c < 'a' || c > 'z') && (c < 'A' || c > 'Z') && (c < '0' || c > '9'))
				{
					break;
				}
				UIntOS oldi = i;
				UIntOS w = 1;
				UIntOS k = BASE; //base;
				while (strToDec < sptrEnd)
				{
					c = *strToDec;
					if (c >= 'a' && c <= 'z')
					{
						digit = (UIntOS)(c - 'a');
					}
					else if (c >= 'A' && c <= 'Z')
					{
						digit = (UIntOS)(c - 'A');
					}
					else if (c >= '0' && c <= '9')
					{
						digit = (UIntOS)(c - '0' + 26);
					}
					else
					{
						break;
					}
					strToDec++;

					i += digit * w;
					t = (k <= bias)?TMIN:((k >= bias + TMAX)?TMAX:k - bias);
					if (digit < t)
						break;
					w = w * (BASE - t);
					k += BASE; //base;
				}

				bias = Adapt(i - oldi, out + 1, oldi == 0);
				n += i / (out + 1);
				i %= (out + 1);

				MemCopyO(&tmpBuff[i + 1], &tmpBuff[i], (destSize - i) * sizeof(UTF32Char));
				tmpBuff[i] = (UTF32Char)n;
				destSize++;
				i++;
				out++;
			}
			buff = Text::StrUTF32_UTF8C(buff, tmpBuff, destSize);
			strLen = (UIntOS)(sptrEnd - strToDec);
		}
		else
		{
			while (strLen > 0)
			{
				c = *strToDec++;
				*buff++ = c;
				strLen--;

				if (c == '.')
				{
					break;
				}
			}
		}
	}
	*buff = 0;
	MemFreeArr(tmpBuff);
	return buff;
}

Text::TextBinEnc::Punycode::Punycode()
{
}

Text::TextBinEnc::Punycode::~Punycode()
{
}

UIntOS Text::TextBinEnc::Punycode::EncodeBin(NN<Text::StringBuilderUTF8> sb, UnsafeArray<const UInt8> dataBuff, UIntOS buffSize) const
{
	sb->AppendC(dataBuff, buffSize);
	return buffSize;
}

UIntOS Text::TextBinEnc::Punycode::CalcBinSize(Text::CStringNZ str) const
{
	UnsafeArray<UTF8Char> buff = MemAllocArr(UTF8Char, str.leng * 6 + 1);
	UIntOS size = (UIntOS)(Decode(buff, str.v, str.leng) - buff);
	MemFreeArr(buff);
	return size;
}

UIntOS Text::TextBinEnc::Punycode::DecodeBin(Text::CStringNZ str, UnsafeArray<UInt8> dataBuff) const
{
	return (UIntOS)(Decode(dataBuff, str.v, str.leng) - dataBuff);
}

Text::CStringZ Text::TextBinEnc::Punycode::GetName() const
{
	return CSTR("Punycode");
}
