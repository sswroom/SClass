#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/Core.h"
#include "Crypto/Hash/CRC32RC.h"
#include "Data/ArrayListObj.hpp"
#include "IO/FileStream.h"
#include "IO/LogTool.h"
#include "IO/Path.h"
#include "Manage/Process.h"
#include "Net/OSSocketFactory.h"
#include "Net/UDPServer.h"
#include "Sync/Thread.h"
#include "Text/UTF8Reader.h"

class ProcMonitorCore
{
private:
	struct ProgInfo
	{
		NN<Text::String> progName;
		Optional<Text::String> progPath;
		UIntOS procId;
		Data::Timestamp lastSent;
	};

	IO::LogTool myLog;
	Data::ArrayListNN<ProgInfo> progList;
	Net::OSSocketFactory sockf;
	Net::UDPServer udp;
	Crypto::Hash::CRC32RC crc;

	void NotifyServer(NN<ProgInfo> prog, UInt8 type)
	{
		UInt8 buff[256];
		Text::CStringNN host = CSTR("sswroom.no-ip.org");
		Net::SocketUtil::AddressInfo addr;
		UnsafeArray<UTF8Char> sptr;

		Data::Timestamp currTime = Data::Timestamp::UtcNow();
		if (currTime.DiffSec(prog->lastSent) >= 60 && this->sockf.DNSResolveIP(host, addr))
		{
			buff[0] = 'S';
			buff[1] = 'm';
			buff[2] = 'P';
			buff[3] = 'M';
			WriteLInt64(&buff[4], currTime.ToUnixTimestamp());
			WriteLUInt32(&buff[12], currTime.inst.nanosec);
			buff[16] = type;
			WriteLUInt32(&buff[17], (UInt32)prog->procId);
			sptr = prog->progName->ConcatTo(&buff[21]);
			crc.Clear();
			crc.Calc(host.v, 7);
			crc.Calc(buff, (UIntOS)(sptr - buff));
			WriteMUInt32(&sptr[0], crc.GetValueU32());
			this->udp.SendTo(addr, 5080, buff, (UIntOS)(sptr - buff + 4));
		}
		prog->lastSent = currTime;
	}

	Bool SearchProcId(NN<ProgInfo> prog)
	{
		NN<Text::String> progPath;
		if (!prog->progPath.SetTo(progPath))
			return false;

		UTF8Char sbuff[512];
		UIntOS i;
		Bool ret = false;
		Manage::Process::ProcessInfo info;
		i = Text::StrLastIndexOfCharC(progPath->v, progPath->leng, IO::Path::PATH_SEPERATOR);
		NN<Manage::Process::FindProcSess> sess;
		if (Manage::Process::FindProcess(progPath->ToCString().Substring(i + 1)).SetTo(sess))
		{
			Text::StringBuilderUTF8 sb;
			while (Manage::Process::FindProcessNext(sbuff, sess, info).NotNull())
			{
				Manage::Process proc(info.processId, false);
				sb.ClearStr();
				if (proc.GetTrueProgramPath(sb))
				{
					if (sb.Equals(progPath))
					{
						prog->procId = info.processId;
						NotifyServer(prog, 1);
						Text::StringBuilderUTF8 sb;
						ret = true;
						sb.AppendC(UTF8STRC("Prog "));
						sb.Append(prog->progName);
						sb.AppendC(UTF8STRC(": Updated procId as "));
						sb.AppendUIntOS(prog->procId);
						this->myLog.LogMessage(sb.ToCString(), IO::LogHandler::LogLevel::Command);
						break;
					}
				}
			}
			Manage::Process::FindProcessClose(sess);
		}
		return ret;
	}

	void AddProg(UnsafeArray<const UTF8Char> progName, UIntOS progNameLen, UnsafeArrayOpt<const UTF8Char> progPath, UIntOS progPathLen)
	{
		UTF8Char sbuff[512];
		UnsafeArray<UTF8Char> sptr;
		NN<ProgInfo> prog;
		prog = MemAllocNN(ProgInfo);
		prog->progName = Text::String::New(progName, progNameLen);
		prog->procId = 0;
		prog->lastSent = nullptr;
		UnsafeArray<const UTF8Char> nns;
		if (progPath.SetTo(nns))
		{
			sptr = IO::Path::GetProcessFileName(sbuff).Or(sbuff);
			sptr = IO::Path::AppendPath(sbuff, sptr, Text::CStringNN(nns, progPathLen));
			prog->progPath = Text::String::NewP(sbuff, sptr);
		}
		else
		{
			prog->progPath = nullptr;
		}
		this->progList.Add(prog);

		if (progPath.SetTo(nns))
		{
			this->SearchProcId(prog);
		}
	}

