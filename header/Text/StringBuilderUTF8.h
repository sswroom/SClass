#ifndef _SM_TEXT_STRINGBUILDERUTF8
#define _SM_TEXT_STRINGBUILDERUTF8
#include "MyMemory.h"
#include "Data/ArrayIterator.hpp"
#include "Data/ByteArray.h"
#include "Data/DateTime.h"
#include "Data/Timestamp.h"
#include "Math/Math_C.h"
#include "Text/LineBreakType.h"
#include "Text/PString.h"
#include "Text/String.h"

namespace Text
{
	class StringBuilderUTF8 : public Text::PString
	{
	private:
		UIntOS buffSize;
	public:
		StringBuilderUTF8()
		{
			this->buffSize = 1024;
			this->v = MemAllocArr(UTF8Char, this->buffSize + 1);
			this->leng = 0;
			this->v[0] = 0;
		}

		StringBuilderUTF8(Text::CStringNZ s)
		{
			this->buffSize = s.leng;
			if (this->buffSize == 0)
				this->buffSize = 1;
			this->v = MemAllocArr(UTF8Char, this->buffSize + 1);
			this->leng = s.leng;
			s.ConcatTo(this->v);
		}

		~StringBuilderUTF8()
		{
			MemFreeArr(this->v);
		}

		void AllocLeng(UIntOS leng)
		{
			if (leng + this->leng > this->buffSize)
			{
				this->buffSize <<= 1;
				while (leng + this->leng > this->buffSize)
				{
					this->buffSize <<= 1;
				}
				UnsafeArray<UTF8Char> newStr = MemAllocArr(UTF8Char, this->buffSize + 1);
				MemCopyNO(newStr.Ptr(), this->v.Ptr(), this->leng + 1);
				MemFreeArr(this->v);
				this->v = newStr;
			}
		}

		NN<StringBuilderUTF8> Append(NN<Text::StringBase<UTF8Char>> s);
		NN<StringBuilderUTF8> Append(NN<Text::StringBase<const UTF8Char>> s);
		NN<StringBuilderUTF8> Append(NN<Text::String> s);
		NN<StringBuilderUTF8> Append(const Text::StringBase<UTF8Char> &s);
		NN<StringBuilderUTF8> Append(const Text::CStringZ &s);
		NN<StringBuilderUTF8> Append(const Text::CStringNZ &s);
		NN<StringBuilderUTF8> AppendOpt(Optional<Text::String> s);
		NN<StringBuilderUTF8> AppendOpt(Text::CStringOptNZ s);
		NN<StringBuilderUTF8> AppendW(UnsafeArray<const WChar> s);
		NN<StringBuilderUTF8> AppendW(UnsafeArray<const WChar> s, UIntOS len);
		NN<StringBuilderUTF8> AppendUTF16(UnsafeArray<const UTF16Char> s);
		NN<StringBuilderUTF8> AppendUTF16(UnsafeArray<const UTF16Char> s, UIntOS utf16Cnt);
		NN<StringBuilderUTF8> AppendUTF16LE(UnsafeArray<const UInt8> s, UIntOS utf16Cnt);
		NN<StringBuilderUTF8> AppendUTF16LES(UnsafeArray<const UInt8> s, UIntOS maxUTF16Cnt);
		NN<StringBuilderUTF8> AppendUTF16BE(UnsafeArray<const UInt8> s, UIntOS utf16Cnt);
		NN<StringBuilderUTF8> AppendUTF32(UnsafeArray<const UTF32Char> s);
		NN<StringBuilderUTF8> AppendUTF32(UnsafeArray<const UTF32Char> s, UIntOS utf32Cnt);
		NN<StringBuilderUTF8> AppendSlow(UnsafeArrayOpt<const UTF8Char> s);

