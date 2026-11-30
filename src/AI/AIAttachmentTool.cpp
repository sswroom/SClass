#include "Stdafx.h"
#include "AI/AIAttachmentTool.h"
#include "AI/AISession.h"
#include "IO/FileStream.h"
#include "Data/ByteBuffer.h"
#include "IO/Path.h"
#include "Net/MIME.h"
#include "Text/JSONBuilder.h"
#include "Text/TextBinEnc/Base64Enc.h"

AI::AIAttachmentTool::AIAttachmentTool()
{
	this->path = nullptr;
}

AI::AIAttachmentTool::~AIAttachmentTool()
{
	OPTSTR_DEL(this->path);
}

Text::CStringNN AI::AIAttachmentTool::GetName() const
{
	return CSTR("manage_attachments");
}

void AI::AIAttachmentTool::GetDescription(NN<Text::StringBuilderUTF8> sb) const
{
	sb->Append(CSTR("List session attachments, remove one from the session, or submit an image or PDF up to 20 MiB to the model. Indices are zero-based and change after removal. Removing an attachment does not delete the file."));
}

void AI::AIAttachmentTool::GetParameters(NN<Net::OpenAIToolParameters> parameters) const
{
	parameters->AddParameter(CSTR("action"), CSTR("list, remove, or submit"), Net::OpenAIToolParameterType::String, true);
	parameters->AddParameter(CSTR("index"), CSTR("Zero-based attachment index, required for remove and submit"), Net::OpenAIToolParameterType::Integer, false);
}

void AI::AIAttachmentTool::SetMaxToolSize(UIntOS maxToolSize)
{
}

void AI::AIAttachmentTool::SetAttachmentPath(Text::CString path)
{
	OPTSTR_DEL(this->path);
	this->path = Text::String::NewOrNull(path);
}

