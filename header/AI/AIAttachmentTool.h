#ifndef _SM_AI_AIATTACHMENTTOOL
#define _SM_AI_AIATTACHMENTTOOL
#include "AI/AITool.h"

namespace AI
{
	class AIAttachmentTool : public AITool
	{
	private:
		Optional<Text::String> path;
	public:
		AIAttachmentTool();
		virtual ~AIAttachmentTool();
		virtual Text::CStringNN GetName() const;
		virtual void GetDescription(NN<Text::StringBuilderUTF8> sb) const;
		virtual void GetParameters(NN<Net::OpenAIToolParameters> parameters) const;
		virtual void SetMaxToolSize(UIntOS maxToolSize);
		virtual void SetAttachmentPath(Text::CString path);
		virtual Bool Invoke(Text::CStringNN sessionId, NN<Data::VariObject> input, NN<AISession> session);
	};
}
#endif
