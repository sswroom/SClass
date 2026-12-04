#include "Stdafx.h"
#include "AI/AIAgent.h"
#include "AI/AIAgentHandler.h"
#include "Core/Core.h"
#include "Net/OSSocketFactory.h"
#include "Net/WebServer/WebConnection.h"
#include "Sync/Event.h"
#include "Sync/SimpleThread.h"
#include "Text/JSON.h"
#include "Text/MyString.h"

class HandlerTestAgent : public AI::AIAgent
{
public:
	Sync::Event titleStarted;
	Sync::Event titleContinue;
	Sync::Event answerStarted;
	Sync::Event answerContinue;

	HandlerTestAgent() : titleContinue(false), answerContinue(false) {}

	virtual NN<AI::AISession> CreateSession(Text::CStringNN systemPrompt, Bool withTools = true) const
	{
		NN<AI::AISession> session;
		NEW_CLASSNN(session, AI::AISession(CSTR("test"), withTools ? CSTR("conversation") : CSTR("title")));
		return session;
	}

	virtual Optional<Text::String> Ask(NN<AI::AISession> session, Text::CStringNN question)
	{
		NN<Net::OpenAIMessage> message;
		if (session->GetMessage(0).SetTo(message) && message->GetContent().Equals(UTF8STRC("title")))
		{
			if (question.Equals(UTF8STRC("fail")))
				return nullptr;
			this->titleStarted.Set();
			this->titleContinue.Wait();
			if (question.Equals(UTF8STRC("next")))
				return Text::String::New(CSTR("Unexpected new title"));
			return Text::String::New(CSTR(" \nA \"generated\" title\n"));
		}
		if (question.Equals(UTF8STRC("broken")))
			return nullptr;
		if (question.Equals(UTF8STRC("next")))
		{
			this->answerStarted.Set();
			this->answerContinue.Wait();
		}
		Bool continued = !session->GetDataText().IsNull();
		if (question.Equals(UTF8STRC("hello")) || question.Equals(UTF8STRC("fail")))
			session->SetMapLayer(CSTR("roads"), CSTR("WMS"), CSTR("https://example.com/wms?layers=roads"), CSTR("kind='A'"));
		session->SetDataText(question);
		NN<Net::OpenAIMessage> userMessage;
		NN<Net::OpenAIMessage> answerMessage;
		NEW_CLASSNN(userMessage, Net::OpenAIMessage(Net::OpenAIMessageRole::User, question));
		NEW_CLASSNN(answerMessage, Net::OpenAIMessage(Net::OpenAIMessageRole::Assistant, continued ? CSTR("continued") : CSTR("answer")));
		session->QueueFileMessage(userMessage);
		session->QueueFileMessage(answerMessage);
		session->FlushFileMessages();
		return Text::String::New(continued ? CSTR("continued") : CSTR("answer"));
	}
};

class HandlerTestClient : public Net::TCPClient
{
private:
	NN<Text::StringBuilderUTF8> output;
public:
	HandlerTestClient(NN<Net::SocketFactory> sockf, NN<Text::StringBuilderUTF8> output) : Net::TCPClient(sockf, nullptr), output(output) {}
	virtual UIntOS Write(Data::ByteArrayR buff)
	{
		this->output->AppendC(UnsafeArray<const UTF8Char>::ConvertFrom(buff.Arr()), buff.GetSize());
		return buff.GetSize();
	}
	virtual Bool GetRemoteAddr(NN<Net::SocketUtil::AddressInfo> addr) const
	{
		Net::SocketUtil::SetAddrInfoV4(addr, 0);
		return true;
	}
	virtual UInt16 GetRemotePort() const { return 0; }
	virtual UInt16 GetLocalPort() const { return 0; }
};

