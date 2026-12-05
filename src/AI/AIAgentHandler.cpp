#include "Stdafx.h"
#include "AI/AIAgent.h"
#include "AI/AIAgentHandler.h"
#include "AI/AISession.h"
#include "Sync/MutexUsage.h"
#include "Text/JSONBuilder.h"

Text::CStringNN AI::AIAgentHandler::RequestStatusGetName(RequestStatus status)
{
	switch (status)
	{
	case RequestStatus::Pending:
		return CSTR("Pending");
	case RequestStatus::Processing:
		return CSTR("Processing");
	case RequestStatus::Completed:
		return CSTR("Completed");
	case RequestStatus::Failed:
		return CSTR("Failed");
	default:
		return CSTR("Unknown");
	}
}

void __stdcall AI::AIAgentHandler::ProcessThread(NN<Sync::Thread> t)
{
	NN<AIAgentHandler> me = t->GetUserObj().GetNN<AIAgentHandler>();
	UIntOS i;
	UIntOS j;
	UIntOS currCount;
	NN<AIRequest> aiReq;
	Text::StringBuilderUTF8 sb;
	while (!t->IsStopping())
	{
		Sync::MutexUsage mutUsage(me->reqMut);
		currCount = 0;
		i = me->requests.GetCount();
		while (i-- > 0)
		{
			if (me->requests.GetItem(i).SetTo(aiReq))
			{
				if (aiReq->status == RequestStatus::Pending)
				{
					aiReq->status = RequestStatus::Processing;
					Bool needsTitle = aiReq->needsTitle;
					aiReq->needsTitle = false;
					mutUsage.EndUse();
					if (needsTitle)
					{
						NN<AI::AISession> titleSession = me->agent->CreateSession(CSTR("Generate a short title for the user's question. Return only the title, without quotes or explanations. Do not use tools."), false);
						NN<Text::String> title;
						if (me->agent->Ask(titleSession, aiReq->question->ToCString()).SetTo(title))
						{
							Text::StringBuilderUTF8 titleText;
							titleText.Append(title);
							title->Release();
							titleText.TrimWSCRLF();
							j = titleText.IndexOf(CSTR("</think>"));
							if (j != INVALID_INDEX)
							{
								titleText.SetSubstr(j + 8);
								titleText.TrimWSCRLF();
							}
							if (titleText.GetLength() > 0)
							{
								mutUsage.BeginUse();
								aiReq->title->Release();
								aiReq->title = Text::String::New(titleText.ToCString());
								mutUsage.EndUse();
							}
							else
							{
								me->log->LogMessage(CSTR("Failed to generate session title: empty response"), IO::LogHandler::LogLevel::Error);
							}
						}
						else
						{
							me->log->LogMessage(CSTR("Failed to generate session title"), IO::LogHandler::LogLevel::Error);
						}
						titleSession.Delete();
					}
					Data::Timestamp startTime = Data::Timestamp::Now();
					NN<Text::String> answer;
					if (!me->agent->Ask(aiReq->session, aiReq->question->ToCString()).SetTo(answer))
					{
						sb.ClearStr();
						sb.AppendC(UTF8STRC("Failed to get answer for question: "));
						sb.Append(aiReq->question);
						me->log->LogMessage(sb.ToCString(), IO::LogHandler::LogLevel::Error);
						mutUsage.BeginUse();
						aiReq->status = RequestStatus::Failed;
						aiReq->timeConsumed += Data::Timestamp::Now() - startTime;
					}
					else
					{
						mutUsage.BeginUse();
						aiReq->answer = answer;
						aiReq->status = RequestStatus::Completed;
						aiReq->timeConsumed += Data::Timestamp::Now() - startTime;

						sb.ClearStr();
						sb.AppendC(UTF8STRC("Received answer, contains "));
						UIntOS messageCount = aiReq->session->GetMessageCount();
						sb.AppendUIntOS(messageCount);
						sb.AppendC(UTF8STRC(" messages."));
						me->log->LogMessage(sb.ToCString(), IO::LogHandler::LogLevel::Raw);
					}
				}

				if (aiReq->status == RequestStatus::Completed || aiReq->status == RequestStatus::Failed)
				{
					currCount++;
					if (currCount > me->maxSessCount)
					{
						me->requests.Remove(aiReq->requestId);
						FreeAIRequest(aiReq);
					}
				}
			}
		}
		mutUsage.EndUse();
		t->Wait(5000);
	}
}

