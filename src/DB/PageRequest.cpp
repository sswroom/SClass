#include "Stdafx.h"
#include "MyMemory.h"
#include "DB/PageRequest.h"
#include "Text/MyString.h"

DB::PageRequest::PageRequest(UIntOS pageNum, UIntOS pageSize)
{
	this->pageNum = pageNum;
	this->pageSize = pageSize;
	this->sortDescList = nullptr;
	this->sortList = nullptr;
}

DB::PageRequest::~PageRequest()
{
	NN<Data::ArrayListStringNN> sortList;
	NN<Data::ArrayListNative<Bool>> sortDescList;
	if (this->sortList.SetTo(sortList) && this->sortDescList.SetTo(sortDescList))
	{
		sortList->FreeAll();
		this->sortList.Delete();
		this->sortDescList.Delete();
	}
}

UIntOS DB::PageRequest::GetPageNum()
{
	return this->pageNum;
}

UIntOS DB::PageRequest::GetPageSize()
{
	return this->pageSize;
}

void DB::PageRequest::Sort(Text::CStringNZ colName, Bool descending)
{
	NN<Data::ArrayListStringNN> sortList;
	NN<Data::ArrayListNative<Bool>> sortDescList;
	if (!this->sortList.SetTo(sortList) || !this->sortDescList.SetTo(sortDescList))
	{
		NEW_CLASSNN(sortList, Data::ArrayListStringNN());
		NEW_CLASSNN(sortDescList, Data::ArrayListNative<Bool>());
		this->sortList = sortList;
		this->sortDescList = sortDescList;
	}
	sortList->Add(Text::String::New(colName));
	sortDescList->Add(descending);
}

UIntOS DB::PageRequest::GetSortingCount()
{
	NN<Data::ArrayListStringNN> sortList;
	if (!this->sortList.SetTo(sortList))
	{
		return 0;
	}
	return sortList->GetCount();
}

Optional<Text::String> DB::PageRequest::GetSortColumn(UIntOS index)
{
	NN<Data::ArrayListStringNN> sortList;
	if (!this->sortList.SetTo(sortList))
	{
		return nullptr;
	}
	return sortList->GetItem(index);
}

Bool DB::PageRequest::IsSortDesc(UIntOS index)
{
	NN<Data::ArrayListNative<Bool>> sortDescList;
	if (!this->sortDescList.SetTo(sortDescList))
	{
		return false;
	}
	return sortDescList->GetItem(index);
}
