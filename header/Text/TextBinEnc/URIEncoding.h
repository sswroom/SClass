#ifndef _SM_TEXT_TEXTENC_URIENCODING
#define _SM_TEXT_TEXTENC_URIENCODING
#include "Text/TextBinEnc/TextBinEnc.h"

namespace Text
{
	namespace TextBinEnc
	{
		class URIEncoding : public Text::TextBinEnc::TextBinEnc
		{
		public:
			static UnsafeArray<UTF8Char> URIEncode(UnsafeArray<UTF8Char> buff, UnsafeArray<const UTF8Char> uri);
			static UnsafeArray<UTF8Char> URIDecode(UnsafeArray<UTF8Char> buff, UnsafeArray<const UTF8Char> uri);
			static UnsafeArray<UTF8Char> URIEncode(UnsafeArray<UTF8Char> buff, Text::CStringNZ uri);
			static UnsafeArray<UTF8Char> URIDecode(UnsafeArray<UTF8Char> buff, Text::CStringNZ uri);
			
			URIEncoding();
			virtual ~URIEncoding();
			virtual UIntOS EncodeBin(NN<Text::StringBuilderUTF8> sb, UnsafeArray<const UInt8> dataBuff, UIntOS buffSize) const;
			virtual UIntOS CalcBinSize(Text::CStringNZ str) const;
			virtual UIntOS DecodeBin(Text::CStringNZ str, UnsafeArray<UInt8> dataBuff) const;
			virtual Text::CStringZ GetName() const;
		};
	}
}
#endif
