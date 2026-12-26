#ifndef _SM_TEXT_TEXTBINENC_ASN1OIDBINENC
#define _SM_TEXT_TEXTBINENC_ASN1OIDBINENC
#include "Text/CString.h"
#include "Text/TextBinEnc/TextBinEnc.h"

namespace Text
{
	namespace TextBinEnc
	{
		class ASN1OIDBinEnc : public Text::TextBinEnc::TextBinEnc
		{
		private:
			static UIntOS ParseOID(Text::CStringNZ str, UnsafeArrayOpt<UInt8> dataBuff);

		public:
			ASN1OIDBinEnc();
			virtual ~ASN1OIDBinEnc();
			virtual UIntOS EncodeBin(NN<Text::StringBuilderUTF8> sb, UnsafeArray<const UInt8> dataBuff, UIntOS buffSize) const;
			virtual UIntOS CalcBinSize(Text::CStringNZ str) const;
			virtual UIntOS DecodeBin(Text::CStringNZ str, UnsafeArray<UInt8> dataBuff) const;
			virtual Text::CStringZ GetName() const;
		};
	}
}
#endif
