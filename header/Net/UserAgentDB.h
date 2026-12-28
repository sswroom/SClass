#ifndef _SM_NET_USERAGENTDB
#define _SM_NET_USERAGENTDB
#include "Manage/OSInfo.h"
#include "Net/BrowserInfo.h"
#include "Text/CString.h"
namespace Net
{
	class UserAgentDB
	{
	public:
		typedef struct
		{
			Net::BrowserInfo::BrowserType browser;
			UnsafeArrayOpt<const UTF8Char> browserVer;
			UIntOS browserVerLen;
			Manage::OSInfo::OSType os;
			UnsafeArrayOpt<const UTF8Char> osVer;
			UIntOS osVerLen;
			UnsafeArrayOpt<const UTF8Char> devName;
			UIntOS devNameLen;
			UnsafeArray<const UTF8Char> userAgent;
			UIntOS userAgentLen;
		} UAEntry;
		
	private:
		static UAEntry uaList[];
	public:
		static Optional<const UAEntry> GetUserAgentInfo(UnsafeArray<const UTF8Char> userAgent);
		static UnsafeArray<UAEntry> GetUAEntryList(OutParam<UIntOS> cnt);
		static void ParseUserAgent(NN<UAEntry> ent, Text::CStringNZ userAgent);
		static Text::CStringZ FindUserAgent(Manage::OSInfo::OSType os, Net::BrowserInfo::BrowserType browser);
	};
}
#endif