Bool AI::AIAttachmentTool::Invoke(Text::CStringNN sessionId, NN<Data::VariObject> input, NN<AISession> session)
{
	NN<Data::VariItem> item;
	NN<Text::String> action;
	if (!input->GetItem(U8STR("action")).SetTo(item) || !item->GetAsNewString().SetTo(action))
	{
		session->SetDataText(CSTR("Missing or invalid action."));
		return true;
	}
	Bool list = action->Equals(UTF8STRC("list"));
	Bool remove = action->Equals(UTF8STRC("remove"));
	Bool submit = action->Equals(UTF8STRC("submit"));
	action->Release();
	if (list)
	{
		Text::JSONBuilder json(Text::JSONBuilder::OT_ARRAY);
		UIntOS i = 0;
		while (i < session->GetAttachmentCount())
		{
			NN<Text::String> attachment;
			if (session->GetAttachment(i).SetTo(attachment))
			{
				json.ArrayBeginObject();
				json.ObjectAddUInt64(CSTR("index"), i);
				json.ObjectAddStr(CSTR("path"), attachment);
				json.ObjectEnd();
			}
			i++;
		}
		session->SetDataText(json.Build());
		return true;
	}
	if (!remove && !submit)
	{
		session->SetDataText(CSTR("Invalid action; use list, remove, or submit."));
		return true;
	}
	UIntOS index;
	NN<Text::String> attachment;
	if (!input->GetItem(U8STR("index")).SetTo(item) ||
		(item->GetItemType() != Data::VariItem::ItemType::I64 && item->GetItemType() != Data::VariItem::ItemType::I32 &&
		item->GetItemType() != Data::VariItem::ItemType::U64 && item->GetItemType() != Data::VariItem::ItemType::U32 &&
		item->GetItemType() != Data::VariItem::ItemType::I16 && item->GetItemType() != Data::VariItem::ItemType::U16 &&
		item->GetItemType() != Data::VariItem::ItemType::I8 && item->GetItemType() != Data::VariItem::ItemType::U8) ||
		!GetUIntOSInput(input, U8STR("index"), 0, index) ||
		!session->GetAttachment(index).SetTo(attachment))
	{
		session->SetDataText(CSTR("Invalid attachment index; list attachments first."));
		return true;
	}
	if (remove)
	{
		session->RemoveAttachment(index);
		session->SetDataText(CSTR("Attachment removed from the session."));
		return true;
	}
	NN<Text::String> path;
	if (!this->path.SetTo(path) || path->leng == 0)
	{
		session->SetDataText(CSTR("Attachment directory is not configured."));
		return true;
	}
	// Only relative paths with ordinary components may be resolved beneath the attachment directory.
	UIntOS start = 0;
	UIntOS i = 0;
	while (i <= attachment->leng)
	{
		UTF8Char c = i == attachment->leng ? '/' : attachment->v[i];
		if (c == '\\' || c == ':')
			break;
		if (c == '/')
		{
			UIntOS len = i - start;
			if (len == 0 || (len == 1 && attachment->v[start] == '.') ||
				(len == 2 && attachment->v[start] == '.' && attachment->v[start + 1] == '.'))
				break;
			start = i + 1;
		}
		i++;
	}
	if (i <= attachment->leng)
	{
		session->SetDataText(CSTR("Invalid attachment path."));
		return true;
	}
	Text::CStringNN mime = Net::MIME::GetMIMEFromFileName(attachment->v, attachment->leng);
	Bool image = mime.Equals(UTF8STRC("image/png")) || mime.Equals(UTF8STRC("image/jpeg")) ||
		mime.Equals(UTF8STRC("image/gif")) || mime.Equals(UTF8STRC("image/webp"));
	if (!image && !mime.Equals(UTF8STRC("application/pdf")))
	{
		session->SetDataText(CSTR("Unsupported attachment type; only PNG, JPEG, GIF, WebP, and PDF can be submitted."));
		return true;
	}
	Text::StringBuilderUTF8 filePath;
	filePath.Append(path);
	if (!filePath.EndsWith('/') && !filePath.EndsWith('\\'))
		filePath.AppendUTF8Char(IO::Path::PATH_SEPERATOR);
	filePath.Append(attachment);
	IO::FileStream file(filePath.ToCString(), IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
	if (file.IsError())
	{
		session->SetDataText(CSTR("Cannot open attachment."));
		return true;
	}
	UInt64 size = file.GetLength();
	if (file.IsError() || size == 0 || size > 20 * 1024 * 1024)
	{
		session->SetDataText(CSTR("Cannot read attachment, or it is empty or exceeds 20 MiB."));
		return true;
	}
	Data::ByteBuffer data((UIntOS)size);
	UIntOS readSize = 0;
	while (readSize < (UIntOS)size)
	{
		UIntOS count = file.Read(data.SubArray(readSize));
		if (count == 0)
			break;
		readSize += count;
	}
	if (file.IsError() || readSize != size || file.GetLength() != size)
	{
		session->SetDataText(CSTR("Failed to read the complete attachment."));
		return true;
	}
	Text::StringBuilderUTF8 encoded;
	encoded.Append(CSTR("data:"));
	encoded.Append(mime);
	encoded.Append(CSTR(";base64,"));
	Text::TextBinEnc::Base64Enc b64;
	b64.EncodeBin(encoded, data.Arr(), (UIntOS)size);
	Text::StringBuilderUTF8 content;
	content.Append(CSTR("Submitted attachment: "));
	content.Append(attachment);
	Text::CStringNN fileName = attachment->ToCString();
	UIntOS slash = fileName.LastIndexOf('/');
	if (slash != INVALID_INDEX)
		fileName = fileName.Substring(slash + 1);
	NN<Net::OpenAIMessage> message;
	NEW_CLASSNN(message, Net::OpenAIMessage(content.ToCString(), fileName, encoded.ToCString(), image));
	session->QueueFileMessage(message);
	session->SetDataText(CSTR("Attachment will be submitted in the next message."));
	return true;
}
