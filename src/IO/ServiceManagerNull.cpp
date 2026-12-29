#include "Stdafx.h"
#include "IO/FileStream.h"
#include "IO/Path.h"
#include "IO/ServiceManager.h"
#include "Manage/Process.h"

IntOS IO::ServiceManager::ServiceComparator::Compare(NN<ServiceItem> a, NN<ServiceItem> b) const
{
	return a->name->CompareTo(b->name);
}

IO::ServiceManager::ServiceManager()
{
}

IO::ServiceManager::~ServiceManager()
{

}

Bool IO::ServiceManager::ServiceCreate(Text::CStringZ svcName, Text::CString svcDesc, Text::CStringZ cmdLine, IO::ServiceInfo::ServiceState stype)
{
	return false;
}

Bool IO::ServiceManager::ServiceDelete(Text::CStringZ svcName)
{
	return false;
}

Bool IO::ServiceManager::ServiceSetDesc(Text::CStringZ svcName, Text::CStringZ svcDesc)
{
	return false;
}

Bool IO::ServiceManager::ServiceStart(Text::CStringZ svcName)
{
	return false;
}

Bool IO::ServiceManager::ServiceStop(Text::CStringZ svcName)
{
	return false;
}

Bool IO::ServiceManager::ServiceEnable(Text::CStringZ svcName)
{
	return false;
}

Bool IO::ServiceManager::ServiceDisable(Text::CStringZ svcName)
{
	return false;
}

Bool IO::ServiceManager::ServiceGetDetail(Text::CStringZ svcName, NN<ServiceDetail> svcDetail)
{
	return false;
}

UIntOS IO::ServiceManager::QueryServiceList(NN<Data::ArrayListNN<ServiceItem>> svcList)
{
	return 0;
}

void IO::ServiceManager::FreeServiceList(NN<Data::ArrayListNN<ServiceItem>> svcList)
{
}
