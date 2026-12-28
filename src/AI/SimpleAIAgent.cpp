#include "Stdafx.h"
#include "AI/SimpleAIAgent.h"
#include "Data/ArrayListStringNN.h"
#include "Data/UUID.h"
#include "Sync/MutexUsage.h"

//#define VERBOSE

NN<Text::String> AI::AISession::NewAISessionId()
{
	Data::UUID uuid;
	uuid.GenerateV4();
	UTF8Char sessionIdBuff[37];
	return Text::String::NewP(sessionIdBuff, uuid.ToString(sessionIdBuff));
}

void AI::AISession::AddTurn(Text::CStringNZ question, Text::CStringNZ answer)
{
	Text::StringBuilderUTF8 userLine;
	userLine.Append(CSTR("User: "));
	userLine.Append(question);
	userLine.AppendUTF8Char('\n');
	this->sessionLines.Add(Text::String::New(userLine.ToCString()));
	Text::StringBuilderUTF8 assistantLine;
	assistantLine.Append(CSTR("Assistant: "));
	assistantLine.Append(answer);
	assistantLine.AppendUTF8Char('\n');
	this->sessionLines.Add(Text::String::New(assistantLine.ToCString()));
}

void AI::AISession::AddAttachment(NN<Text::String> attachment)
{
	this->attachments.Add(attachment->Clone());
}

AI::AISession::AISession(Text::CStringNZ modelName, Text::CStringNZ systemPrompt) : sessionId(NewAISessionId()), modelName(Text::String::New(modelName))
{
	this->dataText = nullptr;
	this->inputTokens = 0;
	this->outputTokens = 0;
	this->totalTokens = 0;
	this->hasInputTokens = false;
	this->hasOutputTokens = false;
	this->hasTotalTokens = false;
	this->allowTools = true;
	NEW_CLASSNN(this->chat, Net::OpenAIChatCompletion(this->modelName->ToCString()));
	if (systemPrompt.leng > 0)
	{
		this->chat->AddMessage(Net::OpenAIMessageRole::System, systemPrompt);
	}
}

AI::AISession::~AISession()
{
	this->chat.Delete();
	OPTSTR_DEL(this->dataText);
	this->pendingFiles.DeleteAll();
	this->sessionId->Release();
	this->sessionLines.FreeAll();
	this->attachments.FreeAll();
	this->ClearMapLayers();
	this->modelName->Release();
}

Text::CStringNN AI::AISession::GetSessionId() const
{
	return this->sessionId->ToCString();
}

void AI::AISession::AddTokenUsage(NN<Net::OpenAIResult> result)
{
	Int64 tokenCount;
	if (result->GetInputTokens(tokenCount))
	{
		this->inputTokens += tokenCount;
		this->hasInputTokens = true;
	}
	if (result->GetOutputTokens(tokenCount))
	{
		this->outputTokens += tokenCount;
		this->hasOutputTokens = true;
	}
	if (result->GetTotalTokens(tokenCount))
	{
		this->totalTokens += tokenCount;
		this->hasTotalTokens = true;
	}
}

Bool AI::AISession::GetInputTokens(OutParam<Int64> inputTokens) const
{
	if (!this->hasInputTokens)
		return false;
	inputTokens.Set(this->inputTokens);
	return true;
}

Bool AI::AISession::GetOutputTokens(OutParam<Int64> outputTokens) const
{
	if (!this->hasOutputTokens)
		return false;
	outputTokens.Set(this->outputTokens);
	return true;
}

Bool AI::AISession::GetTotalTokens(OutParam<Int64> totalTokens) const
{
	if (!this->hasTotalTokens)
		return false;
	totalTokens.Set(this->totalTokens);
	return true;
}

NN<Text::String> AI::AISession::GetText() const
{
	Text::StringBuilderUTF8 sb;
	UIntOS i = 0;
	UIntOS count = this->sessionLines.GetCount();
	while (i < count)
	{
		sb.Append(this->sessionLines.GetItemNoCheck(i));
		i++;
	}
	return Text::String::New(sb.ToCString());
}

