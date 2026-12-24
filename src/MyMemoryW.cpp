#include "Stdafx.h"
#include "MemTool.h"
#include "MyMemory.h"
#include "Data/DateTime.h"
#include "Data/Timestamp.h"
#if !defined(_CONSOLE) && !defined(__CYGWIN__)
#include "IO/DebugWriter.h"
#else
#include "IO/ConsoleWriter.h"
#endif
#include "IO/SimpleFileWriter.h"
#include "Sync/Mutex.h"
#include "Sync/Interlocked.h"
#include "Sync/Interlocked_C.h"
#include "Text/MyString.h"
#include <windows.h>
#if (defined(_MSC_VER) || defined(__CYGWIN__) || defined(__MINGW32__)) && !defined(_WIN32_WCE)
#include <dbghelp.h>
#endif

//#define THREADSAFE

#if defined(__CYGWIN__) || defined(__MINGW32__)
#define _ReturnAddress() __builtin_return_address(0)
#elif defined(HAS_INTRIN)
#include <intrin.h>
#pragma intrinsic(_ReturnAddress)
#endif

HANDLE mcIntHandle = 0;
HANDLE mcHandle = 0;
Int32 mcMemoryCnt = 0;
Int32 mcInitCnt = 0;
Int32 mcBusy = 0;
IntOS mcBreakPt = 0;
UIntOS mcBreakSize = 0;
Sync::MutexData mcMut;
UnsafeArrayOpt<const UTF8Char> mcLogFile = nullptr;

void MemPtrChk(void *ptr)
{
	if ((IntOS)ptr == mcBreakPt)
	{
		DebugBreak();
	}
}

void MemInit()
{
	if (Sync::Interlocked::IncrementI32(mcInitCnt) == 1)
	{
		mcHandle = HeapCreate(0, 0, 0);//GetProcessHeap();
		mcIntHandle = HeapCreate(0, 0, 0);
		mcBusy = 0;
		mcBreakPt = 0;
		mcBreakSize = 0;
		Sync::Mutex_Create(&mcMut);
		MemTool_Init();
	}
}

void MemSetBreakPoint(IntOS address)
{
	mcBreakPt = address;
	mcBreakSize = 0;
}

void MemSetBreakPoint(IntOS address, UIntOS size)
{
	mcBreakPt = address;
	mcBreakSize = size;
}

void MemSetLogFile(UnsafeArrayOpt<const UTF8Char> logFile, UIntOS nameLen)
{
	UnsafeArray<const UTF8Char> s;
	if (mcLogFile.SetTo(s))
	{
		HeapFree(mcIntHandle, 0, (void*)s.Ptr());
		mcLogFile = nullptr;
	}
	UnsafeArray<const UTF8Char> s2;
	if (logFile.SetTo(s))
	{
		mcLogFile = s2 = (const UTF8Char*)HeapAlloc(mcIntHandle, 0, (nameLen + 1) * sizeof(UTF8Char));
		Text::StrConcatC(UnsafeArray<UTF8Char>::ConvertFrom(s2), s, nameLen);
	}
}

void MemLock()
{
	Sync::Mutex_Lock(&mcMut);
}

void MemUnlock()
{
	Sync::Mutex_Unlock(&mcMut);
}

#if defined(THREADSAFE)
void *MAlloc(UIntOS size)
{
	Sync::Mutex_Lock(&mcMut);
	mcMemoryCnt++;

	void *mptr = HeapAlloc(mcHandle, 0, size + 8);
	if ((IntOS)mptr == mcBreakPt && (mcBreakSize == 0 || mcBreakSize == size + 8))
	{
		DebugBreak();
	}
	Sync::Mutex_Unlock(&mcMut);
#if defined(HAS_ASM32)
#if defined(_DEBUG)
	_asm
	{
		mov ebx,mptr
		mov eax,dword ptr [ebp+4]
		mov dword ptr [ebx],eax
	}
#else
	_asm
	{
		mov ebx,mptr
		mov eax,dword ptr [esp+12]
		mov dword ptr [ebx],eax
	}
#endif
#elif defined(HAS_INTRIN)
	*(IntOS*)mptr = (IntOS)_ReturnAddress();
#else
	*(IntOS*)mptr = 0;
#endif

	return ((UInt8*)mptr) + 8;
}

