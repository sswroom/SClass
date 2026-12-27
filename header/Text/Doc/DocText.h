#ifndef _SM_TEXT_DOC_DOCTEXT
#define _SM_TEXT_DOC_DOCTEXT
#include "Text/Doc/DocItem.h"

namespace Text
{
	namespace Doc
	{
		class DocText : public DocItem
		{
		private:
			NN<Text::String> text;
		public:
			DocText(Text::CStringNZ text);
			virtual ~DocText();

			virtual DocItemType GetItemType();

			virtual UIntOS Add(NN<DocItem> item);

			NN<Text::String> GetText();
		};
	}
}
#endif