UIntOS AI::AISession::GetMessageCount() const
{
	UIntOS count = 0;
	NN<Net::OpenAIMessage> message;
	if (this->chat->GetFirstMessage().SetTo(message))
	{
		do
		{
			count++;
		}
		while (message->GetNext().SetTo(message));
	}
	return count;
}

Optional<Net::OpenAIMessage> AI::AISession::GetMessage(UIntOS index) const
{
	NN<Net::OpenAIMessage> message;
	if (!this->chat->GetFirstMessage().SetTo(message))
		return nullptr;
	while (index > 0)
	{
		if (!message->GetNext().SetTo(message))
			return nullptr;
		index--;
	}
	return message;
}

UIntOS AI::AISession::GetAttachmentCount() const
{
	return this->attachments.GetCount();
}

Optional<Text::String> AI::AISession::GetAttachment(UIntOS index) const
{
	if (index >= this->attachments.GetCount())
		return nullptr;
	return this->attachments.GetItemNoCheck(index);
}

Bool AI::AISession::RemoveAttachment(UIntOS index)
{
	NN<Text::String> attachment;
	if (!this->attachments.RemoveAt(index).SetTo(attachment))
		return false;
	attachment->Release();
	return true;
}

void AI::AISession::SetMapLayer(Text::CStringNN name, Text::CStringNN type, Text::CStringNN url, Text::CString cql)
{
	Sync::MutexUsage usage(this->mapLayersMut);
	UIntOS i = 0;
	while (i < this->mapLayers.GetCount())
	{
		NN<MapLayer> layer = this->mapLayers.GetItemNoCheck(i++);
		if (layer->name->Equals(name))
		{
			layer->type->Release();
			layer->url->Release();
			OPTSTR_DEL(layer->cql);
			layer->type = Text::String::New(type);
			layer->url = Text::String::New(url);
			layer->cql = Text::String::NewOrNull(cql);
			return;
		}
	}
	NN<MapLayer> layer = MemAllocNN(MapLayer);
	layer->name = Text::String::New(name);
	layer->type = Text::String::New(type);
	layer->url = Text::String::New(url);
	layer->cql = Text::String::NewOrNull(cql);
	this->mapLayers.Add(layer);
}

Bool AI::AISession::RemoveMapLayer(Text::CStringNN name)
{
	Sync::MutexUsage usage(this->mapLayersMut);
	UIntOS i = 0;
	while (i < this->mapLayers.GetCount())
	{
		NN<MapLayer> layer = this->mapLayers.GetItemNoCheck(i);
		if (layer->name->Equals(name))
		{
			this->mapLayers.RemoveAt(i);
			layer->name->Release();
			layer->type->Release();
			layer->url->Release();
			OPTSTR_DEL(layer->cql);
			MemFreeNN(layer);
			return true;
		}
		i++;
	}
	return false;
}

void AI::AISession::ClearMapLayers()
{
	Sync::MutexUsage usage(this->mapLayersMut);
	UIntOS i = this->mapLayers.GetCount();
	while (i-- > 0)
	{
		NN<MapLayer> layer = this->mapLayers.GetItemNoCheck(i);
		layer->name->Release();
		layer->type->Release();
		layer->url->Release();
		OPTSTR_DEL(layer->cql);
		MemFreeNN(layer);
	}
	this->mapLayers.Clear();
}

Bool AI::AISession::AppendMapLayers(NN<Text::JSONBuilder> json) const
{
	Sync::MutexUsage usage(this->mapLayersMut);
	if (this->mapLayers.GetCount() == 0)
		return false;
	json->ObjectBeginArray(CSTR("layers"));
	UIntOS i = 0;
	while (i < this->mapLayers.GetCount())
	{
		NN<MapLayer> layer = this->mapLayers.GetItemNoCheck(i);
		json->ArrayBeginObject();
		json->ObjectAddStr(CSTR("name"), layer->name);
		json->ObjectAddStr(CSTR("type"), layer->type);
		json->ObjectAddStr(CSTR("url"), layer->url);
		NN<Text::String> cql;
		if (layer->cql.SetTo(cql))
			json->ObjectAddStr(CSTR("cql"), cql);
		json->ObjectEnd();
		i++;
	}
	json->ArrayEnd();
	return true;
}

