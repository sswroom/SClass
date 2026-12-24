#include "Stdafx.h"
#include "Core/Core.h"
#include "IO/ConsoleWriter.h"
#include "Net/OSSocketFactory.h"
#include "Net/SSLEngineFactory.h"
#include "Net/WebServer/HTTPForwardHandler.h"
#include "Net/WebServer/WebListener.h"

NN<IO::ConsoleWriter> console;

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
//	Text::CStringNN sslCert = CSTR("C:\\Progs\\VCClass\\keystore\\localhost.crt");
//	Text::CStringNN sslKey = CSTR("C:\\Progs\\VCClass\\keystore\\localhost.key");
	Text::CStringNN sslCert = CSTR("/home/sswroom/Progs/VCClass/keystore/localhost.crt");
	Text::CStringNN sslKey = CSTR("/home/sswroom/Progs/VCClass/keystore/localhost.key");
	Text::CStringNN fwdUrl = CSTR("https://192.168.0.196:8448/");
	UInt16 port = 12345;
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;

	NEW_CLASSNN(console, IO::ConsoleWriter());
	Optional<Net::SSLEngine> ssl;
	Bool succ = true;
	Net::OSSocketFactory sockf(false);
	Net::TCPClientFactory clif(sockf);
	ssl = Net::SSLEngineFactory::Create(clif, true);
	NN<Net::SSLEngine> nnssl;
	if (!ssl.SetTo(nnssl))
	{
		console->WriteLine(CSTR("Error in initializing SSL"));
		succ = false;
	}
	else if (!nnssl->ServerSetCerts(sslCert, sslKey))
	{
		console->WriteLine(CSTR("Error in loading Cert/Key"));
		sptr = nnssl->GetErrorDetail(sbuff);
		console->WriteLine(CSTRZP(sbuff, sptr));
		succ = false;
	}

	if (succ)
	{
		NN<Net::WebServer::HTTPForwardHandler> hdlr;
		NN<Net::WebServer::WebListener> svr;
		NEW_CLASSNN(hdlr, Net::WebServer::HTTPForwardHandler(clif, ssl, fwdUrl, Net::WebServer::HTTPForwardHandler::ForwardType::Normal));
		NEW_CLASSNN(svr, Net::WebServer::WebListener(clif, ssl, hdlr, port, 120, 1, 4, CSTR("sswr/1.0"), false, Net::WebServer::KeepAlive::Default, true));
		if (!svr->IsError())
		{
			console->WriteLine(CSTR("HTTP Forwarding started"));
			progCtrl->WaitForExit(progCtrl);
		}
		else
		{
			console->WriteLine(CSTR("Error in listening port"));
		}
		svr.Delete();
		hdlr.Delete();
	}
	ssl.Delete();
	console.Delete();
	return 0;
}
