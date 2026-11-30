#ifndef _SM_AI_AIAGENT
#define _SM_AI_AIAGENT
#include "AI/AISession.h"
#include "AI/AITool.h"
#include "Data/ArrayListNN.hpp"

namespace AI
{
	class AIAgent
	{
	protected:
		UIntOS maxToolSize;
	private:
		Data::ArrayListNN<AITool> tools;
		Optional<Text::String> attachmentPath;

	public:
		AIAgent();
		virtual ~AIAgent();

		virtual NN<AISession> CreateSession(Text::CStringNN systemPrompt) const = 0;
		virtual Optional<Text::String> Ask(NN<AISession> session, Text::CStringNN question) = 0;
		
		Bool AddTool(NN<AITool> tool);
		Optional<AITool> RemoveTool(Text::CStringNN name);
		UIntOS GetToolCount() const;
		Optional<AITool> GetTool(UIntOS index) const;
		Bool InvokeTool(Text::CStringNN name, Text::CStringNN sessionId, NN<Data::VariObject> input, NN<AISession> output) const;
		void SetMaxToolSize(UIntOS maxToolSize);
		// Applied to existing tools and to tools added later.
		void SetAttachmentPath(Text::CString path);
	};
}
#endif
