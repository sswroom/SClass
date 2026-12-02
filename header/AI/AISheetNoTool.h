#ifndef _SM_AI_AISHEETNOTOOL
#define _SM_AI_AISHEETNOTOOL
#include "AI/AITool.h"
#include "Data/ArrayListNN.hpp"
#include "Map/MapDrawLayer.h"

namespace AI
{
	class AISheetNoTool : public AITool
	{
	private:
		struct Sheet
		{
			NN<Text::String> name;
			NN<Math::Geometry::Vector2D> geometry;
			Math::RectAreaDbl bounds;
			UInt32 key;
		};

		Data::ArrayListNN<Sheet> sheets;
		UInt32 srid;
		UIntOS maxToolSize;
		UIntOS excludedSheets;
		Bool valid;
		Bool foundLayer;

		static Bool ParseSheetNo(Text::CStringNN name, UInt32 maxNumber, OutParam<UInt32> key);
		Bool LoadLayer(NN<Map::MapDrawLayer> layer);
	public:
		// Takes a snapshot of the first layer with a SHEETNO column in a collection.
		// The supplied layer may be released after construction.
		AISheetNoTool(NN<Map::MapDrawLayer> layer);
		virtual ~AISheetNoTool();
		virtual Text::CStringNN GetName() const;
		virtual void GetDescription(NN<Text::StringBuilderUTF8> sb) const;
		virtual void GetParameters(NN<Net::OpenAIToolParameters> parameters) const;
		virtual void SetMaxToolSize(UIntOS maxToolSize);
		virtual Bool Invoke(NN<Data::VariObject> input, NN<AISession> session);
		Bool IsValid() const;
	};
}
#endif