static void SendRequest(NN<Net::TCPClientFactory> clif, NN<Net::SocketFactory> sockf, NN<Net::WebServer::WebListener> listener, NN<AI::AIAgentHandler> handler, Text::CStringNN request, NN<Text::StringBuilderUTF8> output)
{
	NN<HandlerTestClient> client;
	NEW_CLASSNN(client, HandlerTestClient(sockf, output));
	{
		Net::WebServer::WebConnection conn(clif, nullptr, client, listener, handler, false, Net::WebServer::KeepAlive::Always);
		conn.ReceivedData(request.ToByteArray());
	}
}

static Optional<Text::JSONBase> Request(NN<Net::TCPClientFactory> clif, NN<Net::SocketFactory> sockf, NN<Net::WebServer::WebListener> listener, NN<AI::AIAgentHandler> handler, Text::CStringNN request)
{
	Text::StringBuilderUTF8 output;
	SendRequest(clif, sockf, listener, handler, request, output);
	UIntOS index = Text::StrIndexOf(output.v, U8STR("\r\n\r\n"));
	if (index == INVALID_INDEX || !output.ToCString().StartsWith(UTF8STRC("HTTP/1.1 200")))
		return nullptr;
	return Text::JSONBase::ParseJSONStr(output.ToCString().Substring(index + 4));
}

static Bool RequestHasStatus(NN<Net::TCPClientFactory> clif, NN<Net::SocketFactory> sockf, NN<Net::WebServer::WebListener> listener, NN<AI::AIAgentHandler> handler, Text::CStringNN request, Text::CStringNN status)
{
	Text::StringBuilderUTF8 output;
	SendRequest(clif, sockf, listener, handler, request, output);
	return output.ToCString().StartsWith(status.v, status.leng);
}

static void BuildPost(NN<Text::StringBuilderUTF8> request, Text::CStringNN path, Text::CStringNN form)
{
	request->ClearStr();
	request->AppendC(UTF8STRC("POST "));
	request->Append(path);
	request->AppendC(UTF8STRC(" HTTP/1.1\r\nHost: test\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: "));
	request->AppendUIntOS(form.leng);
	request->AppendC(UTF8STRC("\r\n\r\n"));
	request->Append(form);
}

static Bool GetListEntry(NN<Text::JSONBase> json, UIntOS index, Text::CStringNN title, Int64 id)
{
	NN<Text::JSONObject> item;
	NN<Text::String> value;
	if (json->GetType() != Text::JSONType::Array ||
		!NN<Text::JSONArray>::ConvertFrom(json)->GetArrayObject(index).SetTo(item) ||
		!item->GetObjectString(CSTR("title")).SetTo(value))
		return false;
	return value->Equals(title) && item->GetObjectInt64(CSTR("requestId")) == id;
}