void __stdcall AI::AIAgentHandler::FreeAIRequest(NN<AIRequest> req)
{
	req->question->Release();
	req->title->Release();
	req->session.Delete();
	OPTSTR_DEL(req->answer);
	req.Delete();
}

Bool __stdcall AI::AIAgentHandler::ReqFunc(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<WebServiceHandler> svcHdlr)
{
	NN<AIAgentHandler> me = NN<AIAgentHandler>::ConvertFrom(svcHdlr);
	NN<Text::String> q;
	req->ParseHTTPForm();
	if (!req->GetHTTPFormStr(CSTR("q")).SetTo(q))
		return false;
	Text::StringBuilderUTF8 sb;
	sb.AppendC(UTF8STRC("Received question: "));
	sb.Append(q);
	me->log->LogMessage(sb.ToCString(), IO::LogHandler::LogLevel::Raw);
	UInt64 requestId;
	NN<Text::String> idStr;
	if (req->GetHTTPFormStr(CSTR("id")).SetTo(idStr))
	{
		if (!idStr->ToUInt64(requestId))
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		Sync::MutexUsage mutUsage(me->reqMut);
		NN<AIRequest> aiReq;
		if (!me->requests.Get(requestId).SetTo(aiReq))
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		if (aiReq->status == RequestStatus::Pending || aiReq->status == RequestStatus::Processing)
			return resp->ResponseError(req, Net::WebStatus::SC_CONFLICT);
		aiReq->question->Release();
		aiReq->question = q->Clone();
		OPTSTR_DEL(aiReq->answer);
		aiReq->answer = nullptr;
		aiReq->status = RequestStatus::Pending;
		aiReq->gotResult = false;
	}
	else
	{
		NN<AIRequest> aiReq;
		NEW_CLASSNN(aiReq, AIRequest());
		aiReq->requestId = (UInt64)Data::DateTimeUtil::GetCurrTimeMillis();
		aiReq->session = me->agent->CreateSession(me->systemPrompt->ToCString());
		aiReq->question = q->Clone();
		aiReq->title = q->Clone();
		aiReq->answer = nullptr;
		aiReq->status = RequestStatus::Pending;
		aiReq->gotResult = false;
		aiReq->needsTitle = true;
		aiReq->timeConsumed = 0;
		{
			Sync::MutexUsage mutUsage(me->reqMut);
			while (me->requests.ContainsKey(aiReq->requestId))
				aiReq->requestId++;
			requestId = aiReq->requestId;
			me->requests.Put(aiReq->requestId, aiReq);
		}
	}
	me->thread.Notify();

	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	json.ObjectAddUInt64(CSTR("id"), requestId);
	return me->ResponseJSONStr(req, resp, 0, json.Build());
}

Bool __stdcall AI::AIAgentHandler::SessListFunc(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<WebServiceHandler> svcHdlr)
{
	NN<AIAgentHandler> me = NN<AIAgentHandler>::ConvertFrom(svcHdlr);
	Text::JSONBuilder json(Text::JSONBuilder::OT_ARRAY);
	{
		Sync::MutexUsage mutUsage(me->reqMut);
		UIntOS i = me->requests.GetCount();
		while (i-- > 0)
		{
			NN<AIRequest> aiReq = me->requests.GetItemNoCheck(i);
			json.ArrayBeginObject();
			json.ObjectAddStr(CSTR("title"), aiReq->title);
			json.ObjectAddUInt64(CSTR("requestId"), aiReq->requestId);
			json.ObjectEnd();
		}
	}
	return me->ResponseJSONStr(req, resp, 0, json.Build());
}

