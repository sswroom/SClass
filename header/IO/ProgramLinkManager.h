#ifndef _SM_IO_PROGRAMLINKMANAGER
#define _SM_IO_PROGRAMLINKMANAGER
#include "Data/ArrayListStringNN.h"
#include "IO/ProgramLink.h"

namespace IO
{
	class ProgramLinkManager
	{
	private:
		UIntOS GetLinkNamesDir(NN<Data::ArrayListStringNN> nameList, UnsafeArray<UTF8Char> linkPath, UnsafeArray<UTF8Char> linkPathEnd, UnsafeArray<UTF8Char> filePath, UnsafeArray<UTF8Char> filePathEnd);

	public:
		ProgramLinkManager();
		~ProgramLinkManager();

		UnsafeArray<UTF8Char> GetLinkPath(UnsafeArray<UTF8Char> buff, Bool thisUser);
		UIntOS GetLinkNames(NN<Data::ArrayListStringNN> nameList, Bool allUser, Bool thisUser);
		Bool GetLinkDetail(Text::CStringZ linkName, NN<ProgramLink> link);

		Bool CreateLink(Bool thisUser, Text::CStringNZ shortName, Text::CStringNZ linkName, Text::CString comment, Text::CString categories, Text::CStringZ cmdLine);
		Bool DeleteLink(Text::CStringZ linkName);
	};
}

#endif
