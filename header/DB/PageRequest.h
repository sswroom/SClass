#ifndef _SM_DB_PAGEREQUEST
#define _SM_DB_PAGEREQUEST
#include "Data/ArrayListNative.hpp"
#include "Data/ArrayListStringNN.h"

namespace DB
{
	class PageRequest
	{
	private:
		UIntOS pageNum;
		UIntOS pageSize;
		Optional<Data::ArrayListStringNN> sortList;
		Optional<Data::ArrayListNative<Bool>> sortDescList;
	public:
		PageRequest(UIntOS pageNum, UIntOS pageSize);
		~PageRequest();

		UIntOS GetPageNum();
		UIntOS GetPageSize();

		void Sort(Text::CStringNZ colName, Bool descending);
		UIntOS GetSortingCount();
		Optional<Text::String> GetSortColumn(UIntOS index);
		Bool IsSortDesc(UIntOS index);
	};
}
#endif
