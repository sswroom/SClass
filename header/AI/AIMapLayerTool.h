#ifndef _SM_AI_AIMAPLAYERTOOL
#define _SM_AI_AIMAPLAYERTOOL
#include "AI/AITool.h"
#include "Data/ArrayListNN.hpp"
#include "Map/MapDrawLayer.h"
#include "Media/DrawEngine.h"
#include "Sync/Mutex.h"

namespace AI
{
	class AIMapLayerTool : public AITool
	{
	private:
		NN<Media::DrawEngine> engine;
		Data::ArrayListNN<Map::MapDrawLayer> layers;
		Optional<Text::String> path;
		UIntOS maxToolSize;
		Sync::Mutex mut;

	public:
		// The engine and layers are borrowed and must outlive the tool.
		AIMapLayerTool(NN<Media::DrawEngine> engine);
		virtual ~AIMapLayerTool();
		// Configure layers before the tool is used.
		void AddLayer(NN<Map::MapDrawLayer> layer);
		virtual Text::CStringNN GetName() const;
		virtual void GetDescription(NN<Text::StringBuilderUTF8> sb) const;
		virtual void GetParameters(NN<Net::OpenAIToolParameters> parameters) const;
		virtual void SetMaxToolSize(UIntOS maxToolSize);
		virtual void SetAttachmentPath(Text::CString path);
		virtual Bool Invoke(Text::CStringNN sessionId, NN<Data::VariObject> input, NN<AISession> session);
	};
}
#endif