void *MAllocA(UIntOS size)
{
	Sync::Mutex_Lock(&mcMut);
	mcMemoryCnt++;

	UInt8 *mptr = (UInt8*)HeapAlloc(mcHandle, 0, size + 32);
	UInt8 *sptr = mptr;
	if ((IntOS)mptr == mcBreakPt && (mcBreakSize == 0 || mcBreakSize == size))
	{
		DebugBreak();
	}
	Sync::Mutex_Unlock(&mcMut);
#if defined(HAS_ASM32)
#if defined(_DEBUG)
	_asm
	{
		mov ebx,mptr
		mov eax,dword ptr [ebp+4]
		mov dword ptr [ebx],eax
	}
#else
	_asm
	{
		mov ebx,mptr
		mov eax,dword ptr [esp+12]
		mov dword ptr [ebx],eax
	}
#endif
#elif defined(HAS_INTRIN)
	*(IntOS*)mptr = (IntOS)_ReturnAddress();
#else
	*(IntOS*)mptr = 0;
#endif

	mptr += 16;
	mptr += 16 - (15 & (IntOS)mptr);
	*(UInt8**)&mptr[-8] = sptr;
	return mptr;
}

void *MAllocA64(UIntOS size)
{
	Sync::Mutex_Lock(&mcMut);
	mcMemoryCnt++;

	UInt8 *mptr = (UInt8*)HeapAlloc(mcHandle, 0, size + 80);
	UInt8 *sptr = mptr;
	if ((IntOS)mptr == mcBreakPt && (mcBreakSize == 0 || mcBreakSize == size))
	{
		DebugBreak();
	}
	Sync::Mutex_Unlock(&mcMut);
#if defined(HAS_ASM32)
#if defined(_DEBUG)
	_asm
	{
		mov ebx,mptr
		mov eax,dword ptr [ebp+4]
		mov dword ptr [ebx],eax
	}
#else
	_asm
	{
		mov ebx,mptr
		mov eax,dword ptr [esp+12]
		mov dword ptr [ebx],eax
	}
#endif
#elif defined(HAS_INTRIN)
	*(IntOS*)mptr = (IntOS)_ReturnAddress();
#else
	*(IntOS*)mptr = 0;
#endif

	mptr += 16;
	mptr += 64 - (63 & (IntOS)mptr);
	*(UInt8**)&mptr[-8] = sptr;
	return mptr;
}

void MemFree(void *ptr)
{
	Sync::Mutex_Lock(&mcMut);
	mcMemoryCnt--;

//	_heapchk();
	HeapFree(mcHandle, 0, ((UInt8*)ptr) - 8);
	Sync::Mutex_Unlock(&mcMut);
}

void MemFreeA(void *ptr)
{
	Sync::Mutex_Lock(&mcMut);
	mcMemoryCnt--;

//	_heapchk();
	UInt8 *relPtr = *(UInt8**)&((UInt8*)ptr)[-8];
#ifdef _DEBUG
	IntOS v = ((UInt8*)ptr) - relPtr;
	if (v > 80 || v < 16)
	{
		v = 0;
	}
#if defined(HAS_INTRIN)
	*(UInt8**)&((UInt8*)ptr)[-8] = (UInt8 *)_ReturnAddress();
#else
	*(UInt8**)&((UInt8*)ptr)[-8] = 0;
#endif
#endif

	HeapFree(mcHandle, 0, relPtr);
	Sync::Mutex_Unlock(&mcMut);
}
#else
void *MAlloc(UIntOS size)
{
	Interlocked_IncrementI32(&mcMemoryCnt);

	void *mptr = HeapAlloc(mcHandle, 0, size + 8);
	if ((IntOS)mptr == mcBreakPt && (mcBreakSize == 0 || mcBreakSize == size + 8))
	{
		DebugBreak();
	}
#if defined(HAS_ASM32)
#if defined(_DEBUG)
	_asm
	{
		mov ebx,mptr
		mov eax,dword ptr [ebp+4]
		mov dword ptr [ebx],eax
	}
#else
	_asm
	{
		mov ebx,mptr
		mov eax,dword ptr [esp+12]
		mov dword ptr [ebx],eax
	}
#endif
#elif defined(HAS_INTRIN)
	*(IntOS*)mptr = (IntOS)_ReturnAddress();
#else
	*(IntOS*)mptr = 0;
#endif

	return ((UInt8*)mptr) + 8;
}

