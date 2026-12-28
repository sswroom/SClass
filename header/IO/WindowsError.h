#ifndef _SM_IO_WINDOWSERROR
#define _SM_IO_WINDOWSERROR
#include "Text/CString.h"

namespace IO
{
	class WindowsError
	{
	public:
		static Text::CStringZ GetString(UInt32 errorCode);
		static Text::CStringZ GetNotifyName(UInt32 code);
	};
}
#endif
