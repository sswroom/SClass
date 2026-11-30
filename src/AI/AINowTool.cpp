#include "Stdafx.h"
#include "AI/AISession.h"
#include "AI/AINowTool.h"

AI::AINowTool::AINowTool()
{
}

AI::AINowTool::~AINowTool()
{
}

Text::CStringNN AI::AINowTool::GetName() const
{
	return CSTR("Now");
}

void AI::AINowTool::GetDescription(NN<Text::StringBuilderUTF8> sb) const
{
	sb->Append(CSTR("Get the current date and time"));
}

void AI::AINowTool::GetParameters(NN<Net::OpenAIToolParameters> parameters) const
{
}

Bool AI::AINowTool::Invoke(Text::CStringNN sessionId, NN<Data::VariObject> input, NN<AISession> session)
{
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr = Data::Timestamp::Now().ToString(sbuff);
	session->SetDataText(CSTRP(sbuff, sptr));
	return true;
}

void AI::AINowTool::SetMaxToolSize(UIntOS maxToolSize)
{
}
