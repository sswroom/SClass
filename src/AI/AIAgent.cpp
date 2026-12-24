#include "Stdafx.h"
#include "AI/AIAgent.h"

AI::AIAgent::AIAgent()
{
	this->maxToolSize = 8192;
	this->attachmentPath = nullptr;
}

AI::AIAgent::~AIAgent()
{
	OPTSTR_DEL(this->attachmentPath);
}

Bool AI::AIAgent::AddTool(NN<AITool> tool)
{
	UIntOS i = this->tools.GetCount();
	while (i-- > 0)
	{
		if (this->tools.GetItemNoCheck(i)->GetName().Equals(tool->GetName()))
			return false;
	}
	this->tools.Add(tool);
	tool->SetMaxToolSize(this->maxToolSize);
	tool->SetAttachmentPath(OPTSTR_CSTR(this->attachmentPath));
	return true;
}

Optional<AI::AITool> AI::AIAgent::RemoveTool(Text::CStringNZ name)
{
	UIntOS i = this->tools.GetCount();
	while (i-- > 0)
	{
		if (this->tools.GetItemNoCheck(i)->GetName().Equals(name))
			return this->tools.RemoveAt(i);
	}
	return nullptr;
}

UIntOS AI::AIAgent::GetToolCount() const
{
	return this->tools.GetCount();
}

Optional<AI::AITool> AI::AIAgent::GetTool(UIntOS index) const
{
	return this->tools.GetItem(index);
}

Bool AI::AIAgent::InvokeTool(Text::CStringNZ name, NN<Data::VariObject> input, NN<AISession> session) const
{
	session->ClearDataText();
	UIntOS i = this->tools.GetCount();
	while (i-- > 0)
	{
		NN<AITool> tool = this->tools.GetItemNoCheck(i);
		if (tool->GetName().Equals(name))
			return tool->Invoke(input, session);
	}

	printf("AIAgent: tool not found: %s\n", Text::StringBuilderUTF8().Append(name)->ToCString().v.Ptr());
	return false;
}

void AI::AIAgent::SetAttachmentPath(Text::CString path)
{
	OPTSTR_DEL(this->attachmentPath);
	this->attachmentPath = Text::String::NewOrNull(path);
	UIntOS i = this->tools.GetCount();
	while (i-- > 0)
	{
		this->tools.GetItemNoCheck(i)->SetAttachmentPath(path);
	}
}

void AI::AIAgent::SetMaxToolSize(UIntOS maxToolSize)
{
	this->maxToolSize = maxToolSize;
	UIntOS i = this->tools.GetCount();
	while (i-- > 0)
	{
		this->tools.GetItemNoCheck(i)->SetMaxToolSize(maxToolSize);
	}
}