		NN<StringBuilderUTF8> AppendS(UnsafeArray<const UTF8Char> s, UIntOS maxLen);
		NN<StringBuilderUTF8> AppendUTF8Char(UTF8Char c)
		{
			this->AllocLeng(1);
			this->v[this->leng] = c;
			this->v[this->leng + 1] = 0;
			this->leng++;
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendChar(UTF32Char c, UIntOS repCnt);

		NN<StringBuilderUTF8> AppendNE(UnsafeArray<const UTF8Char> s, UIntOS charCnt)
		{
			this->AllocLeng(charCnt);
			MemCopyNOShort(&this->v[this->leng], s.Ptr(), charCnt);
			this->leng += charCnt;
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendNE2(UnsafeArray<const UTF8Char> str1, UIntOS len1, UnsafeArray<const UTF8Char> str2, UIntOS len2)
		{
			UIntOS tlen = len1 + len2;
			this->AllocLeng(tlen);
			UnsafeArray<UTF8Char> dptr = &this->v[this->leng];
			MemCopyNOShort(dptr.Ptr(), str1.Ptr(), len1);
			dptr += len1;
			MemCopyNOShort(dptr.Ptr(), str2.Ptr(), len2);
			dptr += len2;
			this->leng += tlen;
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendNE(Text::StringBase<UTF8Char> *s)
		{
			UIntOS charCnt = s->leng;
			this->AllocLeng(charCnt);
			MemCopyNOShort(&this->v[this->leng], s->v.Ptr(), charCnt);
			this->leng += charCnt;
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendC(UnsafeArray<const UTF8Char> s, UIntOS charCnt)
		{
			this->AllocLeng(charCnt);
			MemCopyNOShort(&this->v[this->leng], s.Ptr(), charCnt);
			this->leng += charCnt;
			this->v[this->leng] = 0;
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendC2(UnsafeArray<const UTF8Char> str1, UIntOS len1, UnsafeArray<const UTF8Char> str2, UIntOS len2)
		{
			UIntOS tlen = len1 + len2;
			this->AllocLeng(tlen);
			UnsafeArray<UTF8Char> dptr = &this->v[this->leng];
			MemCopyNOShort(dptr.Ptr(), str1.Ptr(), len1);
			dptr += len1;
			MemCopyNOShort(dptr.Ptr(), str2.Ptr(), len2);
			dptr += len2;
			dptr[0] = 0;
			this->leng += tlen;
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendP(UnsafeArray<const UTF8Char> str, UnsafeArray<const UTF8Char> strEnd)
		{
			return AppendC(str, (UIntOS)(strEnd - str));
		}

		NN<StringBuilderUTF8> AppendI16(Int16 iVal)
		{
			this->AllocLeng(6);
			this->leng = (UIntOS)(Text::StrInt16(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendU16(UInt16 iVal)
		{
			this->AllocLeng(5);
			this->leng = (UIntOS)(Text::StrUInt16(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendI32(Int32 iVal)
		{
			this->AllocLeng(11);
			this->leng = (UIntOS)(Text::StrInt32(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendU32(UInt32 iVal)
		{
			this->AllocLeng(10);
			this->leng = (UIntOS)(Text::StrUInt32(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendI64(Int64 iVal)
		{
			this->AllocLeng(22);
			this->leng = (UIntOS)(Text::StrInt64(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendU64(UInt64 iVal)
		{
			this->AllocLeng(20);
			this->leng = (UIntOS)(Text::StrUInt64(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendDouble(Double dVal)
		{
			this->AllocLeng(32);
			this->leng = (UIntOS)(Text::StrDouble(this->v + this->leng, dVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendDouble(Double dVal, NN<const DoubleStyle> style)
		{
			this->AllocLeng(32);
			this->leng = (UIntOS)(Text::StrDouble(this->v + this->leng, dVal, 15, style) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendDouble(Double dVal, UIntOS sigFig, NN<const DoubleStyle> style)
		{
			this->AllocLeng(32);
			this->leng = (UIntOS)(Text::StrDouble(this->v + this->leng, dVal, sigFig, style) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendDoubleGDP(Double dVal, UIntOS groupCnt, UIntOS minDP, UIntOS maxDP)
		{
			this->AllocLeng(32);
			this->leng = (UIntOS)(Text::StrDoubleGDP(this->v + this->leng, dVal, groupCnt, minDP, maxDP) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendDate(const Data::Date &d)
		{
			this->AllocLeng(10);
			this->leng = (UIntOS)(d.ToString(this->v + this->leng, "yyyy-MM-dd") - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendDateTime(NN<Data::DateTime> dt)
		{
			this->AllocLeng(19);
			this->leng = (UIntOS)(dt->ToString(this->v + this->leng, "yyyy-MM-dd HH:mm:ss") - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendTSNoZone(const Data::Timestamp &ts)
		{
			if (ts.inst.nanosec == 0)
			{
				this->AllocLeng(19);
				this->leng = (UIntOS)(ts.ToString(this->v + this->leng, CHSTR("yyyy-MM-dd HH:mm:ss")) - this->v);
			}
			else if (ts.inst.nanosec % 1000000 == 0)
			{
				this->AllocLeng(23);
				this->leng = (UIntOS)(ts.ToString(this->v + this->leng, CHSTR("yyyy-MM-dd HH:mm:ss.fff")) - this->v);
			}
			else if (ts.inst.nanosec % 1000 == 0)
			{
				this->AllocLeng(26);
				this->leng = (UIntOS)(ts.ToString(this->v + this->leng, CHSTR("yyyy-MM-dd HH:mm:ss.ffffff")) - this->v);
			}
			else
			{
				this->AllocLeng(29);
				this->leng = (UIntOS)(ts.ToString(this->v + this->leng, CHSTR("yyyy-MM-dd HH:mm:ss.fffffffff")) - this->v);
			}
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendTS(const Data::Timestamp &ts, UnsafeArray<const Char> pattern)
		{
			this->AllocLeng(40);
			this->leng = (UIntOS)(ts.ToString(this->v + this->leng, pattern) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendDur(const Data::Duration &dur)
		{
			Int64 secs = dur.GetSeconds();
			UInt32 ns = dur.GetNS();
			if (secs < 0)
			{
				this->AppendUTF8Char('-');
				if (ns > 0)
				{
					secs = -secs - 1;
					ns = 1000000000 - ns;
				}
				else
				{
					secs = -secs;
				}
			}
			this->AppendI64(secs / 3600);
			secs = secs % 3600;
			this->AppendUTF8Char(':');
			if (secs < 600)
			{
				this->AppendUTF8Char('0');
			}
			this->AppendI64(secs / 60);
			secs = secs % 60;
			this->AppendUTF8Char(':');
			if (secs < 10)
			{
				this->AppendUTF8Char('0');
			}
			this->AppendI64(secs);
			if (ns != 0)
			{
				UInt8 sbuff[10];
				UnsafeArray<UTF8Char> sptr;
				this->AppendUTF8Char('.');
				UIntOS nDigits = 9;
				while ((ns % 10) == 0)
				{
					nDigits--;
					ns = ns / 10;
				}
				sptr = Text::StrUInt32(UARR(sbuff), ns);
				if ((UIntOS)(sptr.Ptr() - sbuff) != nDigits)
				{
					this->AppendChar('0', nDigits - (UIntOS)(sptr.Ptr() - sbuff));
				}
				this->AppendP(UARR(sbuff), sptr);
			}
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendIntOS(IntOS iVal)
		{
	#if _OSINT_SIZE == 64
			this->AllocLeng(22);
			this->leng = (UIntOS)(Text::StrInt64(this->v + this->leng, iVal) - this->v);
	#else
			this->AllocLeng(11);
			this->leng = (UIntOS)(Text::StrInt32(this->v + this->leng, (Int32)iVal) - this->v);
	#endif
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendUIntOS(UIntOS iVal)
		{
	#if _OSINT_SIZE == 64
			this->AllocLeng(22);
			this->leng = (UIntOS)(Text::StrUInt64(this->v + this->leng, iVal) - this->v);
	#else
			this->AllocLeng(11);
			this->leng = (UIntOS)(Text::StrUInt32(this->v + this->leng, (UInt32)iVal) - this->v);
	#endif
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendSB(NN<Text::StringBuilderUTF8> sb)
		{
			return Append(NN<Text::StringBase<UTF8Char>>(sb));
		}

		NN<StringBuilderUTF8> AppendHex8(UInt8 iVal)
		{
			this->AllocLeng(2);
			this->leng = (UIntOS)(Text::StrHexByte(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHex16(UInt16 iVal)
		{
			this->AllocLeng(4);
			this->leng = (UIntOS)(Text::StrHexVal16(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHex24(UInt32 iVal)
		{
			this->AllocLeng(6);
			this->leng = (UIntOS)(Text::StrHexVal24(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHex32(UInt32 iVal)
		{
			this->AllocLeng(8);
			this->leng = (UIntOS)(Text::StrHexVal32(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHex32V(UInt32 iVal)
		{
			this->AllocLeng(8);
			this->leng = (UIntOS)(Text::StrHexVal32V(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHex64(UInt64 iVal)
		{
			this->AllocLeng(16);
			this->leng = (UIntOS)(Text::StrHexVal64(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHex64V(UInt64 iVal)
		{
			this->AllocLeng(16);
			this->leng = (UIntOS)(Text::StrHexVal64V(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHexOS(UIntOS iVal)
		{
		#if _OSINT_SIZE == 64
			return AppendHex64(iVal);
		#elif _OSINT_SIZE == 32
			return AppendHex32((UInt32)iVal);
		#elif _OSINT_SIZE == 16
			return AppendHex16((Int32)iVal);
		#endif
		}

		NN<StringBuilderUTF8> AppendHexBuff(UnsafeArray<const UInt8> buff, UIntOS buffSize, UTF8Char seperator, Text::LineBreakType lineBreak)
		{
			if (buffSize == 0)
				return NNTHIS;
			UIntOS lbCnt;
			UIntOS lineCnt;
			IntOS i;
			if (lineBreak == LineBreakType::None)
			{
				lbCnt = 0;
				lineCnt = 0;
			}
			else
			{
				lineCnt = (buffSize >> 4);
				if ((buffSize & 15) == 0)
					lineCnt -= 1;
				if (lineBreak == LineBreakType::CRLF)
					lbCnt = lineCnt << 1;
				else
					lbCnt = lineCnt;
			}
			i = 0;
			if (seperator == 0)
			{
				this->AllocLeng((buffSize << 1) + lbCnt);
				UnsafeArray<UTF8Char> buffEnd = &this->v[this->leng];
				this->leng += (buffSize << 1) + lbCnt;
				while (buffSize-- > 0)
				{
					buffEnd[0] = (UTF8Char)MyString_STRHEXARR[buff[0] >> 4];
					buffEnd[1] = (UTF8Char)MyString_STRHEXARR[buff[0] & 15];
					buffEnd += 2;
					buff++;
					i++;
					if ((i & 15) == 0 && buffSize > 0)
					{
						if (lineBreak == LineBreakType::CRLF)
						{
							buffEnd[0] = 13;
							buffEnd[1] = 10;
							buffEnd += 2;
						}
						else if (lineBreak == LineBreakType::CR)
						{
							*buffEnd++ = '\r';
						}
						else if (lineBreak == LineBreakType::LF)
						{
							*buffEnd++ = '\n';
						}
					}
				}
				buffEnd[0] = 0;
			}
			else
			{
				this->AllocLeng(buffSize * 3 + lbCnt - 1 - lineCnt);
				UnsafeArray<UTF8Char> buffEnd = &this->v[this->leng];
				this->leng += buffSize * 3 + lbCnt - 1 - lineCnt;
				while (buffSize-- > 0)
				{
					i++;
					buffEnd[0] = (UTF8Char)MyString_STRHEXARR[*buff >> 4];
					buffEnd[1] = (UTF8Char)MyString_STRHEXARR[*buff & 15];
					buff++;
					if (buffSize > 0)
					{
						if ((i & 15) == 0)
						{
							switch (lineBreak)
							{
							case LineBreakType::CRLF:
								buffEnd[2] = 13;
								buffEnd[3] = 10;
								buffEnd += 4;
								break;
							case LineBreakType::CR:
								buffEnd[2] = '\r';
								buffEnd += 3;
								break;
							case LineBreakType::LF:
								buffEnd[2] = '\n';
								buffEnd += 3;
								break;
							case LineBreakType::None:
							default:
								buffEnd[2] = seperator;
								buffEnd += 3;
								break;
							}
						}
						else
						{
							buffEnd[2] = seperator;
							buffEnd += 3;
						}
					}
					else
					{
						buffEnd += 2;
						*buffEnd = 0;
						break;
					}
				}
			}
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHexBuff(const Data::ByteArrayR &buff, UTF8Char seperator, Text::LineBreakType lineBreak)
		{
			return AppendHexBuff(buff.Arr(), buff.GetSize(), seperator, lineBreak);
		}

		NN<StringBuilderUTF8> AppendHex8LC(UInt8 iVal)
		{
			this->AllocLeng(2);
			this->leng = (UIntOS)(Text::StrHexByteLC(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHex16LC(UInt16 iVal)
		{
			this->AllocLeng(4);
			this->leng = (UIntOS)(Text::StrHexVal16LC(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHex24LC(UInt32 iVal)
		{
			this->AllocLeng(6);
			this->leng = (UIntOS)(Text::StrHexVal24LC(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHex32LC(UInt32 iVal)
		{
			this->AllocLeng(8);
			this->leng = (UIntOS)(Text::StrHexVal32LC(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHex32VLC(UInt32 iVal)
		{
			this->AllocLeng(8);
			this->leng = (UIntOS)(Text::StrHexVal32VLC(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHex64LC(UInt64 iVal)
		{
			this->AllocLeng(16);
			this->leng = (UIntOS)(Text::StrHexVal64LC(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHex64VLC(UInt64 iVal)
		{
			this->AllocLeng(16);
			this->leng = (UIntOS)(Text::StrHexVal64VLC(this->v + this->leng, iVal) - this->v);
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendHexOSLC(UIntOS iVal)
		{
		#if _OSINT_SIZE == 64
			return AppendHex64LC(iVal);
		#elif _OSINT_SIZE == 32
			return AppendHex32LC((UInt32)iVal);
		#elif _OSINT_SIZE == 16
			return AppendHex16LC((Int32)iVal);
		#endif
		}

		NN<StringBuilderUTF8> AppendHexBuffLC(UnsafeArray<const UInt8> buff, UIntOS buffSize, UTF8Char seperator, Text::LineBreakType lineBreak)
		{
			if (buffSize == 0)
				return NNTHIS;
			UIntOS lbCnt;
			UIntOS lineCnt;
			IntOS i;
			if (lineBreak == LineBreakType::None)
			{
				lbCnt = 0;
				lineCnt = 0;
			}
			else
			{
				lineCnt = (buffSize >> 4);
				if ((buffSize & 15) == 0)
					lineCnt -= 1;
				if (lineBreak == LineBreakType::CRLF)
					lbCnt = lineCnt << 1;
				else
					lbCnt = lineCnt;
			}
			i = 0;
			if (seperator == 0)
			{
				this->AllocLeng((buffSize << 1) + lbCnt);
				UnsafeArray<UTF8Char> buffEnd = &this->v[this->leng];
				this->leng += (buffSize << 1) + lbCnt;
				while (buffSize-- > 0)
				{
					buffEnd[0] = (UTF8Char)MyString_STRhexarr[*buff >> 4];
					buffEnd[1] = (UTF8Char)MyString_STRhexarr[*buff & 15];
					buffEnd += 2;
					buff++;
					i++;
					if ((i & 15) == 0 && buffSize > 0)
					{
						if (lineBreak == LineBreakType::CRLF)
						{
							buffEnd[0] = 13;
							buffEnd[1] = 10;
							buffEnd += 2;
						}
						else if (lineBreak == LineBreakType::CR)
						{
							*buffEnd++ = '\r';
						}
						else if (lineBreak == LineBreakType::LF)
						{
							*buffEnd++ = '\n';
						}
					}
				}
				buffEnd[0] = 0;
			}
			else
			{
				this->AllocLeng(buffSize * 3 + lbCnt - 1 - lineCnt);
				UnsafeArray<UTF8Char> buffEnd = &this->v[this->leng];
				this->leng += buffSize * 3 + lbCnt - 1 - lineCnt;
				while (buffSize-- > 0)
				{
					i++;
					buffEnd[0] = (UTF8Char)MyString_STRhexarr[buff[0] >> 4];
					buffEnd[1] = (UTF8Char)MyString_STRhexarr[buff[0] & 15];
					buff++;
					if (buffSize > 0)
					{
						if ((i & 15) == 0)
						{
							switch (lineBreak)
							{
							case LineBreakType::CRLF:
								buffEnd[2] = 13;
								buffEnd[3] = 10;
								buffEnd += 4;
								break;
							case LineBreakType::CR:
								buffEnd[2] = '\r';
								buffEnd += 3;
								break;
							case LineBreakType::LF:
								buffEnd[2] = '\n';
								buffEnd += 3;
								break;
							case LineBreakType::None:
							default:
								buffEnd[2] = seperator;
								buffEnd += 3;
								break;
							}
						}
						else
						{
							buffEnd[2] = seperator;
							buffEnd += 3;
						}
					}
					else
					{
						buffEnd += 2;
						*buffEnd = 0;
						break;
					}
				}
			}
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendLB(Text::LineBreakType lbt)
		{
			switch (lbt)
			{
 			case Text::LineBreakType::CRLF:
				return AppendC(UTF8STRC("\r\n"));
			case Text::LineBreakType::CR:
				return AppendUTF8Char('\r');
			case Text::LineBreakType::LF:
				return AppendUTF8Char('\n');
			case Text::LineBreakType::None:
			default:
				return NNTHIS;
			}
		}

		NN<StringBuilderUTF8> AppendJoin(Data::ArrayIterator<NN<Text::String>> it, Text::CStringNZ seperator)
		{
			if (!it.HasNext())
				return NNTHIS;
			this->Append(it.Next());
			while (it.HasNext())
			{
				this->Append(seperator);
				this->Append(it.Next());
			}
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendJoin(Data::ArrayIterator<NN<Text::String>> it, UTF8Char seperator)
		{
			if (!it.HasNext())
				return NNTHIS;
			this->Append(it.Next());
			while (it.HasNext())
			{
				this->AppendUTF8Char(seperator);
				this->Append(it.Next());
			}
			return NNTHIS;
		}

		NN<StringBuilderUTF8> AppendCSV(UnsafeArray<UnsafeArrayOpt<const UTF8Char>> sarr, UIntOS nStr);
		NN<StringBuilderUTF8> AppendCSV(UnsafeArray<Text::CStringOptNZ> sarr, UIntOS nStr);
		NN<StringBuilderUTF8> AppendToUpper(UnsafeArray<const UTF8Char> s, UIntOS len);
		NN<StringBuilderUTF8> AppendToLower(UnsafeArray<const UTF8Char> s, UIntOS len);
		NN<StringBuilderUTF8> RemoveANSIEscapes();

		NN<StringBuilderUTF8> SetSubstr(UIntOS index)
		{
			if (index >= this->leng)
			{
				this->leng = 0;
				this->v[0] = 0;
			}
			else if (index > 0)
			{
				MemCopyO(this->v.Ptr(), &this->v[index], this->leng - index + 1);
				this->leng -= index;
			}
			return NNTHIS;
		}

		UIntOS ReplaceStr(UnsafeArray<const UTF8Char> fromStr, UIntOS fromLen, UnsafeArray<const UTF8Char> toStr, UIntOS toLen)
		{
			UIntOS changeCnt;
			if (fromLen >= toLen)
			{
				this->leng = (UIntOS)(Text::StrReplaceC(this->v, &this->v[this->leng], fromStr, fromLen, toStr, toLen) - this->v);
				changeCnt = 0;
			}
			else
			{
				UIntOS i;
				UIntOS j;
				changeCnt = 0;
				i = 0;
				while (true)
				{
					j = Text::StrIndexOfC(this->v + i, this->leng - i, fromStr, fromLen);
					if (j == INVALID_INDEX)
						break;
					i += j + fromLen;
					changeCnt++;
				}
				if (changeCnt > 0)
				{
					this->AllocLeng(this->leng + (toLen - fromLen) * changeCnt);
					this->leng = (UIntOS)(Text::StrReplaceC(this->v, &this->v[this->leng], fromStr, fromLen, toStr, toLen) - this->v);
				}
			}
			return changeCnt;
		}

		UIntOS ReplaceStr(StringBase<const UTF8Char> fromStr, StringBase<const UTF8Char> toStr)
		{
			return ReplaceStr(fromStr.v, fromStr.leng, toStr.v, toStr.leng);
		}

		UIntOS ReplaceStrICase(UnsafeArray<const UTF8Char> fromStr, UIntOS fromLen, UnsafeArray<const UTF8Char> toStr, UIntOS toLen)
		{
			UIntOS changeCnt;
			if (fromLen >= toLen)
			{
				changeCnt = Text::StrReplaceICaseC(this->v, this->leng, fromStr, fromLen, toStr, toLen);
				this->leng += (UIntOS)((IntOS)changeCnt * (IntOS)(toLen - fromLen));
			}
			else
			{
				UIntOS i;
				UIntOS j;
				changeCnt = 0;
				i = 0;
				while (true)
				{
					j = Text::StrIndexOfICaseC(this->v + i, this->leng - i, fromStr, fromLen);
					if (j == INVALID_INDEX)
						break;
					i += j + fromLen;
					changeCnt++;
				}
				if (changeCnt > 0)
				{
					this->AllocLeng(this->leng + (toLen - fromLen) * changeCnt);
					changeCnt = Text::StrReplaceICaseC(this->v, this->leng, fromStr, fromLen, toStr, toLen);
					this->leng += changeCnt * (toLen - fromLen);
				}
			}
			return changeCnt;
		}

		UIntOS ReplaceStrICase(StringBase<const UTF8Char> fromStr, StringBase<const UTF8Char> toStr)
		{
			return ReplaceStrICase(fromStr.v, fromStr.leng, toStr.v, toStr.leng);
		}

		NN<StringBuilderUTF8> ClearStr()
		{
			this->leng = 0;
			this->v[0] = 0;
			return NNTHIS;
		}

		UnsafeArray<const UTF8Char> ToString() const
		{
			return this->v;
		}

		const UTF8Char *ToPtr() const
		{
			return this->v.Ptr();
		}

		UIntOS GetLength() const
		{
			return this->leng;
		}

		UIntOS GetCharCnt() const
		{
			return this->leng;
		}

		void SetEndPtr(UnsafeArray<UTF8Char> endPtr)
		{
			this->leng = (UIntOS)(endPtr - this->v);
		}

		NN<StringBuilderUTF8> Str(Text::CStringZ s) { return this->Append(s); }
		NN<StringBuilderUTF8> U32(UInt32 v) { return this->AppendU32(v); }
		NN<StringBuilderUTF8> UOS(UIntOS v) { return this->AppendUIntOS(v); }
		NN<StringBuilderUTF8> F64(Double v) { return this->AppendDouble(v); }
		StringBuilderUTF8 &operator+(Text::CStringZ s) { this->Append(s); return NNTHIS; }
		StringBuilderUTF8 &operator+(NN<Text::String> s) { this->Append(s); return NNTHIS; }
		StringBuilderUTF8 &operator+(Char c) { this->AppendUTF8Char((UTF8Char)c); return NNTHIS; }
 	};

	FORCEINLINE void SBAppendF32(NN<Text::StringBuilderUTF8> sb, Single v)
	{
		sb->AppendDouble(v);
	}	

	FORCEINLINE void SBAppendF64(NN<Text::StringBuilderUTF8> sb, Double v)
	{
		sb->AppendDouble(v);
	}	

	FORCEINLINE void SBAppendNF32(NN<Text::StringBuilderUTF8> sb, Single v)
	{
		if (Math::IsNAN(v))
			sb->Append(CSTR("null"));
		else
			sb->AppendDouble(v);
	}	

	FORCEINLINE void SBAppendNF64(NN<Text::StringBuilderUTF8> sb, Double v)
	{
		if (Math::IsNAN(v))
			sb->Append(CSTR("null"));
		else
			sb->AppendDouble(v);
	}	
}
#endif
