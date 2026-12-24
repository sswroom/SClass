#include "Stdafx.h"
#include "MyMemory.h"
#include "IO/FileStream.h"
#include "IO/Library.h"
#include "Manage/CPUDB.h"
#include "Manage/CPUInfoDetail.h"
#include "Text/StringBuilderUTF8.h"
#include "Text/UTF8Reader.h"

#if defined(WIN32) || defined(_WIN64)
typedef void (__stdcall *NoRetFunc)();
typedef UInt32 (__stdcall *UInt32RetFunc)();
typedef void (__stdcall *RdmsrFunc)(UInt32 ecx, UInt32 *eax, UInt32 *edx);

struct Manage::CPUInfo::ClassData
{
	IO::Library *winRing0;
	NoRetFunc InitializeOls;
	UInt32RetFunc GetDllStatus;
	RdmsrFunc Rdmsr;
	NoRetFunc DeinitializeOls;
};
#else
struct Manage::CPUInfo::ClassData
{
	UnsafeArray<const UTF8Char> cpuName;
};
#if defined(__FreeBSD__) || defined(__APPLE__)
#include <sys/types.h>
#include <sys/sysctl.h>
#elif defined(__sun__)
#include <sys/types.h>
#include <sys/processor.h>
#endif
#endif

Manage::CPUInfoDetail::CPUInfoDetail()
{
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	this->cpuModel = nullptr;
	if (this->GetCPUName(sbuff).SetTo(sptr))
	{
		this->cpuModel = Manage::CPUDB::X86CPUNameToModel(CSTRZP(sbuff, sptr));
	}
	if (this->cpuModel.v.IsNull())
	{
		NN<Manage::CPUDB::CPUSpecX86> cpuSpec;
		if (Manage::CPUDB::GetCPUSpecX86(this->brand, this->familyId, this->model, this->steppingId).SetTo(cpuSpec))
		{
			this->cpuModel = {cpuSpec->partNum, cpuSpec->partNumLen};
		}
	}
}


Manage::CPUInfoDetail::~CPUInfoDetail()
{
}

Text::CString Manage::CPUInfoDetail::GetCPUModel()
{
	return this->cpuModel;
}

Int32 Manage::CPUInfoDetail::GetTCC()
{
	NN<Manage::CPUDB::CPUSpecX86> cpu;
	if (Manage::CPUDB::GetCPUSpecX86(this->brand, this->familyId, this->model, this->steppingId).SetTo(cpu))
	{
		return cpu->tcc;
	}
	else
	{
		return 0;
	}
}

#if defined(WIN32) || defined(_WIN64)
Bool Manage::CPUInfoDetail::GetCPUTemp(UIntOS index, OutParam<Double> temp)
{
	NN<ClassData> info = this->clsData;
	if (info->winRing0 == 0)
		return false;

	if (this->brand == Manage::CPUVendor::CB_INTEL && this->SupportIntelDTS())
	{
		if (index == 0)
		{
			UInt32 eax;
			UInt32 edx;
			Double tcc = this->GetTCC();
			if (tcc == 0)
			{
				eax = 0;
				info->Rdmsr(0x1a2, &eax, &edx);
				tcc = (eax >> 16) & 0xff;
			}
			eax = 0;
			info->Rdmsr(0x19c, &eax, &edx);
			if (eax == 0)
			{
				return false;
			}
			else
			{
				Int32 t = (eax & 0x7f0000) >> 16;
				temp.Set(tcc - t);
				return true;
			}
		}
		return false;
	}
	return false;
}
#else

Bool Manage::CPUInfoDetail::GetCPUTemp(UIntOS index, OutParam<Double> temp)
{
//	InfoData *info = (InfoData*)this->clsData;
	Text::CStringNN path;
	switch (index)
	{
	case 0:
		path = CSTR("/sys/class/hwmon/hwmon0/temp1_input");
		break;
	case 1:
		path = CSTR("/sys/class/hwmon/hwmon1/temp2_input");
		break;
	default:
		path = CSTR("");
		break;
	}
	if (path.leng == 0)
		return false;
	Bool succ = false;
	Int32 val;
	IO::FileStream fs(path, IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
	if (!fs.IsError())
	{
		Text::StringBuilderUTF8 sb;
		Text::UTF8Reader reader(fs);
		if (reader.ReadLine(sb, 512))
		{
			if (sb.ToInt32(val))
			{
				succ = true;
				temp.Set(val * 0.001);
			}
		}
	}
	return succ;
}
#endif