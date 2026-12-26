#ifndef _SM_IO_FILESELECTOR
#define _SM_IO_FILESELECTOR
#include "Text/CString.h"

namespace IO
{
	class FileSelector
	{
	public:
		virtual void AddFilter(Text::CStringNZ pattern, Text::CStringNZ name) = 0;
	};
}
#endif

