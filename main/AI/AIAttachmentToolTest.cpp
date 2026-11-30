#include "Stdafx.h"
#include "AI/AIAgent.h"
#include "AI/AIAttachmentTool.h"
#include "AI/AIReadDBTool.h"
#include "AI/AIReadMDTool.h"
#include "AI/AISession.h"
#include "Core/Core.h"
#include "DB/SQLiteFile.h"
#include "IO/FileStream.h"
#include "IO/Path.h"
#include "Text/MyString.h"

#define CHECK(expr) if (!(expr)) { printf("AIAttachmentToolTest: failed at line %d\n", __LINE__); return false; }

class TestAgent : public AI::AIAgent
{
public:
	virtual NN<AI::AISession> CreateSession(Text::CStringNN systemPrompt) const
	{
		NN<AI::AISession> session;
		NEW_CLASSNN(session, AI::AISession(CSTR("test"), systemPrompt));
		return session;
	}

	virtual Optional<Text::String> Ask(NN<AI::AISession> session, Text::CStringNN question)
	{
		return nullptr;
	}
};

class TestOutputTool : public AI::AITool
{
public:
	virtual Text::CStringNN GetName() const { return CSTR("test_output"); }
	virtual void GetDescription(NN<Text::StringBuilderUTF8> sb) const {}
	virtual void GetParameters(NN<Net::OpenAIToolParameters> parameters) const {}
	virtual void SetMaxToolSize(UIntOS maxToolSize) {}
	virtual Bool Invoke(Text::CStringNN sessionId, NN<Data::VariObject> input, NN<AI::AISession> session)
	{
		if (input->HasItem(U8STR("write")))
		{
			session->SetDataText(CSTR("result"));
			NN<Text::String> name = Text::String::New(CSTR("result.png"));
			session->AddAttachment(name);
			name->Release();
		}
		return true;
	}
};

static Bool TestOutput()
{
	TestAgent agent;
	TestOutputTool tool;
	AI::AISession session(CSTR("test"), CSTR(""));
	Data::VariObject input(Data::VariObject::NameType::Field);
	CHECK(agent.AddTool(tool));
	CHECK(session.GetDataText().IsNull());
	session.SetDataText(CSTR("old"));
	input.SetItemBool(U8STR("write"), true);
	CHECK(agent.InvokeTool(CSTR("test_output"), CSTR("test"), input, session));
	NN<Text::String> text;
	NN<Text::String> attachment;
	CHECK(session.GetDataText().SetTo(text) && text->Equals(UTF8STRC("result")));
	CHECK(session.GetAttachmentCount() == 1 && session.GetAttachment(0).SetTo(attachment) && attachment->Equals(UTF8STRC("result.png")));
	session.SetDataText(text->ToCString());
	CHECK(session.GetDataText().SetTo(text) && text->Equals(UTF8STRC("result")));
	Data::VariObject emptyInput(Data::VariObject::NameType::Field);
	CHECK(agent.InvokeTool(CSTR("test_output"), CSTR("test"), emptyInput, session));
	CHECK(session.GetDataText().IsNull() && session.GetAttachmentCount() == 1);
	session.SetDataText(CSTR(""));
	CHECK(session.GetDataText().SetTo(text) && text->leng == 0);
	return true;
}

