#ifndef _SM_AI_AIMAPSOURCETOOL
#define _SM_AI_AIMAPSOURCETOOL
#include "AI/AITool.h"
#include "Text/JSON.h"

namespace AI
{
	class AIMapSourceTool : public AITool
	{
	private:
		Optional<Text::JSONArray> sources;
		UIntOS maxToolSize;

	public:
		AIMapSourceTool(Text::CStringNN fileName);
		virtual ~AIMapSourceTool();
		Bool IsValid() const;
		virtual Text::CStringNN GetName() const;
		virtual void GetDescription(NN<Text::StringBuilderUTF8> sb) const;
		virtual void GetParameters(NN<Net::OpenAIToolParameters> parameters) const;
		virtual void SetMaxToolSize(UIntOS maxToolSize);
		virtual Bool Invoke(NN<Data::VariObject> input, NN<AISession> session);
	};
}
#endif
