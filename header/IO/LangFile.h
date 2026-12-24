#ifndef _SM_IO_LANGFILE
#define _SM_IO_LANGFILE
#include "IO/ConfigFile.h"

namespace IO
{
	class LangFile
	{
	private:
		Optional<IO::ConfigFile> cfg;

	public:
		LangFile(Text::CStringZ fileName, UInt32 codePage);
		virtual ~LangFile();

		Text::CStringZ GetValue(Text::CStringZ name);
		Text::CStringZ GetValue(Text::CStringNZ category, Text::CStringZ name);
	};
}
#endif