Bool __stdcall AI::AIAgentHandler::SessFunc(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<WebServiceHandler> svcHdlr)
{
	NN<AIAgentHandler> me = NN<AIAgentHandler>::ConvertFrom(svcHdlr);
	req->ParseHTTPForm();
	NN<AIRequest> aiReq;
	UInt64 id;
	if (!req->GetHTTPFormUInt64(CSTR("id"), id))
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	Sync::MutexUsage mutUsage(me->reqMut);
	if (!me->requests.Get(id).SetTo(aiReq))
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}

	NN<Text::String> answer;
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	json.ObjectAddStr(CSTR("question"), aiReq->question->ToCString());
	json.ObjectAddStr(CSTR("status"), RequestStatusGetName(aiReq->status));
	if (aiReq->answer.SetTo(answer))
		json.ObjectAddStr(CSTR("answer"), answer);
	if (aiReq->status == RequestStatus::Completed || aiReq->status == RequestStatus::Failed)
	{
		aiReq->gotResult = true;
		Int64 inputTokens;
		Int64 outputTokens;
		Int64 totalTokens;
		Bool hasInputTokens = aiReq->session->GetInputTokens(inputTokens);
		Bool hasOutputTokens = aiReq->session->GetOutputTokens(outputTokens);
		Bool hasTotalTokens = aiReq->session->GetTotalTokens(totalTokens);
		if (hasInputTokens || hasOutputTokens || hasTotalTokens)
		{
			json.ObjectBeginObject(CSTR("tokenUsage"));
			if (hasInputTokens)
				json.ObjectAddInt64(CSTR("inputTokens"), inputTokens);
			if (hasOutputTokens)
				json.ObjectAddInt64(CSTR("outputTokens"), outputTokens);
			if (hasTotalTokens)
				json.ObjectAddInt64(CSTR("totalTokens"), totalTokens);
			json.ObjectEnd();
		}
		json.ObjectAddInt64(CSTR("timeConsumed"), aiReq->timeConsumed.GetTotalMS());
	}
	json.ObjectBeginArray(CSTR("session"));
	UIntOS count = aiReq->session->GetMessageCount();
	UIntOS i = 0;
	while (i < count)
	{
		NN<Net::OpenAIMessage> message;
		if (aiReq->session->GetMessage(i).SetTo(message))
		{
			Text::CStringNN role;
			switch (message->GetRole())
			{
			case Net::OpenAIMessageRole::System:
				role = CSTR("system");
				break;
			case Net::OpenAIMessageRole::User:
				role = CSTR("user");
				break;
			case Net::OpenAIMessageRole::Assistant:
				role = CSTR("assistant");
				break;
			case Net::OpenAIMessageRole::Tool:
				role = CSTR("tool");
				break;
			default:
				role = CSTR("unknown");
				break;
			}
			json.ArrayBeginObject();
			json.ObjectAddStr(CSTR("role"), role);
			json.ObjectAddStr(CSTR("content"), message->GetContent());
			NN<Text::String> rawMessage;
			if (message->GetRawMessage().SetTo(rawMessage))
				json.ObjectAddStr(CSTR("rawMessage"), rawMessage);
			NN<Text::String> toolCallId;
			if (message->GetToolCallId().SetTo(toolCallId))
				json.ObjectAddStr(CSTR("toolCallId"), toolCallId);
			json.ObjectEnd();
		}
		i++;
	}
	json.ArrayEnd();
	count = aiReq->session->GetAttachmentCount();
	if (count > 0)
	{
		json.ObjectBeginArray(CSTR("attachments"));
		UIntOS j = 0;
		while (j < count)
		{
			NN<Text::String> attachment;
			if (aiReq->session->GetAttachment(j).SetTo(attachment))
				json.ArrayAddStr(attachment);
			j++;
		}
		json.ArrayEnd();
	}
	aiReq->session->AppendMapLayers(json);
	return me->ResponseJSONStr(req, resp, 0, json.Build());
}

AI::AIAgentHandler::AIAgentHandler(NN<AI::AIAgent> agent, NN<IO::LogTool> log, NN<Text::String> systemPrompt, Text::CStringNN webPath, UIntOS concurrCount, UIntOS maxSessCount) : WebServiceHandler(webPath), thread(ProcessThread, this, CSTR("AIAgent"))
{
	this->agent = agent;
	this->log = log;
	this->maxSessCount = maxSessCount;
	this->systemPrompt = systemPrompt->Clone();
	this->AddService(CSTR("/api/req"), Net::WebUtil::RequestMethod::HTTP_POST, ReqFunc);
	this->AddService(CSTR("/api/sess"), Net::WebUtil::RequestMethod::HTTP_POST, SessFunc);
	this->AddService(CSTR("/api/sesslist"), Net::WebUtil::RequestMethod::HTTP_GET, SessListFunc);
	this->thread.StartMulti(concurrCount);
}

AI::AIAgentHandler::~AIAgentHandler()
{
	this->thread.Stop();
	this->systemPrompt->Release();
	this->requests.FreeAll(FreeAIRequest);
}
