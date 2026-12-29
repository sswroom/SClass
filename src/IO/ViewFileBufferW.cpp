#include "Stdafx.h"
#include "MyMemory.h"
#include "IO/ViewFileBuffer.h"
#include "Text/MyString.h"
#include "Text/MyStringW.h"
#include <windows.h>

IO::ViewFileBuffer::ViewFileBuffer(Text::CStringZ fileName)
{
	SECURITY_ATTRIBUTES secAttr;
	secAttr.nLength = sizeof(secAttr);
	secAttr.lpSecurityDescriptor = 0;
	secAttr.bInheritHandle = TRUE;

	this->filePtr = nullptr;
	WChar wbuff[512];
	Text::StrUTF8_WCharC(wbuff, fileName.v, fileName.leng, 0);

	fileHandle = CreateFileW(wbuff, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &secAttr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL | FILE_FLAG_RANDOM_ACCESS, 0);
	if (fileHandle == 0)
	{
		return;
	}
	mapHandle = CreateFileMapping((HANDLE)fileHandle, 0, PAGE_READONLY, 0, 0, 0);
	if (mapHandle == 0)
	{
		return;
	}
}

IO::ViewFileBuffer::~ViewFileBuffer()
{
	if (fileHandle)
	{
		if (mapHandle)
		{
			FreePointer();
			CloseHandle((HANDLE)mapHandle);
		}
		CloseHandle((HANDLE)fileHandle);
	}
}

UnsafeArrayOpt<UInt8> IO::ViewFileBuffer::GetPointer()
{
	if (fileHandle == 0 || mapHandle == 0)
	{
		return nullptr;
	}
	if (this->filePtr.IsNull())
	{
		this->filePtr = (UInt8*)MapViewOfFile((HANDLE)mapHandle, FILE_MAP_READ, 0, 0, 0);
	}
	return this->filePtr;
}

UInt64 IO::ViewFileBuffer::GetLength()
{
	LARGE_INTEGER li;
	if (GetFileSizeEx(this->fileHandle, &li))
	{
		return (UInt64)li.QuadPart;
	}
	else
	{
		return 0;
	}
}

void IO::ViewFileBuffer::FreePointer()
{
	UnsafeArray<UInt8> filePtr;
	if (this->filePtr.SetTo(filePtr))
	{
		UnmapViewOfFile(this->filePtr.Ptr());
		this->filePtr = nullptr;
	}
}