void *MAllocA(UIntOS size)
{
	Interlocked_IncrementI32(&mcMemoryCnt);

	UInt8 *mptr = (UInt8*)HeapAlloc(mcHandle, 0, size + 32);
	UInt8 *sptr = mptr;
	if ((IntOS)mptr == mcBreakPt && (mcBreakSize == 0 || mcBreakSize == size))
	{
		DebugBreak();
	}
#if defined(HAS_ASM32)
#if defined(_DEBUG)
	_asm
	{
		mov ebx,mptr
		mov eax,dword ptr [ebp+4]
		mov dword ptr [ebx],eax
	}
#else
	_asm
	{
		mov ebx,mptr
		mov eax,dword ptr [esp+12]
		mov dword ptr [ebx],eax
	}
#endif
#elif defined(HAS_INTRIN)
	*(IntOS*)mptr = (IntOS)_ReturnAddress();
#else
	*(IntOS*)mptr = 0;
#endif

	mptr += 16;
	mptr += 16 - (15 & (IntOS)mptr);
	*(UInt8**)&mptr[-8] = sptr;
	return mptr;
}

void *MAllocA64(UIntOS size)
{
	Interlocked_IncrementI32(&mcMemoryCnt);

	UInt8 *mptr = (UInt8*)HeapAlloc(mcHandle, 0, size + 80);
	UInt8 *sptr = mptr;
	if ((IntOS)mptr == mcBreakPt && (mcBreakSize == 0 || mcBreakSize == size))
	{
		DebugBreak();
	}
#if defined(HAS_ASM32)
#if defined(_DEBUG)
	_asm
	{
		mov ebx,mptr
		mov eax,dword ptr [ebp+4]
		mov dword ptr [ebx],eax
	}
#else
	_asm
	{
		mov ebx,mptr
		mov eax,dword ptr [esp+12]
		mov dword ptr [ebx],eax
	}
#endif
#elif defined(HAS_INTRIN)
	*(IntOS*)mptr = (IntOS)_ReturnAddress();
#else
	*(IntOS*)mptr = 0;
#endif

	mptr += 16;
	mptr += 64 - (63 & (IntOS)mptr);
	*(UInt8**)&mptr[-8] = sptr;
	return mptr;
}

void MemFree(void *ptr)
{
	Interlocked_DecrementI32(&mcMemoryCnt);

//	_heapchk();
	HeapFree(mcHandle, 0, ((UInt8*)ptr) - 8);
}

void MemFreeA(void *ptr)
{
	Interlocked_DecrementI32(&mcMemoryCnt);

//	_heapchk();
	UInt8 *relPtr = *(UInt8**)&((UInt8*)ptr)[-8];
#ifdef _DEBUG
	IntOS v = ((UInt8*)ptr) - relPtr;
	if (v > 80 || v < 16)
	{
		v = 0;
	}
#if defined(HAS_INTRIN)
	*(UInt8**)&((UInt8*)ptr)[-8] = (UInt8 *)_ReturnAddress();
#else
	*(UInt8**)&((UInt8*)ptr)[-8] = 0;
#endif
#endif
	HeapFree(mcHandle, 0, relPtr);
}
#endif
void MemDeinit()
{
	if (Sync::Interlocked::DecrementI32(mcInitCnt) == 0)
	{
		MemCheckError();
		Sync::Mutex_Destroy(&mcMut);
		UnsafeArray<const UTF8Char> s;
		if (mcLogFile.SetTo(s))
		{
			HeapFree(mcIntHandle, 0, (void*)s.Ptr());
			mcLogFile = nullptr;
		}
		HeapDestroy(mcHandle);
		HeapDestroy(mcIntHandle);
		mcHandle = 0;
	}
}

IO::Writer *MemOpenWriter()
{
	UnsafeArray<const UTF8Char> s;
	if (mcLogFile.SetTo(s))
	{
		return new IO::SimpleFileWriter(s, IO::FileMode::Append, IO::FileShare::DenyNone);
	}
	else
	{
#if !defined(_CONSOLE) && !defined(__CYGWIN__)
		return new IO::DebugWriter();
#else
		return new IO::ConsoleWriter();
#endif
	}
}

