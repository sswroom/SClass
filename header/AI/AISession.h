#ifndef _SM_AI_AISESSION
#define _SM_AI_AISESSION
#include "Data/ArrayListStringNN.h"
#include "Net/OpenAIClient.h"
#include "Sync/Mutex.h"
#include "Text/JSONBuilder.h"

namespace AI
{
	class SimpleAIAgent;
	class AIAgent;

	class AISession
	{
		friend class SimpleAIAgent;
		friend class AIAgent;

	private:
		struct MapLayer
		{
			NN<Text::String> name;
			NN<Text::String> type;
			NN<Text::String> url;
			Optional<Text::String> cql;
		};
		NN<Text::String> sessionId;
		NN<Text::String> modelName;
		NN<Net::OpenAIChatCompletion> chat;
		Data::ArrayListStringNN sessionLines;
		Data::ArrayListStringNN attachments;
		Data::ArrayListNN<MapLayer> mapLayers;
		Sync::Mutex mapLayersMut;
		Optional<Text::String> dataText;
		Data::ArrayListNN<Net::OpenAIMessage> pendingFiles;
		Int64 inputTokens;
		Int64 outputTokens;
		Int64 totalTokens;
		Bool hasInputTokens;
		Bool hasOutputTokens;
		Bool hasTotalTokens;
		Bool allowTools;

		static NN<Text::String> NewAISessionId();
		void AddTurn(Text::CStringNN question, Text::CStringNN answer);
		void ClearDataText();
		void AddTokenUsage(NN<Net::OpenAIResult> result);
	public:
		AISession(Text::CStringNN modelName, Text::CStringNN systemPrompt);
		~AISession();
		Text::CStringNN GetSessionId() const;
		NN<Text::String> GetText() const;
		// Usage is cumulative across all model calls in this session, including tool rounds.
		Bool GetInputTokens(OutParam<Int64> inputTokens) const;
		Bool GetOutputTokens(OutParam<Int64> outputTokens) const;
		Bool GetTotalTokens(OutParam<Int64> totalTokens) const;
		UIntOS GetMessageCount() const;
		Optional<Net::OpenAIMessage> GetMessage(UIntOS index) const;
		UIntOS GetAttachmentCount() const;
		Optional<Text::String> GetAttachment(UIntOS index) const;
		void AddAttachment(NN<Text::String> attachment);
		Bool RemoveAttachment(UIntOS index);
		void SetMapLayer(Text::CStringNN name, Text::CStringNN type, Text::CStringNN url, Text::CString cql);
		Bool RemoveMapLayer(Text::CStringNN name);
		void ClearMapLayers();
		Bool AppendMapLayers(NN<Text::JSONBuilder> json) const;
		// The returned string is owned by the session and changes with each tool invocation.
		Optional<Text::String> GetDataText() const;
		void SetDataText(Text::CStringNN text);
		// Takes ownership; flush only after all tool results in the current round.
		void QueueFileMessage(NN<Net::OpenAIMessage> message);
		void FlushFileMessages();
	};
}
#endif
