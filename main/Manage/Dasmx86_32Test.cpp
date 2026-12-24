#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/Core.h"
#include "IO/ConsoleWriter.h"
#include "Manage/DasmX86_32.h"
#include "Manage/Process.h"
#include "Manage/SymbolResolver.h"
#include "Sync/ThreadUtil.h"
#include "Text/MyString.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	NN<Manage::DasmX86_32> dasm;
	NN<Manage::Process> proc;
	NN<Manage::SymbolResolver> symbResol;
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	NN<IO::ConsoleWriter> console;

	NEW_CLASSNN(proc, Manage::Process());
	NEW_CLASSNN(symbResol, Manage::SymbolResolver(proc));
	NEW_CLASSNN(dasm, Manage::DasmX86_32());
	NEW_CLASSNN(console, IO::ConsoleWriter());

	UnsafeArray<UInt8> addr = (UInt8*)Sync::ThreadUtil::GetCurrAddr().p;
	NN<Manage::DasmX86_32::Session> sess = dasm->StartDasm(symbResol, addr, proc);
	while (true)
	{
		sptr = Text::StrHexVal32(sbuff, (UInt32)dasm->SessGetCodeOffset(sess));
		sptr = Text::StrConcatC(sptr, UTF8STRC(" "));
		if (dasm->DasmNext(sess, sptr).SetTo(sptr))
		{
			console->Write(CSTRZP(sbuff, sptr));
		}
		else
		{
			Manage::DasmX86_32::EndType et = dasm->SessGetEndType(sess);
			if (et == Manage::DasmX86_32::EndType::Jmp)
			{
				if (dasm->SessContJmp(sess))
				{
					continue;
				}
			}
			break;
		}
	}
	dasm->EndDasm(sess);

	console.Delete();
	dasm.Delete();
	symbResol.Delete();
	proc.Delete();
	return 0;
}