static Bool TestTokenUsage()
{
	Net::OpenAIResult chat(200, CSTR("{\"usage\":{\"prompt_tokens\":120,\"completion_tokens\":30,\"total_tokens\":150}}"));
	Net::OpenAIResult response(200, CSTR("{\"usage\":{\"input_tokens\":80,\"output_tokens\":20,\"total_tokens\":100}}"));
	Net::OpenAIResult both(200, CSTR("{\"usage\":{\"input_tokens\":0,\"output_tokens\":0,\"prompt_tokens\":5,\"completion_tokens\":6}}"));
	Net::OpenAIResult absent(200, CSTR("{}"));
	Int64 value;
	return chat.GetInputTokens(value) && value == 120 &&
		chat.GetOutputTokens(value) && value == 30 &&
		chat.GetTotalTokens(value) && value == 150 &&
		response.GetInputTokens(value) && value == 80 &&
		response.GetOutputTokens(value) && value == 20 &&
		response.GetTotalTokens(value) && value == 100 &&
		both.GetInputTokens(value) && value == 0 &&
		both.GetOutputTokens(value) && value == 0 &&
		!absent.GetInputTokens(value) && !absent.GetOutputTokens(value) && !absent.GetTotalTokens(value);
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	if (!TestTokenUsage())
		return 1;
	Net::OSSocketFactory sockf(true);
	Net::TCPClientFactory clif(sockf);
	HandlerTestAgent agent;
	IO::LogTool log;
	NN<Text::String> prompt = Text::String::New(CSTR("system"));
	AI::AIAgentHandler handler(agent, log, prompt, CSTR(""), 1, 16);
	prompt->Release();
	Net::WebServer::WebListener listener(clif, nullptr, handler, 0, 30, 0, 0, CSTR("test"), false, Net::WebServer::KeepAlive::Always, false);
	NN<Text::JSONBase> json;
	if (!Request(clif, sockf, listener, handler, CSTR("GET /api/sesslist HTTP/1.1\r\nHost: test\r\n\r\n")).SetTo(json))
		return 1;
	Bool ok = json->GetType() == Text::JSONType::Array && NN<Text::JSONArray>::ConvertFrom(json)->GetArrayLength() == 0;
	json->EndUse();
	if (!ok || !Request(clif, sockf, listener, handler, CSTR("POST /api/req HTTP/1.1\r\nHost: test\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: 7\r\n\r\nq=hello")).SetTo(json))
		return 1;
	Int64 id = json->GetValueAsInt64(CSTR("id"));
	json->EndUse();
	Bool started = !agent.titleStarted.Wait(Data::Duration(5000));
	Data::Timestamp titleWaitStart = Data::Timestamp::Now();
	Text::StringBuilderUTF8 form;
	Text::StringBuilderUTF8 post;
	form.AppendC(UTF8STRC("q=next&id="));
	form.AppendI64(id);
	BuildPost(post, CSTR("/api/req"), form.ToCString());
	Bool busy = RequestHasStatus(clif, sockf, listener, handler, post.ToCString(), CSTR("HTTP/1.1 409"));
	ok = Request(clif, sockf, listener, handler, CSTR("GET /api/sesslist HTTP/1.1\r\nHost: test\r\n\r\n")).SetTo(json);
	if (ok)
	{
		ok = GetListEntry(json, 0, CSTR("hello"), id);
		json->EndUse();
	}
	Sync::SimpleThread::Sleep(600);
	agent.titleContinue.Set();
	if (!ok || !started || !busy || id == 0)
		return 1;
	BuildPost(post, CSTR("/api/req"), CSTR("q=next&id=invalid"));
	if (!RequestHasStatus(clif, sockf, listener, handler, post.ToCString(), CSTR("HTTP/1.1 400")))
		return 1;
	BuildPost(post, CSTR("/api/req"), CSTR("q=next&id="));
	if (!RequestHasStatus(clif, sockf, listener, handler, post.ToCString(), CSTR("HTTP/1.1 400")))
		return 1;
	BuildPost(post, CSTR("/api/req"), CSTR("q=next&id=0"));
	if (!RequestHasStatus(clif, sockf, listener, handler, post.ToCString(), CSTR("HTTP/1.1 400")))
		return 1;

	Bool generated = false;
	for (UIntOS i = 0; i < 100 && !generated; i++)
	{
		if (!Request(clif, sockf, listener, handler, CSTR("GET /api/sesslist HTTP/1.1\r\nHost: test\r\n\r\n")).SetTo(json))
			return 1;
		generated = GetListEntry(json, 0, CSTR("A \"generated\" title"), id);
		json->EndUse();
		if (!generated) Sync::SimpleThread::Sleep(10);
	}
	if (!generated)
		return 1;
	form.ClearStr();
	form.AppendC(UTF8STRC("id="));
	form.AppendI64(id);
	Text::StringBuilderUTF8 sessRequest;
	BuildPost(sessRequest, CSTR("/api/sess"), form.ToCString());
	Bool firstCompleted = false;
	for (UIntOS i = 0; i < 600 && !firstCompleted; i++)
	{
		if (!Request(clif, sockf, listener, handler, sessRequest.ToCString()).SetTo(json))
			return 1;
		NN<Text::String> status;
		firstCompleted = json->GetValueString(CSTR("status")).SetTo(status) && status->Equals(UTF8STRC("Completed"));
		if (firstCompleted)
		{
			Int64 elapsed = (Data::Timestamp::Now() - titleWaitStart).GetTotalMS();
			Int64 consumed;
			NN<Text::JSONArray> layers;
			NN<Text::JSONObject> layer;
			NN<Text::String> value;
			ok = json->GetValueAsInt64(CSTR("timeConsumed"), consumed) && consumed < elapsed - 400 &&
				json->GetValueArray(CSTR("layers")).SetTo(layers) && layers->GetArrayLength() == 1 &&
				layers->GetArrayObject(0).SetTo(layer) &&
				layer->GetObjectString(CSTR("name")).SetTo(value) && value->Equals(UTF8STRC("roads")) &&
				layer->GetObjectString(CSTR("type")).SetTo(value) && value->Equals(UTF8STRC("WMS")) &&
				layer->GetObjectString(CSTR("url")).SetTo(value) && value->Equals(UTF8STRC("https://example.com/wms?layers=roads")) &&
				layer->GetObjectString(CSTR("cql")).SetTo(value) && value->Equals(UTF8STRC("kind='A'"));
		}
		json->EndUse();
		if (!firstCompleted) Sync::SimpleThread::Sleep(10);
	}
	if (!firstCompleted || !ok || !Request(clif, sockf, listener, handler, CSTR("POST /api/req HTTP/1.1\r\nHost: test\r\nContent-Type: application/x-www-form-urlencoded\r\nContent-Length: 6\r\n\r\nq=fail")).SetTo(json))
		return 1;
	Int64 failedId = json->GetValueAsInt64(CSTR("id"));
	json->EndUse();
	if (failedId == 0 || failedId == id)
		return 1;
	form.ClearStr();
	form.AppendC(UTF8STRC("id="));
	form.AppendI64(failedId);
	BuildPost(sessRequest, CSTR("/api/sess"), form.ToCString());
	Bool completed = false;
	for (UIntOS i = 0; i < 600 && !completed; i++)
	{
		if (!Request(clif, sockf, listener, handler, sessRequest.ToCString()).SetTo(json))
			return 1;
		NN<Text::String> status;
		NN<Text::String> answer;
		completed = json->GetValueString(CSTR("status")).SetTo(status) && status->Equals(UTF8STRC("Completed")) &&
			json->GetValueString(CSTR("answer")).SetTo(answer) && answer->Equals(UTF8STRC("answer"));
		json->EndUse();
		if (!completed) Sync::SimpleThread::Sleep(10);
	}
	if (!completed)
		return 1;
	form.ClearStr();
	form.AppendC(UTF8STRC("q=next&id="));
	form.AppendI64(failedId);
	BuildPost(post, CSTR("/api/req"), form.ToCString());
	if (!Request(clif, sockf, listener, handler, post.ToCString()).SetTo(json))
		return 1;
	ok = json->GetValueAsInt64(CSTR("id")) == failedId;
	json->EndUse();
	started = !agent.answerStarted.Wait(Data::Duration(5000));
	if (Request(clif, sockf, listener, handler, sessRequest.ToCString()).SetTo(json))
	{
		NN<Text::String> status;
		NN<Text::String> question;
		NN<Text::JSONArray> layers;
		ok = ok && json->GetValueString(CSTR("status")).SetTo(status) && status->Equals(UTF8STRC("Processing")) &&
			json->GetValueString(CSTR("question")).SetTo(question) && question->Equals(UTF8STRC("next")) &&
			json->GetValueString(CSTR("answer")).IsNull() &&
			json->GetValueArray(CSTR("layers")).SetTo(layers) && layers->GetArrayLength() == 1;
		json->EndUse();
	}
	else
	{
		ok = false;
	}
	busy = RequestHasStatus(clif, sockf, listener, handler, post.ToCString(), CSTR("HTTP/1.1 409"));
	agent.answerContinue.Set();
	if (!ok || !started || !busy)
		return 1;
	completed = false;
	for (UIntOS i = 0; i < 600 && !completed; i++)
	{
		if (!Request(clif, sockf, listener, handler, sessRequest.ToCString()).SetTo(json))
			return 1;
		NN<Text::String> status;
		NN<Text::String> answer;
		completed = json->GetValueString(CSTR("status")).SetTo(status) && status->Equals(UTF8STRC("Completed")) &&
			json->GetValueString(CSTR("answer")).SetTo(answer) && answer->Equals(UTF8STRC("continued"));
		if (completed)
		{
			NN<Text::JSONArray> session;
			NN<Text::JSONObject> firstQuestion;
			NN<Text::JSONObject> nextQuestion;
			NN<Text::String> firstContent;
			NN<Text::String> nextContent;
			ok = json->GetValueArray(CSTR("session")).SetTo(session) && session->GetArrayLength() == 5 &&
				session->GetArrayObject(1).SetTo(firstQuestion) && firstQuestion->GetObjectString(CSTR("content")).SetTo(firstContent) &&
				firstContent->Equals(UTF8STRC("fail")) && session->GetArrayObject(3).SetTo(nextQuestion) &&
				nextQuestion->GetObjectString(CSTR("content")).SetTo(nextContent) && nextContent->Equals(UTF8STRC("next"));
		}
		json->EndUse();
		if (!completed) Sync::SimpleThread::Sleep(10);
	}
	if (!completed || !ok)
		return 1;
	form.ClearStr();
	form.AppendC(UTF8STRC("q=broken&id="));
	form.AppendI64(failedId);
	BuildPost(post, CSTR("/api/req"), form.ToCString());
	if (!Request(clif, sockf, listener, handler, post.ToCString()).SetTo(json))
		return 1;
	ok = json->GetValueAsInt64(CSTR("id")) == failedId;
	json->EndUse();
	Bool failed = false;
	for (UIntOS i = 0; i < 600 && !failed; i++)
	{
		if (!Request(clif, sockf, listener, handler, sessRequest.ToCString()).SetTo(json))
			return 1;
		NN<Text::String> status;
		failed = json->GetValueString(CSTR("status")).SetTo(status) && status->Equals(UTF8STRC("Failed"));
		if (failed)
			ok = ok && json->GetValueString(CSTR("answer")).IsNull();
		json->EndUse();
		if (!failed) Sync::SimpleThread::Sleep(10);
	}
	if (!failed || !ok)
		return 1;
	form.ClearStr();
	form.AppendC(UTF8STRC("q=next&id="));
	form.AppendI64(failedId);
	BuildPost(post, CSTR("/api/req"), form.ToCString());
	if (!Request(clif, sockf, listener, handler, post.ToCString()).SetTo(json))
		return 1;
	ok = json->GetValueAsInt64(CSTR("id")) == failedId;
	json->EndUse();
	completed = false;
	for (UIntOS i = 0; i < 600 && !completed; i++)
	{
		if (!Request(clif, sockf, listener, handler, sessRequest.ToCString()).SetTo(json))
			return 1;
		NN<Text::String> status;
		NN<Text::String> answer;
		completed = json->GetValueString(CSTR("status")).SetTo(status) && status->Equals(UTF8STRC("Completed")) &&
			json->GetValueString(CSTR("answer")).SetTo(answer) && answer->Equals(UTF8STRC("continued"));
		json->EndUse();
		if (!completed) Sync::SimpleThread::Sleep(10);
	}
	if (!completed || !ok)
		return 1;
	if (!Request(clif, sockf, listener, handler, CSTR("GET /api/sesslist HTTP/1.1\r\nHost: test\r\n\r\n")).SetTo(json))
		return 1;
	ok = json->GetType() == Text::JSONType::Array && NN<Text::JSONArray>::ConvertFrom(json)->GetArrayLength() == 2 &&
		GetListEntry(json, 0, CSTR("fail"), failedId) && GetListEntry(json, 1, CSTR("A \"generated\" title"), id);
	json->EndUse();
	return ok ? 0 : 1;
}
