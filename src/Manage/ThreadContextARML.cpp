#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/MyString.h"
#include "Manage/DasmARM.h"
#include "Manage/ThreadContextARM.h"
#include <sys/ucontext.h>

Manage::ThreadContextARM::ThreadContextARM(UIntOS procId, UIntOS threadId, void *context)
{
	this->procId = procId;
	this->threadId = threadId;
	this->context = MemAlloc(ucontext_t, 1);
	MemCopyNO(this->context, context, sizeof(ucontext_t));
}

Manage::ThreadContextARM::~ThreadContextARM()
{
	MemFree(this->context);
}

UIntOS Manage::ThreadContextARM::GetRegisterCnt() const
{
	UIntOS cnt = 17;
	return cnt;
}

UnsafeArrayOpt<UTF8Char> Manage::ThreadContextARM::GetRegister(UIntOS index, UnsafeArray<UTF8Char> buff, UnsafeArray<UInt8> regVal, OutParam<UInt32> regBitCount) const
{
	switch (index)
	{
	case 0:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_r0;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("R0"));
	case 1:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_r1;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("R1"));
	case 2:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_r2;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("R2"));
	case 3:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_r3;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("R3"));
	case 4:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_r4;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("R4"));
	case 5:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_r5;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("R5"));
	case 6:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_r6;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("R6"));
	case 7:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_r7;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("R7"));
	case 8:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_r8;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("R8"));
	case 9:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_r9;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("R9"));
	case 10:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_r10;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("R10"));
	case 11:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_fp;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("FP (R11)"));
	case 12:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_ip;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("IP (R12)"));
	case 13:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_sp;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("Sp"));
	case 14:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_lr;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("Lr"));
	case 15:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_pc;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("Pc"));
	case 16:
		UnsafeArray<UInt32>::ConvertFrom(regVal)[0] = ((ucontext_t*)this->context)->uc_mcontext.arm_cpsr;
		regBitCount.Set(32);
		return Text::StrConcatC(buff, UTF8STRC("Cpsr"));
	default:
		return nullptr;
	}
}

void Manage::ThreadContextARM::ToString(NN<Text::StringBuilderUTF8> sb) const
{
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr;
	UInt8 regBuff[16];
	UInt32 bitCnt;
	UIntOS i = 0;
	UIntOS j = this->GetRegisterCnt();
	UIntOS k;

	while (i < j)
	{
		if (this->GetRegister(i, sbuff, regBuff, bitCnt).SetTo(sptr))
		{
			sptr = Text::StrConcatC(sptr, UTF8STRC(" = "));
			k = bitCnt >> 3;
			while (k-- > 0)
			{
				sptr = Text::StrHexByte(sptr, regBuff[k]);
			}
			sptr = Text::StrConcatC(sptr, UTF8STRC("\r\n"));
			sb->AppendP(sbuff, sptr);
		}

		i++;
	}
}

Manage::ThreadContext::ContextType Manage::ThreadContextARM::GetType() const
{
	return Manage::ThreadContext::ContextType::ARM;
}

UIntOS Manage::ThreadContextARM::GetThreadId() const
{
	return this->threadId;
}

UIntOS Manage::ThreadContextARM::GetProcessId() const
{
	return this->procId;
}

UIntOS Manage::ThreadContextARM::GetInstAddr() const
{
	return (UIntOS)((ucontext_t*)this->context)->uc_mcontext.arm_pc;
}

UIntOS Manage::ThreadContextARM::GetStackAddr() const
{
	return (UIntOS)((ucontext_t*)this->context)->uc_mcontext.arm_sp;
}

UIntOS Manage::ThreadContextARM::GetFrameAddr() const
{
	return (UIntOS)((ucontext_t*)this->context)->uc_mcontext.arm_lr;
}

void Manage::ThreadContextARM::SetInstAddr(UIntOS instAddr)
{
	((ucontext_t*)this->context)->uc_mcontext.arm_pc = instAddr;
}

void Manage::ThreadContextARM::SetStackAddr(UIntOS stackAddr)
{
	((ucontext_t*)this->context)->uc_mcontext.arm_sp = stackAddr;
}