Optional<Text::String> AI::AISession::GetDataText() const
{
	return this->dataText;
}

void AI::AISession::SetDataText(Text::CStringNZ text)
{
	NN<Text::String> newText = Text::String::New(text);
	OPTSTR_DEL(this->dataText);
	this->dataText = newText;
}

void AI::AISession::ClearDataText()
{
	OPTSTR_DEL(this->dataText);
}

void AI::AISession::QueueFileMessage(NN<Net::OpenAIMessage> message)
{
	this->pendingFiles.Add(message);
}

void AI::AISession::FlushFileMessages()
{
	UIntOS i = 0;
	while (i < this->pendingFiles.GetCount())
	{
		this->chat->AddMessage(this->pendingFiles.GetItemNoCheck(i));
		i++;
	}
	this->pendingFiles.Clear();
}

UIntOS AI::SimpleAIAgent::GetUTF8PrefixLength(UnsafeArray<const UTF8Char> text, UIntOS maxLen)
{
	UIntOS prefixLen = maxLen;
	while (prefixLen > 0 && (text[prefixLen] & 0xc0) == 0x80)
	{
		prefixLen--;
	}
	if (prefixLen < maxLen)
	{
		UInt8 c = text[prefixLen];
		UIntOS charLen = c < 0x80 ? 1 : ((c & 0xe0) == 0xc0 ? 2 : ((c & 0xf0) == 0xe0 ? 3 : 4));
		if (prefixLen + charLen > maxLen)
			return prefixLen;
	}
	return maxLen;
}

Bool AI::SimpleAIAgent::SetArgs(NN<Data::VariObject> input, NN<Text::JSONObject> args)
{
	Data::ArrayListStringNN names;
	args->GetObjectNames(names);
	UIntOS i = 0;
	UIntOS j = names.GetCount();
	while (i < j)
	{
		NN<Text::String> name = names.GetItemNoCheck(i);
		NN<Text::JSONBase> value;
		if (!args->GetObjectValue(name->ToCString()).SetTo(value))
		{
			names.Clear();
			return false;
		}

		switch (value->GetType())
		{
		case Text::JSONType::String:
		{
			NN<Text::String> s;
			if (!args->GetObjectString(name->ToCString()).SetTo(s))
			{
				names.Clear();
				return false;
			}
			input->SetItemStr(name->ToCString(), s);
			break;
		}
		case Text::JSONType::INT32:
			input->SetItemI64(name->ToCString(), value->GetAsInt64());
			break;
		case Text::JSONType::INT64:
			input->SetItemI64(name->ToCString(), value->GetAsInt64());
			break;
		case Text::JSONType::Number:
			input->SetItemF64(name->ToCString(), value->GetAsDoubleOrNAN());
			break;
		case Text::JSONType::BOOL:
			input->SetItemBool(name->ToCString(), value->GetAsBool());
			break;
		case Text::JSONType::Null:
			input->SetItemNull(name->ToCString());
			break;
		case Text::JSONType::Object:
		case Text::JSONType::Array:
		{
			Text::StringBuilderUTF8 sb;
			value->ToJSONString(sb);
			NN<Text::String> valueStr = Text::String::New(sb.ToCString());
			input->SetItemStr(name->ToCString(), valueStr);
			valueStr->Release();
			break;
		}
		default:
			names.Clear();
			return false;
		}
		i++;
	}
	names.Clear();
	return true;
}

