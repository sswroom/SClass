#ifndef _SM_TEXT_BUILDER_MDTABLEBUILDER
#define _SM_TEXT_BUILDER_MDTABLEBUILDER
#include "Data/DataArray.hpp"
#include "Text/StringBuilderUTF8.h"

namespace Text
{
	namespace Builder
	{
		class MDTableBuilder
		{
		private:
			NN<Text::StringBuilderUTF8> sb;

			static void AppendCell(NN<Text::StringBuilderUTF8> sb, Text::CStringNN value);
		public:
			MDTableBuilder(NN<Text::StringBuilderUTF8> sb);

			// Append one header, then rows with the same number of columns.
			void AppendHeader(Data::DataArray<Text::CStringNN> columns);
			void AppendRow(Data::DataArray<Text::CStringNN> columns);
		};
	}
}
#endif