static Bool TestDBOutput(Text::CStringNN path)
{
	DB::SQLiteFile db(CSTR(":memory:"));
	CHECK(!db.IsError());
	AI::AIReadDBTool tool(db, CSTR(""), true, nullptr);
	tool.SetAttachmentPath(path);
	AI::AISession session(CSTR("test"), CSTR(""));
	Data::VariObject input(Data::VariObject::NameType::Field);
	input.SetItemStr(U8STR("action"), U8STR("sql2xlsx"));
	input.SetItemStr(U8STR("sql"), U8STR("SELECT 42 AS value"));
	input.SetItemStr(U8STR("fileName"), U8STR("report"));
	input.SetItemStr(U8STR("sheetName"), U8STR("Sheet1"));
	Bool ok = tool.Invoke(CSTR("test"), input, session);
	NN<Text::String> text;
	NN<Text::String> attachment;
	ok = ok && session.GetDataText().SetTo(text) && text->Equals(UTF8STRC("Attachment test_report.xlsx added to user with 1 rows."));
	CHECK(session.GetAttachment(0).SetTo(attachment));
	ok = ok && session.GetAttachmentCount() == 1;
	Text::CStringNN relativePath = attachment->ToCString();
	UIntOS slash = relativePath.LastIndexOf('/');
	CHECK(slash != INVALID_INDEX);
	Text::StringBuilderUTF8 filePath;
	filePath.Append(path);
	filePath.AppendUTF8Char(IO::Path::PATH_SEPERATOR);
	filePath.Append(relativePath);
	Text::StringBuilderUTF8 outputDir;
	outputDir.Append(path);
	outputDir.AppendUTF8Char(IO::Path::PATH_SEPERATOR);
	outputDir.AppendC(relativePath.v, slash);
	Bool exists = IO::Path::GetPathType(filePath.ToCString()) == IO::Path::PathType::File;
	Bool deleted = IO::Path::DeleteFile(filePath.ToString());
	Bool removedDir = IO::Path::RemoveDirectory(outputDir.ToString());
	return ok && exists && deleted && removedDir;
}

