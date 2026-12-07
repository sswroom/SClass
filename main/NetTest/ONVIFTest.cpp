#include "Stdafx.h"
#include "Core/Core.h"
#include "Net/ONVIFUtil.h"
#include "Net/OSSocketFactory.h"
#include "Net/SSLEngineFactory.h"
#include "Sync/MutexUsage.h"
#include "Sync/SimpleThread.h"
#include <stdio.h>

struct DiscoveryResults
{
	Sync::Mutex mut;
	Data::ArrayListStringNN endpoints;
};

static void __stdcall OnPacket(NN<const Net::SocketUtil::AddressInfo>, UInt16, Data::ByteArrayR data, AnyType userObj)
{
	NN<DiscoveryResults> results = userObj.GetNN<DiscoveryResults>();
	Sync::MutexUsage mutUsage(results->mut);
	Net::ONVIFUtil::ParseDiscoveryResponse(data, results->endpoints);
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	UIntOS argc;
	UnsafeArray<UnsafeArray<UTF8Char>> argv = progCtrl->GetCommandLines(progCtrl, argc);
	if (argc < 2 || argc > 3)
	{
		printf("Usage: ONVIFTest --discover\n       ONVIFTest <device-service-url> [username]\n");
		printf("When a username is supplied, read the password from standard input.\n");
		return 1;
	}

	Net::OSSocketFactory sockf(false);
	Text::CStringNN endpoint = Text::CStringNN::FromPtr(argv[1]);
	if (endpoint.Equals(UTF8STRC("--discover")))
	{
		if (argc != 2)
		{
			printf("Discovery does not accept a username.\n");
			return 1;
		}
		DiscoveryResults results;
		Bool sent = false;
		{
			Net::WSDiscoveryClient discovery(sockf);
			if (discovery.IsError())
			{
				printf("Unable to listen for ONVIF discovery responses.\n");
				return 1;
			}
			discovery.SetPacketHandler(OnPacket, &results);
			sent = Net::ONVIFUtil::Probe(discovery);
			if (sent)
				Sync::SimpleThread::Sleep(3000);
		}
		if (!sent)
		{
			printf("Unable to send ONVIF discovery request.\n");
			results.endpoints.FreeAll();
			return 1;
		}
		UIntOS i = 0;
		while (i < results.endpoints.GetCount())
			printf("%s\n", results.endpoints.GetItemNoCheck(i++)->v.Ptr());
		if (results.endpoints.GetCount() == 0)
			printf("No ONVIF devices found.\n");
		results.endpoints.FreeAll();
		return 0;
	}
	if (!endpoint.StartsWithICase(UTF8STRC("http://")) && !endpoint.StartsWithICase(UTF8STRC("https://")))
	{
		printf("Device service URL must use http:// or https://.\n");
		return 1;
	}

	Text::StringBuilderUTF8 password;
	Text::CString username = nullptr;
	if (argc == 3)
	{
		username = Text::CStringNN::FromPtr(argv[2]);
		if (username.leng == 0)
		{
			printf("Username must not be empty.\n");
			return 1;
		}
		Char buff[1024];
		if (!fgets(buff, sizeof(buff), stdin))
		{
			printf("Unable to read password from standard input.\n");
			return 1;
		}
		UIntOS len = 0;
		while (buff[len] && buff[len] != '\r' && buff[len] != '\n')
			len++;
		if (len == sizeof(buff) - 1 && buff[len - 1] != '\n')
		{
			printf("Password is too long.\n");
			return 1;
		}
		password.AppendC((const UTF8Char*)buff, len);
	}

	Net::TCPClientFactory clif(sockf);
	Optional<Net::SSLEngine> ssl = Net::SSLEngineFactory::Create(clif, false);
	Text::EncodingFactory encFact;
	Text::StringBuilderUTF8 error;
	Data::Duration offset(0);
	if (argc == 3 && !Net::ONVIFUtil::GetDeviceTimeOffset(clif, ssl, endpoint, encFact, offset, error))
	{
		printf("Warning: unable to read device clock; using local clock: %s\n", error.v.Ptr());
	}
	Text::StringBuilderUTF8 streamURL;
	Bool ok = Net::ONVIFUtil::GetStreamURL(clif, ssl, endpoint, username, password.ToCString(), offset, encFact, streamURL, error);
	if (ok)
		printf("RTSP URI: %s\n", streamURL.v.Ptr());
	else
		printf("ONVIF error: %s\n", error.v.Ptr());
	ssl.Delete();
	return ok ? 0 : 1;
}