Optional<Text::String> AI::SimpleAIAgent::SendQuestion(NN<AISession> session, Text::CStringNZ question)
{
	session->pendingFiles.DeleteAll();
	NN<Net::OpenAIChatCompletion> chat = session->chat;
	chat->AddMessage(Net::OpenAIMessageRole::User, question);
	UIntOS toolRound = 0;
	while (toolRound < this->maxToolCalls)
	{
		NN<Net::OpenAIResult> result = this->openAI->SendChatCompletion(chat);
		if (result->GetStatusCode() < 200 || result->GetStatusCode() >= 300)
		{
			printf("SimpleAIAgent: HTTP status %u: %s\n", result->GetStatusCode(), result->GetResponseText()->v.Ptr());
			result.Delete();
			return nullptr;
		}
		session->AddTokenUsage(result);

		NN<Text::JSONBase> response;
		if (!Text::JSONBase::ParseJSON(result->GetResponseText()->ToCString()).SetTo(response))
		{
			printf("SimpleAIAgent: invalid JSON response: %s\n", result->GetResponseText()->v.Ptr());
			result.Delete();
			return nullptr;
		}
		NN<Text::JSONArray> choices;
		NN<Text::JSONObject> choice;
		NN<Text::JSONObject> message;
		if (!response->GetValueArray(CSTR("choices")).SetTo(choices) ||
			!choices->GetArrayObject(0).SetTo(choice) ||
			!choice->GetObjectObject(CSTR("message")).SetTo(message))
		{
			printf("SimpleAIAgent: response has no choices[0].message: %s\n", result->GetResponseText()->v.Ptr());
			response->EndUse();
			result.Delete();
			return nullptr;
		}

		NN<Text::JSONArray> toolCalls;
		if (!message->GetObjectArray(CSTR("tool_calls")).SetTo(toolCalls) || toolCalls->GetArrayLength() == 0)
		{
			NN<Text::String> content;
			Optional<Text::String> answer = message->GetValueNewString(CSTR("content"));
			if (answer.SetTo(content))
			{
				chat->AddMessage(Net::OpenAIMessageRole::Assistant, content->ToCString());
				session->AddTurn(question, content->ToCString());
				response->EndUse();
				result.Delete();
				return content;
			}
			printf("SimpleAIAgent: assistant response has neither tool calls nor string content: %s\n", result->GetResponseText()->v.Ptr());
			response->EndUse();
			result.Delete();
			return nullptr;
		}
		if (!session->allowTools)
		{
			printf("SimpleAIAgent: tool calls returned for a session without tools\n");
			response->EndUse();
			result.Delete();
			return nullptr;
		}

		Text::StringBuilderUTF8 rawMessage;
		message->ToJSONString(rawMessage);
		chat->AddAssistantToolCallMessage(rawMessage.ToCString());

		UIntOS callIndex = 0;
		UIntOS callCount = toolCalls->GetArrayLength();
		while (callIndex < callCount)
		{
			NN<Text::JSONObject> call;
			NN<Text::JSONObject> function;
			NN<Text::String> callId;
			NN<Text::String> functionName;
			NN<Text::String> arguments;
			if (!toolCalls->GetArrayObject(callIndex).SetTo(call) ||
				!call->GetObjectString(CSTR("id")).SetTo(callId) ||
				!call->GetObjectObject(CSTR("function")).SetTo(function) ||
				!function->GetObjectString(CSTR("name")).SetTo(functionName) ||
				!function->GetObjectString(CSTR("arguments")).SetTo(arguments))
			{
				printf("SimpleAIAgent: malformed tool call: %s\n", result->GetResponseText()->v.Ptr());
				session->pendingFiles.DeleteAll();
				response->EndUse();
				result.Delete();
				return nullptr;
			}

			NN<Text::JSONBase> argJSON;
			NN<Text::JSONObject> argObject;
			if (!Text::JSONBase::ParseJSON(arguments->ToCString()).SetTo(argJSON))
			{
				printf("SimpleAIAgent: invalid tool arguments: %s\n", arguments->v.Ptr());
				session->pendingFiles.DeleteAll();
				response->EndUse();
				result.Delete();
				return nullptr;
			}
			if (argJSON->GetType() != Text::JSONType::Object)
			{
				printf("SimpleAIAgent: tool arguments are not a JSON object: %s\n", arguments->v.Ptr());
				session->pendingFiles.DeleteAll();
				argJSON->EndUse();
				response->EndUse();
				result.Delete();
				return nullptr;
			}
			argObject = NN<Text::JSONObject>::ConvertFrom(argJSON);
			Data::VariObject input(Data::VariObject::NameType::Field);
			session->ClearDataText();
			Bool invoked = SimpleAIAgent::SetArgs(input, argObject) &&
				this->InvokeTool(functionName->ToCString(), input, session);
			Text::StringBuilderUTF8 toolOutput;
			if (!invoked)
			{
				toolOutput.Append(CSTR("Tool invocation failed."));
			}
			else
			{
				NN<Text::String> data;
				if (session->GetDataText().SetTo(data))
				{
					toolOutput.Append(data);
				}
				else
				{
					toolOutput.Append(CSTR("{}"));
				}
			}
			if (toolOutput.GetLength() > this->maxToolSize)
			{
				Text::CStringNN toolOutputStr = toolOutput.ToCString();
				UIntOS prefixLen = SimpleAIAgent::GetUTF8PrefixLength(toolOutputStr.v, this->maxToolSize);
				Text::StringBuilderUTF8 cappedOutput;
				cappedOutput.AppendC(toolOutputStr.v, prefixLen);
				cappedOutput.Append(CSTR("\n[Tool result truncated at "));
				cappedOutput.AppendUIntOS(this->maxToolSize);
				cappedOutput.Append(CSTR(" bytes.]"));
				chat->AddToolResultMessage(callId->ToCString(), cappedOutput.ToCString());
			}
			else
			{
				chat->AddToolResultMessage(callId->ToCString(), toolOutput.ToCString());
			}
			argJSON->EndUse();
			callIndex++;
		}
		session->FlushFileMessages();

		response->EndUse();
		result.Delete();
		toolRound++;
	}
	printf("SimpleAIAgent: stopped after %d tool-call rounds without a final answer\n", (Int32)this->maxToolCalls);
	return nullptr;
}

