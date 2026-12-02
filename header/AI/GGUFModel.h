#ifndef _SM_AI_GGUFMODEL
#define _SM_AI_GGUFMODEL
#include "IO/ParsedObject.h"
#include "IO/StreamData.h"
#include "Text/StringBuilderUTF8.h"

namespace AI
{
	class GGUFModel : public IO::ParsedObject
	{
	private:
		UInt32 version;
		UInt64 tensorCount;
		UInt64 metadataCount;
		UInt64 dataOffset;
		Text::StringBuilderUTF8 metadata;
		Text::StringBuilderUTF8 tensors;

		GGUFModel(NN<Text::String> sourceName);
	public:
		virtual ~GGUFModel();
		virtual IO::ParserType GetParserType() const;
		UInt32 GetVersion() const { return this->version; }
		UInt64 GetTensorCount() const { return this->tensorCount; }
		UInt64 GetMetadataCount() const { return this->metadataCount; }
		UInt64 GetDataOffset() const { return this->dataOffset; }
		Text::CStringNN GetMetadata() const { return this->metadata.ToCString(); }
		Text::CStringNN GetTensors() const { return this->tensors.ToCString(); }

		static Optional<AI::GGUFModel> Parse(NN<IO::StreamData> data);
	};
}
#endif
