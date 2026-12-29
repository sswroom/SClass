#ifndef _SM_MEDIA_PDFPARAMETER
#define _SM_MEDIA_PDFPARAMETER
#include "Data/ArrayListNN.hpp"
#include "Text/String.h"

namespace Media
{
	class PDFParameter
	{
	public:
		struct ParamEntry
		{
			NN<Text::String> type;
			Optional<Text::String> value;
		};
	private:
		Data::ArrayListNN<ParamEntry> entries;
	public:
		PDFParameter();
		~PDFParameter();

		NN<ParamEntry> AddEntry(Text::CStringNZ type, Text::CString value);
		Optional<Text::String> GetEntryValue(Text::CStringNZ type) const;
		Optional<Text::String> GetEntryType(UIntOS index) const;
		Optional<Text::String> GetEntryValue(UIntOS index) const;
		Bool ContainsEntry(Text::CStringNZ type) const;
		Optional<ParamEntry> GetEntry(Text::CStringNZ type) const;
		UIntOS GetEntryIndex(Text::CStringNZ type) const;
		UIntOS GetCount() const;
		NN<ParamEntry> GetItemNoCheck(UIntOS index) const;
		Optional<ParamEntry> GetItem(UIntOS index) const;

		static Optional<PDFParameter> Parse(Text::CStringNZ parameter);
		static Bool ParseDecodeParams(NN<Text::String> value, Optional<PDFParameter> &params);
	};
}
#endif
