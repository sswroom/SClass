#ifndef _SM_TEXT_UTF8UTIL
#define _SM_TEXT_UTF8UTIL

namespace Text
{
	class UTF8Util
	{
	public:
		static Bool ValidStr(Text::CStringNZ s);
		static Bool IsUTF8MB3(Text::CStringNZ s);
	};
}
#endif