	void LoadProgList()
	{
		UTF8Char sbuff[512];
		UnsafeArray<UTF8Char> sptr;
		Text::PString sarr[2];
		Text::StringBuilderUTF8 sb;

		IO::Path::GetProcessFileName(sbuff);
		sptr = IO::Path::ReplaceExt(sbuff, UTF8STRC("prg"));
		IO::FileStream fs(CSTRZP(sbuff, sptr), IO::FileMode::ReadOnly, IO::FileShare::DenyAll, IO::FileStream::BufferType::Normal);
		if (!fs.IsError())
		{
			Text::UTF8Reader reader(fs);
			while (true)
			{
				sb.ClearStr();
				if (!reader.ReadLine(sb, 4096))
					break;
				if (Text::StrSplitP(sarr, 2, sb, ',') == 2)
				{
					if (sarr[1].leng > 0)
					{
						AddProg(sarr[0].v, sarr[0].leng, UnsafeArray<const UTF8Char>(sarr[1].v), sarr[1].leng);
					}
					else
					{
						AddProg(sarr[0].v, sarr[0].leng, UnsafeArray<const UTF8Char>(sarr[1].v), sarr[1].leng);
					}
				}
			}
		}
	}

	static void __stdcall OnTimerTick(AnyType userObj)
	{
		NN<ProcMonitorCore> me = userObj.GetNN<ProcMonitorCore>();
		NN<Text::String> progPath;
		UIntOS i;
		NN<ProgInfo> prog;
		i = me->progList.GetCount();
		while (i-- > 0)
		{
			prog = me->progList.GetItemNoCheck(i);
			if (prog->progPath.SetTo(progPath))
			{
				if (prog->procId != 0)
				{
					Manage::Process proc(prog->procId, false);
					if (!proc.IsRunning())
					{
						prog->procId = 0;
						Text::StringBuilderUTF8 sb;
						sb.AppendC(UTF8STRC("Prog "));
						sb.Append(prog->progName);
						sb.AppendC(UTF8STRC(" stopped"));
						me->myLog.LogMessage(sb.ToCString(), IO::LogHandler::LogLevel::Command);
					}
				}
				if (prog->procId == 0)
				{
					if (!me->SearchProcId(prog))
					{
						Manage::Process proc(UnsafeArray<const UTF8Char>(progPath->v));
						if (proc.IsRunning())
						{
							prog->procId = proc.GetProcId();
							me->NotifyServer(prog, 0);
							Text::StringBuilderUTF8 sb;
							sb.AppendC(UTF8STRC("Prog "));
							sb.Append(prog->progName);
							sb.AppendC(UTF8STRC(" restarted, procId = "));
							sb.AppendUIntOS(prog->procId);
							me->myLog.LogMessage(sb.ToCString(), IO::LogHandler::LogLevel::Command);
						}
					}
				}
			}
		}
	}

	static void __stdcall CheckThread(NN<Sync::Thread> thread)
	{
		while (!thread->IsStopping())
		{
			OnTimerTick(thread->GetUserObj());
			thread->Wait(30000);
		}
	}

	static void __stdcall OnUDPPacket(NN<const Net::SocketUtil::AddressInfo> addr, UInt16 port, Data::ByteArrayR data, AnyType userData)
	{

	}

public:
	ProcMonitorCore() : sockf(false), udp(sockf, nullptr, 0, nullptr, OnUDPPacket, this, myLog, CSTR(""), 1, true)
	{
		Text::StringBuilderUTF8 sb;
		sb.AppendC(UTF8STRC("Log"));
		sb.AppendChar(IO::Path::PATH_SEPERATOR, 1);
		sb.AppendC(UTF8STRC("ProgLog"));
		this->myLog.AddFileLog(sb.ToCString(), IO::LogHandler::LogType::PerDay, IO::LogHandler::LogGroup::PerMonth, IO::LogHandler::LogLevel::Raw, "yyyy-MM-dd HH:mm:ss.fff", false);
		this->LoadProgList();
	}

	~ProcMonitorCore()
	{
		NN<ProgInfo> prog;
		UIntOS i = this->progList.GetCount();
		while (i-- > 0)
		{
			prog = this->progList.GetItemNoCheck(i);
			OPTSTR_DEL(prog->progPath);
			prog->progName->Release();
			MemFreeNN(prog);
		}
	}

	void Run(NN<Core::ProgControl> progCtrl)
	{
		if (this->progList.GetCount() > 0)
		{
			Sync::Thread chkThread(CheckThread, this, CSTR("CheckThread"));
			chkThread.Start();

			progCtrl->WaitForExit(progCtrl);

			chkThread.Stop();
		}
	}
};

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	ProcMonitorCore core;
	core.Run(progCtrl);
	return 0;
}
