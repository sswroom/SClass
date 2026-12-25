#ifndef _SM_TEXT_TEXTENC_PUNYCODE
#define _SM_TEXT_TEXTENC_PUNYCODE
#include "Text/CString.h"
#include "Text/TextBinEnc/TextBinEnc.h"

namespace Text
{
	namespace TextBinEnc
	{
		class Punycode : public Text::TextBinEnc::TextBinEnc
		{
		private:
			static UIntOS Adapt(UIntOS delta, UIntOS numPoints, Bool firstTime);
			static UTF8Char EncodeDigit(UIntOS digit);
			static UnsafeArray<UTF8Char> EncodeLabel(UnsafeArray<UTF8Char> buff, UnsafeArray<const UTF32Char> str, UIntOS strLen);
		public:
			static UnsafeArray<UTF8Char> Encode(UnsafeArray<UTF8Char> buff, Text::CStringNZ strToEnc);
			static UnsafeArray<UTF8Char> Decode(UnsafeArray<UTF8Char> buff, UnsafeArray<const UTF8Char> strToDec, UIntOS strLen);
			
			Punycode();
			virtual ~Punycode();
			virtual UIntOS EncodeBin(NN<Text::StringBuilderUTF8> sb, UnsafeArray<const UInt8> dataBuff, UIntOS buffSize) const;
			virtual UIntOS CalcBinSize(Text::CStringNN str) const;
			virtual UIntOS DecodeBin(Text::CStringNN str, UnsafeArray<UInt8> dataBuff) const;
			virtual Text::CStringZ GetName() const;
		};
	}
}
#endif
