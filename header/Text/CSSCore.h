#ifndef _SM_TEXT_CSSCORE
#define _SM_TEXT_CSSCORE
#include "Text/CString.h"

namespace Text
{
	class CSSCore
	{
	public:
		static UInt32 ParseColor(Text::CStringNZ colorStr);
		static UInt32 ParseColor(Text::CStringNZ colorStr, Double opacity);
		static Double FontSizeToPx(Text::CStringNZ fontSizeStr, Double parentFontSizePx);
	};
}
#endif