static Bool TestMarkdownOutput(Text::CStringNN path)
{
	Text::StringBuilderUTF8 filePath;
	filePath.Append(path);
	filePath.Append(CSTR("/note.md"));
	const UInt8 content[] = {'n', 'e', 'e', 'd', 'l', 'e', '\n'};
	Bool ok;
	{
		IO::FileStream file(filePath.ToCString(), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
		ok = !file.IsError() && file.Write(Data::ByteArrayR(content, sizeof(content))) == sizeof(content);
	}
	if (ok)
	{
		AI::AIReadMDTool tool(path);
		AI::AISession session(CSTR("test"), CSTR(""));
		Data::VariObject input(Data::VariObject::NameType::Field);
		input.SetItemStr(U8STR("action"), U8STR("list_files"));
		NN<Text::String> text;
		ok = tool.Invoke(CSTR("test"), input, session) && session.GetDataText().SetTo(text) &&
			text->Equals(UTF8STRC("[\"note.md\"]"));
		input.SetItemStr(U8STR("action"), U8STR("search"));
		input.SetItemStr(U8STR("keyword"), U8STR("needle"));
		ok = ok && tool.Invoke(CSTR("test"), input, session) && session.GetDataText().SetTo(text) &&
			Text::StrIndexOf(text->v, U8STR("\"line\":\"needle\"")) != INVALID_INDEX;
	}
	Bool removed = IO::Path::DeleteFile(filePath.ToString());
	CHECK(ok && removed);
	return true;
}

static Bool HasResult(NN<AI::AISession> session, Text::CStringNN expected)
{
	NN<Text::String> data;
	if (!session->GetDataText().SetTo(data))
		return false;
	return data->Equals(expected);
}

static Bool WriteLargeFile(Text::CStringNN path, UIntOS size)
{
	IO::FileStream file(path, IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
	if (file.IsError())
		return false;
	UInt8 bytes[4096] = {0};
	while (size > 0)
	{
		UIntOS count = size < sizeof(bytes) ? size : sizeof(bytes);
		if (file.Write(Data::ByteArrayR(bytes, count)) != count)
			return false;
		size -= count;
	}
	return !file.IsError();
}

static Bool TestAttachment(Text::CStringNN path)
{
	AI::AISession session(CSTR("test"), CSTR(""));
	AI::AIAttachmentTool tool;
	TestAgent agent;
	agent.SetAttachmentPath(path);
	CHECK(agent.AddTool(tool));
	NN<Text::String> name = Text::String::New(CSTR("image.png"));
	session.AddAttachment(name);
	name->Release();
	name = Text::String::New(CSTR("doc.pdf"));
	session.AddAttachment(name);
	name->Release();
	name = Text::String::New(CSTR("data.xlsx"));
	session.AddAttachment(name);
	name->Release();
	name = Text::String::New(CSTR("../escape.png"));
	session.AddAttachment(name);
	name->Release();
	name = Text::String::New(CSTR("large.pdf"));
	session.AddAttachment(name);
	name->Release();
	name = Text::String::New(CSTR("missing.pdf"));
	session.AddAttachment(name);
	name->Release();

	Data::VariObject input(Data::VariObject::NameType::Field);
	input.SetItemStr(U8STR("action"), U8STR("list"));
	CHECK(tool.Invoke(CSTR("test"), input, session));
	NN<Text::String> list;
	CHECK(session.GetDataText().SetTo(list));
	NN<Text::JSONBase> json;
	Bool valid = Text::JSONBase::ParseJSONStr(list->ToCString()).SetTo(json);
	CHECK(valid);
	NN<Text::JSONArray> array;
	CHECK(json->GetType() == Text::JSONType::Array);
	array = NN<Text::JSONArray>::ConvertFrom(json);
	CHECK(array->GetArrayLength() == 6);
	json->EndUse();

	input.SetItemStr(U8STR("action"), U8STR("submit"));
	input.SetItemI32(U8STR("index"), -1);
	CHECK(tool.Invoke(CSTR("test"), input, session));
	CHECK(HasResult(session, CSTR("Invalid attachment index; list attachments first.")));
	input.SetItemF64(U8STR("index"), 0.5);
	CHECK(tool.Invoke(CSTR("test"), input, session));
	CHECK(HasResult(session, CSTR("Invalid attachment index; list attachments first.")));
	input.SetItemI32(U8STR("index"), 2);
	CHECK(tool.Invoke(CSTR("test"), input, session));
	CHECK(HasResult(session, CSTR("Unsupported attachment type; only PNG, JPEG, GIF, WebP, and PDF can be submitted.")));
	input.SetItemI32(U8STR("index"), 3);
	CHECK(tool.Invoke(CSTR("test"), input, session));
	CHECK(HasResult(session, CSTR("Invalid attachment path.")));
	input.SetItemI32(U8STR("index"), 4);
	CHECK(tool.Invoke(CSTR("test"), input, session));
	CHECK(HasResult(session, CSTR("Cannot read attachment, or it is empty or exceeds 20 MiB.")));
	input.SetItemI32(U8STR("index"), 5);
	CHECK(tool.Invoke(CSTR("test"), input, session));
	CHECK(HasResult(session, CSTR("Cannot open attachment.")));
	CHECK(session.GetMessageCount() == 0);

	input.SetItemI32(U8STR("index"), 0);
	agent.SetAttachmentPath(nullptr);
	CHECK(tool.Invoke(CSTR("test"), input, session));
	CHECK(HasResult(session, CSTR("Attachment directory is not configured.")));
	agent.SetAttachmentPath(path);
	CHECK(tool.Invoke(CSTR("test"), input, session));
	CHECK(HasResult(session, CSTR("Attachment will be submitted in the next message.")));
	input.SetItemI32(U8STR("index"), 1);
	CHECK(tool.Invoke(CSTR("test"), input, session));
	CHECK(HasResult(session, CSTR("Attachment will be submitted in the next message.")));
	CHECK(session.GetMessageCount() == 0);
	session.FlushFileMessages();
	CHECK(session.GetMessageCount() == 2);
	NN<Net::OpenAIMessage> message;
	CHECK(session.GetMessage(0).SetTo(message));
	Text::StringBuilderUTF8 serialized;
	message->ToJSON(serialized);
	CHECK(Text::StrIndexOf(serialized.ToString(), U8STR("\"type\":\"image_url\"")) != INVALID_INDEX);
	CHECK(Text::StrIndexOf(serialized.ToString(), U8STR("data:image/png;base64,AAEC")) != INVALID_INDEX);
	serialized.ClearStr();
	CHECK(session.GetMessage(1).SetTo(message));
	message->ToJSON(serialized);
	CHECK(Text::StrIndexOf(serialized.ToString(), U8STR("\"type\":\"file\"")) != INVALID_INDEX);
	CHECK(Text::StrIndexOf(serialized.ToString(), U8STR("\"filename\":\"doc.pdf\"")) != INVALID_INDEX);
	CHECK(Text::StrIndexOf(serialized.ToString(), U8STR("data:application/pdf;base64,AAEC")) != INVALID_INDEX);
	CHECK(Text::JSONBase::ParseJSONStr(serialized.ToCString()).SetTo(json));
	json->EndUse();
	input.SetItemStr(U8STR("action"), U8STR("remove"));
	input.SetItemI32(U8STR("index"), 0);
	CHECK(tool.Invoke(CSTR("test"), input, session));
	CHECK(session.GetAttachmentCount() == 5);
	CHECK(session.GetAttachment(0).SetTo(name) && name->Equals(UTF8STRC("doc.pdf")));
	Text::StringBuilderUTF8 imagePath;
	imagePath.Append(path);
	imagePath.Append(CSTR("/image.png"));
	CHECK(IO::Path::GetPathType(imagePath.ToCString()) == IO::Path::PathType::File);
	input.SetItemI32(U8STR("index"), 9);
	CHECK(tool.Invoke(CSTR("test"), input, session));
	CHECK(HasResult(session, CSTR("Invalid attachment index; list attachments first.")));
	CHECK(session.GetAttachmentCount() == 5);
	Text::StringBuilderUTF8 largePath;
	largePath.Append(path);
	largePath.Append(CSTR("/large.pdf"));
	CHECK(WriteLargeFile(largePath.ToCString(), 20 * 1024 * 1024));
	input.SetItemStr(U8STR("action"), U8STR("submit"));
	input.SetItemI32(U8STR("index"), 3);
	CHECK(tool.Invoke(CSTR("test"), input, session));
	CHECK(HasResult(session, CSTR("Attachment will be submitted in the next message.")));
	return true;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	AI::AISession unique(CSTR("test"), CSTR(""));
	Text::CStringNN id = unique.GetSessionId();
	UTF8Char tempPath[512];
	UnsafeArray<UTF8Char> tempEnd = IO::Path::GetTempFile(tempPath, id.v, id.leng);
	Text::CStringNN dir = CSTRP(tempPath, tempEnd);
	if (!IO::Path::CreateDirectory(dir))
		return 1;
	Text::StringBuilderUTF8 imagePath;
	imagePath.Append(dir);
	imagePath.Append(CSTR("/image.png"));
	Text::StringBuilderUTF8 pdfPath;
	pdfPath.Append(dir);
	pdfPath.Append(CSTR("/doc.pdf"));
	Text::StringBuilderUTF8 largePath;
	largePath.Append(dir);
	largePath.Append(CSTR("/large.pdf"));
	UInt8 bytes[] = {0, 1, 2};
	Bool written;
	{
		IO::FileStream image(imagePath.ToCString(), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
		IO::FileStream pdf(pdfPath.ToCString(), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
		written = !image.IsError() && !pdf.IsError() &&
			image.Write(Data::ByteArrayR(bytes, sizeof(bytes))) == sizeof(bytes) && pdf.Write(Data::ByteArrayR(bytes, sizeof(bytes))) == sizeof(bytes);
	}
	written = written && WriteLargeFile(largePath.ToCString(), 20 * 1024 * 1024 + 1);
	Bool passed = written && TestOutput() && TestDBOutput(dir) && TestMarkdownOutput(dir) && TestAttachment(dir);
	Bool removedImage = IO::Path::DeleteFile(imagePath.ToString());
	Bool removedPdf = IO::Path::DeleteFile(pdfPath.ToString());
	Bool removedLarge = IO::Path::DeleteFile(largePath.ToString());
	Bool removedDir = IO::Path::RemoveDirectory(tempPath);
	return passed && removedImage && removedPdf && removedLarge && removedDir ? 0 : 1;
}
