#ifndef _SM_NET_MIME
#define _SM_NET_MIME
#include "Text/CString.h"
namespace Net
{
	class MIME
	{
	private:
		typedef struct
		{
			UnsafeArray<const UTF8Char> ext;
			UIntOS extLen;
			UnsafeArray<const UTF8Char> mime;
			UIntOS mimeLen;
		} MIMEEntry;

		static MIMEEntry mimeList[];
	public:
		static Text::CStringZ GetMIMEFromExt(Text::CStringNZ ext);
		static Text::CStringZ GetMIMEFromFileName(UnsafeArray<const UTF8Char> fileName, UIntOS nameLen);
	};
}
#endif
