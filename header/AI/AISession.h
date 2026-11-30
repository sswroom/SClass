#ifndef _SM_AI_AISESSION
#define _SM_AI_AISESSION
#include "Data/ArrayListStringNN.h"
#include "Net/OpenAIClient.h"

namespace AI
{
	class SimpleAIAgent;
	class AIAgent;

	class AISession
	{
		friend class SimpleAIAgent;
		friend class AIAgent;

	private:
		NN<Text::String> sessionId;
		NN<Text::String> modelName;
		NN<Net::OpenAIChatCompletion> chat;
		Data::ArrayListStringNN sessionLines;
		Data::ArrayListStringNN attachments;
		Optional<Text::String> dataText;
		Data::ArrayListNN<Net::OpenAIMessage> pendingFiles;

		static NN<Text::String> NewAISessionId();
		void AddTurn(Text::CStringNN question, Text::CStringNN answer);
		void ClearDataText();
	public:
		AISession(Text::CStringNN modelName, Text::CStringNN systemPrompt);
		~AISession();
		Text::CStringNN GetSessionId() const;
		NN<Text::String> GetText() const;
		UIntOS GetMessageCount() const;
		Optional<Net::OpenAIMessage> GetMessage(UIntOS index) const;
		UIntOS GetAttachmentCount() const;
		Optional<Text::String> GetAttachment(UIntOS index) const;
		void AddAttachment(NN<Text::String> attachment);
		Bool RemoveAttachment(UIntOS index);
		// The returned string is owned by the session and changes with each tool invocation.
		Optional<Text::String> GetDataText() const;
		void SetDataText(Text::CStringNN text);
		// Takes ownership; flush only after all tool results in the current round.
		void QueueFileMessage(NN<Net::OpenAIMessage> message);
		void FlushFileMessages();
	};
}
#endif