AI::SimpleAIAgent::SimpleAIAgent(NN<Net::OpenAIClient> openAI, Text::CStringNZ modelName) : openAI(openAI), modelName(Text::String::New(modelName))
{
	this->maxToolCalls = 8;
	this->maxToolSize = 8192;
}

AI::SimpleAIAgent::~SimpleAIAgent()
{
	this->modelName->Release();
}

NN<AI::AISession> AI::SimpleAIAgent::CreateSession(Text::CStringNZ systemPrompt, Bool withTools) const
{
	NN<AISession> session;
	NEW_CLASSNN(session, AISession(this->modelName->ToCString(), systemPrompt));
	session->allowTools = withTools;

	UIntOS i = 0;
	UIntOS toolCount = withTools ? this->GetToolCount() : 0;
	while (i < toolCount)
	{
		NN<AI::AITool> skill;
		if (this->GetTool(i).SetTo(skill))
		{
			NN<Net::OpenAIToolParameters> parameters;
			NEW_CLASSNN(parameters, Net::OpenAIToolParameters());
			skill->GetParameters(parameters);
			Text::StringBuilderUTF8 description;
			skill->GetDescription(description);
			NN<Net::OpenAITool> tool;
			NEW_CLASSNN(tool, Net::OpenAITool(skill->GetName(), description.ToCString(), parameters));
			session->chat->AddTool(tool);
			tool->EndUse();
			parameters->EndUse();
		}
		i++;
	}
	return session;
}

Optional<Text::String> AI::SimpleAIAgent::Ask(NN<AISession> session, Text::CStringNZ question)
{
	return this->SendQuestion(session, question);
}

void AI::SimpleAIAgent::SetMaxToolCalls(UIntOS maxToolCalls)
{
	this->maxToolCalls = maxToolCalls;
}
