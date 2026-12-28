#ifndef _SM_TEXT_ENUMFINDER
#define _SM_TEXT_ENUMFINDER
#include "Text/MyString.h"

namespace Text
{
	template<class T> class EnumFinder
	{
	private:
		Text::CStringNZ searchStr;
		T val;
		Bool found;
	public:
		EnumFinder(Text::CStringNZ searchStr, T defVal)
		{
			this->searchStr = searchStr;
			this->val = defVal;
			this->found = false;
		}

		~EnumFinder()
		{

		}

		void Entry(Text::CStringNZ enumName, T e)
		{
			if (!this->found)
			{
				if (this->searchStr.Equals(enumName))
				{
					this->val = e;
					this->found = true;
				}
			}
		}

		T GetResult()
		{
			return this->val;
		}
	};
}
#endif
