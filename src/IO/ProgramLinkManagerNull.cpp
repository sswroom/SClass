#include "Stdafx.h"
#include "IO/ProgramLinkManager.h"

UIntOS IO::ProgramLinkManager::GetLinkNamesDir(NN<Data::ArrayListStringNN> nameList, UnsafeArray<UTF8Char> linkPath, UnsafeArray<UTF8Char> linkPathEnd, UnsafeArray<UTF8Char> filePath, UnsafeArray<UTF8Char> filePathEnd)
{
	return 0;
}

IO::ProgramLinkManager::ProgramLinkManager()
{
}

IO::ProgramLinkManager::~ProgramLinkManager()
{
}

UIntOS IO::ProgramLinkManager::GetLinkNames(NN<Data::ArrayListStringNN> nameList, Bool allUser, Bool thisUser)
{
	return 0;
}

Bool IO::ProgramLinkManager::GetLinkDetail(Text::CStringZ linkName, NN<IO::ProgramLink> link)
{
	return false;
}

Bool IO::ProgramLinkManager::CreateLink(Bool thisUser, Text::CStringNZ shortName, Text::CStringNZ linkName, Text::CString comment, Text::CString categories, Text::CStringZ cmdLine)
{
	return false;
}

Bool IO::ProgramLinkManager::DeleteLink(Text::CStringZ linkName)
{
	return false;
}