Int32 MemCheckError()
{
	Bool found = false;
	UTF8Char buff[256];
	UnsafeArray<UTF8Char> sptr;
	IO::Writer *console = 0;


	if (mcMemoryCnt)
	{
		Int32 cnt = mcMemoryCnt;
		if (console == 0)
			console = MemOpenWriter();
		sptr = Data::Timestamp::Now().ToString(buff, "HH:mm:ss");
		console->Write(CSTRZP(buff, sptr));
		console->Write(CSTR(" Memory leaks occurs for "));
		sptr = Text::StrInt32(buff, cnt);
		console->Write(CSTRZP(buff, sptr));
		console->Write(CSTR(" times at "));
		Data::DateTime dt;
		dt.SetCurrTimeUTC();
		sptr = dt.ToString(buff, "yyyy-MM-dd HH:mm:ss");
		console->WriteLine(CSTRZP(buff, sptr));
		found = true;
	}

#ifndef _WIN32_WCE
	if (mcHandle)
	{
		void *lastData = 0;
		PROCESS_HEAP_ENTRY ent;
		Bool first = true;
		ent.lpData = 0;
		HANDLE procHand = GetCurrentProcess();
		UInt8 tmpBuff[sizeof(SYMBOL_INFO) + 256];
		SYMBOL_INFO *symb;
		DWORD64 disp;
		Char *cptr;
		IMAGEHLP_LINE64 line;
		UInt32 displacement;
		line.SizeOfStruct = sizeof(line);
		SymInitialize(procHand, 0, TRUE);
		UIntOS i;

		symb = (SYMBOL_INFO*)tmpBuff;
		symb->SizeOfStruct = sizeof(SYMBOL_INFO);
		symb->MaxNameLen = 256;


		while (HeapWalk(mcHandle, &ent))
		{
			if (ent.wFlags & PROCESS_HEAP_ENTRY_BUSY)
			{
				if (first && ent.cbData == 6144)
				{
					first = false;
					continue;
				}
				first = false;
				if (ent.lpData == lastData)
				{
					break;
				}
				sptr = Text::StrConcatC(buff, UTF8STRC("("));
				sptr = Text::StrHexVal32(sptr, (UInt32)(UIntOS)ent.lpData);
				sptr = Text::StrConcatC(sptr, UTF8STRC(") size = "));
				sptr = Text::StrUInt32(sptr, ent.cbData - 8);
				sptr = Text::StrConcatC(sptr, UTF8STRC(": "));
				if (ent.cbData > 24)
				{
					sptr = Text::StrHexBytes(sptr, (UInt8*)ent.lpData + 8, 8, ' ');
					sptr = Text::StrConcatC(sptr, UTF8STRC(".. "));
					sptr = Text::StrHexBytes(sptr, ((UInt8*)ent.lpData) + ent.cbData - 8, 8, ' ');
				}
				else
				{
					sptr = Text::StrHexBytes(sptr, (UInt8*)ent.lpData + 8, ent.cbData - 8, ' ');
				}

				UIntOS address = *(UIntOS*)ent.lpData;
				if (address)
				{
					sptr = Text::StrConcatC(sptr, UTF8STRC(" Alloc from "));
					if (SymFromAddr(procHand, address, &disp, symb))
					{
						cptr = symb->Name;
						while ((*sptr++ = (UTF8Char)*cptr++) != 0);
						sptr--;

						if (SymGetLineFromAddr64(procHand, address, (DWORD*)&displacement, &line))
						{
							sptr = Text::StrConcatC(sptr, UTF8STRC(" "));
							cptr = line.FileName;
							i = Text::StrLastIndexOfCharCh(cptr, '\\');
							cptr = &cptr[i + 1];
							while ((*sptr++ = (UTF8Char)*cptr++) != 0);
							sptr = Text::StrConcatC(sptr - 1, UTF8STRC("("));
							sptr = Text::StrInt32(sptr, (Int32)line.LineNumber);
							sptr = Text::StrConcatC(sptr, UTF8STRC(")"));
						}

					}
					else
					{
						sptr = Text::StrConcatC(sptr, UTF8STRC("0x"));
						sptr = Text::StrHexValOS(sptr, address);
					}
				}

				if (console == 0)
					console = MemOpenWriter();
				console->WriteLine(CSTRZP(buff, sptr));
				lastData = ent.lpData;
				found = true;
			}
		}
		SymCleanup(procHand);
	}
#endif
	if (console)
	{
		delete console;
	}

	if (found)
		return 1;
	else
		return 0;
}

Int32 MemCountBlks()
{
	return mcMemoryCnt;
}

void MemIncCounter(void *ptr)
{
	Sync::Mutex_Lock(&mcMut);
	mcMemoryCnt++;
	Sync::Mutex_Unlock(&mcMut);
}

void MemDecCounter(void *ptr)
{
	Sync::Mutex_Lock(&mcMut);
	mcMemoryCnt--;
	Sync::Mutex_Unlock(&mcMut);
}
