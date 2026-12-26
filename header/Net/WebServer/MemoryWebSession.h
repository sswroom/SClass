#ifndef _SM_NET_WEBSERVER_MEMORYWEBSESSION
#define _SM_NET_WEBSERVER_MEMORYWEBSESSION
#include "Data/FastStringMapNative.hpp"
#include "Net/WebServer/WebSession.h"
#include "Sync/Mutex.h"

namespace Net
{
	namespace WebServer
	{
		class MemoryWebSession : public Net::WebServer::WebSession
		{
		private:
			Net::BrowserInfo::BrowserType browser;
			Manage::OSInfo::OSType os;
			Data::FastStringMapNative<Int64> items;
			NN<Text::String> origin;
			Sync::Mutex mut;
			Int64 sessId;

		public:
			MemoryWebSession(Int64 sessId, Net::BrowserInfo::BrowserType browser, Manage::OSInfo::OSType os, Text::CStringNZ origin);
			virtual ~MemoryWebSession();

			virtual Bool RequestValid(Net::BrowserInfo::BrowserType browser, Manage::OSInfo::OSType os, Text::CStringNZ origin);
			void BeginUse();
			virtual void EndUse();
			virtual Int64 GetSessId() const;
			virtual NN<Text::String> GetOrigin() const;

			virtual void SetValuePtr(Text::CStringNZ name, AnyType val);
			virtual void SetValueDbl(Text::CStringNZ name, Double val);
			virtual void SetValueInt64(Text::CStringNZ name, Int64 val);
			virtual void SetValueInt32(Text::CStringNZ name, Int32 val);

			virtual AnyType GetValuePtr(Text::CStringNZ name);
			virtual Double GetValueDbl(Text::CStringNZ name);
			virtual Int64 GetValueInt64(Text::CStringNZ name);
			virtual Int32 GetValueInt32(Text::CStringNZ name);
		};
	}
}
#endif