void Manage::ThreadContextARM::SetFrameAddr(UIntOS frameAddr)
{
	((ucontext_t*)this->context)->uc_mcontext.arm_lr = frameAddr;
}

NN<Manage::ThreadContext> Manage::ThreadContextARM::Clone() const
{
	NN<Manage::ThreadContextARM> cont;
	NEW_CLASSNN(cont, Manage::ThreadContextARM(this->procId, this->threadId, this->context));
	return cont;
}

Bool Manage::ThreadContextARM::GetRegs(NN<Manage::Dasm::Dasm_Regs> regs) const
{
	NN<Manage::DasmARM::Registers> r = NN<Manage::DasmARM::Registers>::ConvertFrom(regs);
	r->R0 = ((ucontext_t*)this->context)->uc_mcontext.arm_r0;
	r->R1 = ((ucontext_t*)this->context)->uc_mcontext.arm_r1;
	r->R2 = ((ucontext_t*)this->context)->uc_mcontext.arm_r2;
	r->R3 = ((ucontext_t*)this->context)->uc_mcontext.arm_r3;
	r->R4 = ((ucontext_t*)this->context)->uc_mcontext.arm_r4;
	r->R5 = ((ucontext_t*)this->context)->uc_mcontext.arm_r5;
	r->R6 = ((ucontext_t*)this->context)->uc_mcontext.arm_r6;
	r->R7 = ((ucontext_t*)this->context)->uc_mcontext.arm_r7;
	r->R8 = ((ucontext_t*)this->context)->uc_mcontext.arm_r8;
	r->R9 = ((ucontext_t*)this->context)->uc_mcontext.arm_r9;
	r->R10 = ((ucontext_t*)this->context)->uc_mcontext.arm_r10;
	r->FP = ((ucontext_t*)this->context)->uc_mcontext.arm_fp;
	r->IP = ((ucontext_t*)this->context)->uc_mcontext.arm_ip;
	r->SP = ((ucontext_t*)this->context)->uc_mcontext.arm_sp;
	r->PC = ((ucontext_t*)this->context)->uc_mcontext.arm_pc;
	r->LR = ((ucontext_t*)this->context)->uc_mcontext.arm_lr;
	r->CPSR = ((ucontext_t*)this->context)->uc_mcontext.arm_cpsr;
	return true;	
}

Optional<Manage::Dasm> Manage::ThreadContextARM::CreateDasm() const
{
	NN<Manage::DasmARM> dasm;
	NEW_CLASSNN(dasm, Manage::DasmARM());
	return dasm;
}

UInt32 Manage::ThreadContextARM::GetR0() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_r0;
}

UInt32 Manage::ThreadContextARM::GetR1() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_r1;
}

UInt32 Manage::ThreadContextARM::GetR2() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_r2;
}

UInt32 Manage::ThreadContextARM::GetR3() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_r3;
}

UInt32 Manage::ThreadContextARM::GetR4() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_r4;
}

UInt32 Manage::ThreadContextARM::GetR5() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_r5;
}

UInt32 Manage::ThreadContextARM::GetR6() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_r6;
}

UInt32 Manage::ThreadContextARM::GetR7() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_r7;
}

UInt32 Manage::ThreadContextARM::GetR8() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_r8;
}

UInt32 Manage::ThreadContextARM::GetR9() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_r9;
}

UInt32 Manage::ThreadContextARM::GetR10() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_r10;
}

UInt32 Manage::ThreadContextARM::GetFP() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_fp;
}

UInt32 Manage::ThreadContextARM::GetIP() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_ip;
}

UInt32 Manage::ThreadContextARM::GetSP() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_sp;
}

UInt32 Manage::ThreadContextARM::GetPC() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_pc;
}

UInt32 Manage::ThreadContextARM::GetLR() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_lr;
}

UInt32 Manage::ThreadContextARM::GetCPSR() const
{
	return ((ucontext_t*)this->context)->uc_mcontext.arm_cpsr;
}

void *Manage::ThreadContextARM::GetContext() const
{
	return this->context;
}

