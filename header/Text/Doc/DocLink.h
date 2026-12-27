#ifndef _SM_TEXT_DOC_DOCLINK
#define _SM_TEXT_DOC_DOCLINK
#include "Text/Doc/DocItem.h"

namespace Text
{
	namespace Doc
	{
		class DocLink : public DocItem
		{
		private:
			NN<Text::String> url;
		public:
			DocLink(Text::CStringNZ url);
			virtual ~DocLink();

			virtual DocItemType GetItemType();

			virtual UIntOS Add(NN<DocItem> item);

			NN<Text::String> GetLink();
		};
	}
}
#endif
