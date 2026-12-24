#include "Stdafx.h"
#include "AI/AIAgentHandler.h"
#include "AI/AIAttachmentTool.h"
#include "AI/AICSysTool.h"
#include "AI/AINowTool.h"
#include "AI/AIMapSourceTool.h"
#include "AI/AIReadDBTool.h"
#include "AI/AIReadMDTool.h"
#include "AI/AISheetNoTool.h"
#include "AI/SimpleAIAgent.h"
#include "Core/Core.h"
#include "DB/DBConfig.h"
#include "IO/ConsoleLogHandler.h"
#include "IO/ConsoleWriter.h"
#include "IO/Path.h"
#include "IO/Java/JavaProperties.h"
#include "IO/StmData/FileData.h"
#include "Media/DrawEngineFactory.h"
#include "Net/OpenAIClient.h"
#include "Net/OSSocketFactory.h"
#include "Net/TCPClientFactory.h"
#include "Net/WebServer/WebListener.h"
#include "Parser/FullParserList.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	IO::LogTool log;
	IO::ConsoleWriter console;
	IO::ConsoleLogHandler logHdlr(console);
	log.AddLogHandler(logHdlr, IO::LogHandler::LogLevel::Raw);
	NN<IO::ConfigFile> cfg;
	NN<DB::DBTool> db;
	UIntOS maxSessCount = 16;
	UIntOS maxToolCalls = 20;
	if (!IO::Java::JavaProperties::ParseAppProp().SetTo(cfg))
	{
		log.LogMessage(CSTR("Failed to parse application properties."), IO::LogHandler::LogLevel::Error);
		return 1;
	}
	Parser::FullParserList parsers;
	Net::OSSocketFactory sockf(false);
	Net::TCPClientFactory clif(sockf);
	if (!DB::DBConfig::LoadFromConfig(clif, cfg, nullptr, log, false).SetTo(db))
	{
		log.LogMessage(CSTR("Failed to load database configuration."), IO::LogHandler::LogLevel::Error);
		cfg.Delete();
		return 1;
	}
	NN<Text::String> openAIUrl;
	NN<Text::String> openAIKey;
	NN<Text::String> schema;
	NN<Text::String> systemPrompt;
	UInt16 port;
	NN<Text::String> s;
	if (!cfg->GetValue(CSTR("spring.jpa.properties.hibernate.default_schema")).SetTo(schema))
	{
		log.LogMessage(CSTR("Failed to get schema from configuration."), IO::LogHandler::LogLevel::Error);
		db.Delete();
		cfg.Delete();
		return 1;
	}
	if (!cfg->GetValue(CSTR("spring.ai.openai.base-url")).SetTo(openAIUrl))
	{
		log.LogMessage(CSTR("Failed to get OpenAI URL from configuration."), IO::LogHandler::LogLevel::Error);
		db.Delete();
		cfg.Delete();
		return 1;
	}
	if (!cfg->GetValue(CSTR("spring.ai.openai.api-key")).SetTo(openAIKey))
	{
		log.LogMessage(CSTR("Failed to get OpenAI API key from configuration."), IO::LogHandler::LogLevel::Error);
		db.Delete();
		cfg.Delete();
		return 1;
	}
	if (!cfg->GetValue(CSTR("app.ai.system-prompt")).SetTo(systemPrompt))
	{
		log.LogMessage(CSTR("Failed to get system prompt from configuration."), IO::LogHandler::LogLevel::Error);
		db.Delete();
		cfg.Delete();
		return 1;
	}
	if (cfg->GetValue(CSTR("app.ai.max-tool-calls")).SetTo(s) && s->ToUIntOS(maxToolCalls))
	{
		if (maxToolCalls == 0)
		{
			log.LogMessage(CSTR("Invalid value for max tool calls."), IO::LogHandler::LogLevel::Error);
			db.Delete();
			cfg.Delete();
			return 1;
		}
	}
	if (cfg->GetValue(CSTR("app.ai.max-sess-count")).SetTo(s) && s->ToUIntOS(maxSessCount))
	{
		if (maxSessCount == 0)
		{
			log.LogMessage(CSTR("Invalid value for max session count."), IO::LogHandler::LogLevel::Error);
			db.Delete();
			cfg.Delete();
			return 1;
		}
	}
	if (!cfg->GetValue(CSTR("server.port")).SetTo(s) || !s->ToUInt16(port))
	{
		log.LogMessage(CSTR("Failed to get server port from configuration."), IO::LogHandler::LogLevel::Error);
		db.Delete();
		cfg.Delete();
		return 1;
	}
	NN<Net::OpenAIClient> openAI;
	NEW_CLASSNN(openAI, Net::OpenAIClient(clif, nullptr, openAIUrl->ToCString(), openAIKey->ToCString()));
	if (openAI->IsError())
	{
		log.LogMessage(CSTR("Failed to initialize OpenAI client"), IO::LogHandler::LogLevel::Error);
		openAI.Delete();
		db.Delete();
		cfg.Delete();
		return 1;
	}
	NN<Text::String> modelName;
	if (!openAI->GetModelName(0).SetTo(modelName))
	{
		log.LogMessage(CSTR("Failed to get model name"), IO::LogHandler::LogLevel::Error);
		openAI.Delete();
		db.Delete();
		cfg.Delete();
		return 1;
	}
	log.LogMessage(Text::StringBuilderUTF8().Append(CSTR("Using model: "))->Append(modelName)->ToCString(), IO::LogHandler::LogLevel::Command);
	Data::ArrayListNN<AI::AITool> tools;
	Bool hasError = false;
	{
		NN<Media::DrawEngine> drawEngine = Media::DrawEngineFactory::CreateDrawEngine();
		UTF8Char sbuff[512];
		UnsafeArray<UTF8Char> sptr;
		AI::SimpleAIAgent agent(openAI, modelName->ToCString());
		if (cfg->GetValue(CSTR("app.ai.attachment-path")).SetTo(s))
		{
			agent.SetAttachmentPath(s->ToCString());
		}
		AI::AIReadDBTool readDBTool(db->GetDBConn(), schema->ToCString(), true, drawEngine);
		agent.AddTool(readDBTool);
		AI::AIAttachmentTool attachmentTool;
		agent.AddTool(attachmentTool);
		if (cfg->GetValue(CSTR("app.ai.md-path")).SetTo(s))
		{
			NN<AI::AIReadMDTool> readMDTool;
			NEW_CLASSNN(readMDTool, AI::AIReadMDTool(s->ToCString()));
			agent.AddTool(readMDTool);
			tools.Add(readMDTool);
		}
		if (cfg->GetValue(CSTR("app.ai.map-source")).SetTo(s))
		{
			NN<AI::AIMapSourceTool> mapSourceTool;
			NEW_CLASSNN(mapSourceTool, AI::AIMapSourceTool(s->ToCString()));
			if (mapSourceTool->IsValid())
			{
				agent.AddTool(mapSourceTool);
				tools.Add(mapSourceTool);
			}
			else
			{
				hasError = true;
				log.LogMessage(Text::StringBuilderUTF8().Append(CSTR("Failed to load or validate map sources: "))->Append(s)->ToCString(), IO::LogHandler::LogLevel::Error);
				mapSourceTool.Delete();
			}
		}
		if (cfg->GetValue(CSTR("app.ai.sheetno-path")).SetTo(s))
		{
			NN<Map::MapDrawLayer> layer;
			NN<AI::AISheetNoTool> sheetNoTool;
			IO::StmData::FileData fd(s->ToCString(), false);
			if (Optional<Map::MapDrawLayer>::ConvertFrom(parsers.ParseFileType(fd, IO::ParserType::MapLayer)).SetTo(layer))
			{
				NEW_CLASSNN(sheetNoTool, AI::AISheetNoTool(layer));
				if (sheetNoTool->IsValid())
				{
					agent.AddTool(sheetNoTool);
					tools.Add(sheetNoTool);
				}
				else
				{
					hasError = true;
					printf("Invalid sheet number tool for layer: %s\n", s->v.Ptr());
				}
				layer.Delete();
			}
			else
			{
				hasError = true;
				printf("Failed to parse map layer from file: %s\n", s->v.Ptr());
			}
		}
		{
			NN<AI::AICSysTool> cSysTool;
			NEW_CLASSNN(cSysTool, AI::AICSysTool());
			agent.AddTool(cSysTool);
			tools.Add(cSysTool);
		}
		AI::AINowTool nowTool;
		agent.AddTool(nowTool);
		agent.SetMaxToolCalls(maxToolCalls);
		if (!hasError)
		{
			sptr = IO::Path::GetProcessFileName(sbuff).Or(sbuff);
			sptr = IO::Path::AppendPath(sbuff, sptr, CSTR("web"));
			AI::AIAgentHandler agentHandler(agent, log, systemPrompt, CSTRZP(sbuff, sptr), 4, maxSessCount);
			Net::WebServer::WebListener listener(clif, nullptr, agentHandler, port, 60, 1, 4, CSTR("AIAgent/1.0"), false, Net::WebServer::KeepAlive::Default, true);
			if (listener.IsError())
			{
				hasError = true;
				log.LogMessage(CSTR("Failed to start web listener"), IO::LogHandler::LogLevel::Error);
			}
			else
			{
				log.LogMessage(CSTR("AIAgent running"), IO::LogHandler::LogLevel::Command);
				progCtrl->WaitForExit(progCtrl);
			}
		}
		drawEngine.Delete();
	}
	openAI.Delete();
	tools.DeleteAll();
	db.Delete();
	cfg.Delete();
	return hasError ? 1 : 0;
}