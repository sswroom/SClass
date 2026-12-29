#ifndef _SM_IO_IOTOOL
#define _SM_IO_IOTOOL

namespace IO
{
	class IOTool
	{
	public:
		static Bool EchoFile(Text::CStringNZ fileName, Text::CStringNZ msg);
	};
}
#endif
