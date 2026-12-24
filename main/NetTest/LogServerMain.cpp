#include "Stdafx.h"
#include "Core/Core.h"
#include "IO/ConsoleWriter.h"
#include "Net/LogServer.h"
#include "Net/OSSocketFactory.h"
#include "Text/StringBuilderUTF8.h"
#include "Text/XML.h"

NN<IO::ConsoleWriter> console;

class MyLogHandler : public IO::LogHandler
{
public:
	MyLogHandler()
	{
	}

	virtual ~MyLogHandler()
	{
	}

	void LogAdded(const Data::Timestamp &logTime, Text::CStringNZ logMsg, LogLevel logLev)
	{
		console->WriteLine(Text::StringBuilderUTF8(logMsg).ToCString());
	}

	void LogClosed()
	{

	}
};

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	NN<Net::LogServer> svr;
	NN<Net::SocketFactory> sockf;
	IO::LogTool log;
	Text::StringBuilderUTF8 sb;
	NN<MyLogHandler> logHdlr;
	NEW_CLASSNN(console, IO::ConsoleWriter());
	UInt16 port = 1234;

	UIntOS argc;
	UnsafeArray<UnsafeArray<UTF8Char>> argv = progCtrl->GetCommandLines(progCtrl, argc);
	if (argc >= 2)
	{
		Text::StrToUInt16S(argv[1], port, 0);
	}

	sb.ClearStr();
	sb.AppendC(UTF8STRC("Listening to port "));
	sb.AppendI32(port);
	console->WriteLine(sb.ToCString());
	NEW_CLASSNN(sockf, Net::OSSocketFactory(true));
	NEW_CLASSNN(logHdlr, MyLogHandler());
	log.AddLogHandler(logHdlr, IO::LogHandler::LogLevel::Raw);
	NEW_CLASSNN(svr, Net::LogServer(sockf, port, CSTR("logs"), log, true, true));
	if (!svr->IsError())
	{
		progCtrl->WaitForExit(progCtrl);
	}
	else
	{
		console->WriteLine(CSTR("Error in listening port"));
	}
	svr.Delete();
	log.RemoveLogHandler(logHdlr);
	logHdlr.Delete();
	sockf.Delete();
	console.Delete();
	return 0;
}
