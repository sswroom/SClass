#ifndef _SM_TEXT_RIMEDICTIMPORTER
#define _SM_TEXT_RIMEDICTIMPORTER
#include "Data/ByteArray.h"
#include "Text/CangjieData.h"

namespace Text
{
	class RIMEDictImporter
	{
	public:
		// Within the dictionary, non-X codes take priority; ties use the last entry.
		// Imported codes overwrite existing data. Unsupported entries are counted.
		static Bool MergeCangjie(NN<Text::CangjieData> data, Data::ByteArrayR buff, OutParam<UIntOS> imported, OutParam<UIntOS> skipped);
	};
}
#endif
