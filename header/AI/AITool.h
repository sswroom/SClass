#ifndef _SM_AI_AITOOL
#define _SM_AI_AITOOL
#include "Data/VariObject.h"
#include "Net/OpenAIClient.h"
#include "Text/StringBuilderUTF8.h"

namespace AI
{
	class AISession;

	class AITool
	{
	public:
		static Bool GetUIntOSInput(NN<Data::VariObject> input, UnsafeArray<const UTF8Char> name, UIntOS defaultValue, OutParam<UIntOS> value);
		static Bool GetNumber(NN<Data::VariObject> input, UnsafeArray<const UTF8Char> name, OutParam<Double> value);
		static Bool GetUInt32(NN<Data::VariObject> input, UnsafeArray<const UTF8Char> name, OutParam<UInt32> value);
	public:
		virtual ~AITool() {};
		virtual Text::CStringNN GetName() const = 0;
		virtual void GetDescription(NN<Text::StringBuilderUTF8> sb) const = 0;
		virtual void GetParameters(NN<Net::OpenAIToolParameters> parameters) const = 0;
		virtual void SetMaxToolSize(UIntOS maxToolSize) = 0;
		virtual void SetAttachmentPath(Text::CString path) {}
		// SetDataText supplies the tool result; AddAttachment adds an attachment to the session.
		virtual Bool Invoke(Text::CStringNN sessionId, NN<Data::VariObject> input, NN<AISession> output) = 0;
	};

}
#endif
