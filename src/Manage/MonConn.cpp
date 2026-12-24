#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/ByteBuffer.h"
#include "Core/ByteTool_C.h"
#include "Data/DateTime.h"
#include "IO/Stream.h"
#include "IO/Path.h"
#include "IO/FileStream.h"
#include "IO/Console.h"
#include "Manage/Process.h"
#include "Manage/MonConn.h"
#include "Net/SocketFactory.h"
#include "Net/TCPClient.h"
#include "Sync/Event.h"
#include "Sync/Interlocked.h"
#include "Sync/Mutex.h"
#include "Sync/MutexUsage.h"
#include "Sync/SimpleThread.h"
#include "Sync/ThreadUtil.h"
#include "Text/Encoding.h"


#if defined(_WIN32) || defined(_WIN64)
#include <windows.h>
#endif

UIntOS Manage::MonConn::BuildPacket(UnsafeArray<UInt8> outbuff, UnsafeArray<UInt8> data, UIntOS dataSize, UInt16 cmdType, UInt16 cmdSeq)
{
	WriteNUInt16(&outbuff[0], ReadNUInt16((const UInt8*)"sM"));
	WriteLUInt16(&outbuff[2], (UInt16)(dataSize + 10));
	WriteLUInt16(&outbuff[4], cmdType);
	WriteLUInt16(&outbuff[6], cmdSeq);
	MemCopyNO(&outbuff[8], &data[0], dataSize);
	WriteLUInt16(&outbuff[dataSize + 8], CalCheck(outbuff));
	return dataSize + 10;
}

UInt16 Manage::MonConn::CalCheck(UnsafeArray<UInt8> nnpacket)
{
#ifdef HAS_ASM32
	UInt8 *packet = nnpacket.Ptr();
	_asm
	{
		mov edx,packet
		movzx ecx,word ptr [edx+2]
		mov eax,0
		sub ecx,2
mmccclop:
		mov bl,byte ptr [edx]
		add al,bl
		rcl ah,1
		inc edx
		xor ah,bl
		dec ecx
		jnz mmccclop
	}
#else
	UInt32 size = *(UInt16*)&nnpacket[2];
	UInt8 chkDigit1 = 0;
	UInt8 chkDigit2 = 0;
	UInt32 i;
	UInt32 j;
	chkDigit2 = 0;
	i = 0;
	while (i < size - 2)
	{
		j = (UInt32)chkDigit1 + nnpacket[i];
		chkDigit1 = (UInt8)(j & 255);
		chkDigit2 = (UInt8)(((UInt32)(chkDigit2 << 1) | (j >> 8)) ^ nnpacket[i]);
		i++;
	}
	return (UInt16)((((UInt32)chkDigit2) << 8) | chkDigit1);
#endif
}

UnsafeArrayOpt<UInt8> Manage::MonConn::FindPacket(UnsafeArray<UInt8> buff, UIntOS buffSize)
{
	UIntOS i = 0;
	while (i < buffSize - 4)
	{
		if (ReadNUInt16(&buff[i]) == ReadNUInt16((const UInt8*)"sM"))
		{
			UInt32 psize = ReadLUInt16(&buff[i + 2]);
			if (psize <= 3000)
			{
				if (psize > buffSize - i)
					return &buff[i];

				UInt16 chkVal = CalCheck(&buff[i]);
				if (chkVal == ReadLUInt16(&buff[i + psize - 2]))
					return &buff[i];
			}
			i++;
		}
		i++;
	}
	return nullptr;
}

Bool Manage::MonConn::IsCompletePacket(UnsafeArray<UInt8> buff, UIntOS buffSize)
{
	UInt32 packSize;
	if (buffSize < 10)
		return false;
	if (ReadNUInt16(&buff[0]) != ReadNUInt16((const UInt8*)"sM"))
		return false;
	packSize = ReadLUInt16(&buff[2]);
	if (packSize > 3000)
		return false;
	if (packSize > buffSize)
		return false;
	if (ReadLUInt16(&buff[packSize - 2]) == CalCheck(buff))
		return true;
	return false;
}

void Manage::MonConn::ParsePacket(UnsafeArray<UInt8> buff, OutParam<UInt16> cmdSize, OutParam<UInt16> cmdType, OutParam<UInt16> cmdSeq, OutParam<UnsafeArray<UInt8>> cmdData)
{
	cmdSize.Set(ReadLUInt16(&buff[2]));
	cmdType.Set(ReadLUInt16(&buff[4]));
	cmdSeq.Set(ReadLUInt16(&buff[6]));
	cmdData.Set(&buff[8]);
}

UInt32 __stdcall Manage::MonConn::ConnRThread(AnyType conn)
{
	NN<Manage::MonConn> me = conn.GetNN<Manage::MonConn>();
	UIntOS buffSize;
	NN<Net::TCPClient> cli;
	NN<Sync::Event> connREvt;
	NN<Sync::Event> connTEvt;
	me->ConnRRunning = true;
	if (me->connREvt.SetTo(connREvt) && me->connTEvt.SetTo(connTEvt))
	{
		Data::ByteBuffer dataBuff(3000);

		while (!me->ToStop || me->ConnTRunning)
		{
			if (!me->cli.SetTo(cli))
			{
				me->cliErr = true;
				me->cli = cli = me->clif->Create(CSTR("127.0.0.1"), me->port, me->timeout);
				me->cliErr = cli->IsConnectError();
				if (!me->cliErr)
					me->svrMonConn++;
				me->requesting = false;
			}

			if (me->cliErr)
			{
				me->cli.Delete();
			}

			if (me->cli.SetTo(cli))
			{
				buffSize = cli->Read(dataBuff);
				if (buffSize)
				{
					UnsafeArray<UInt8> packet = dataBuff.Arr();
					while (Manage::MonConn::FindPacket(packet, buffSize - (UIntOS)(packet - dataBuff.Arr())).SetTo(packet))
					{
						if (Manage::MonConn::IsCompletePacket(packet, buffSize - (UIntOS)(packet - dataBuff.Arr())))
						{
							UInt16 cmdSize;
							UInt16 cmdType;
							UInt16 cmdSeq;
							UnsafeArray<UInt8> data;
							Manage::MonConn::ParsePacket(packet, cmdSize, cmdType, cmdSeq, data);

							if (cmdType & 0x8000)
							{
								UnsafeArray<UInt8> lastCmd;
								if (me->cmdList.GetCount() && me->cmdList.GetItem(0).SetTo(lastCmd))
								{
									if ((cmdType & 0x7fff) == ReadLUInt16(&lastCmd[4]) && cmdSeq == ReadLUInt16(&lastCmd[6]))
									{
										me->cmdList.RemoveAt(0);
										MemFreeArr(lastCmd);
										me->requesting = false;
										connTEvt->Set();


										if (cmdType == 0x8000)
										{
											if (ReadLUInt16(&data[0]) != 0)
											{
												me->hdlr(Manage::MON_EVT_PROCESS_START_ERR, ReadLUInt16(&data[0]), me->userObj);
											}
										}
									}
								}
							}
							else
							{

							}

							packet = packet + cmdSize;
						}
						else
						{
							break;
						}
					}
				}
				else
				{
					me->cliErr = true;
				}
			}
			else
			{
				connREvt->Wait(1000);
			}
		}
		me->cli.Delete();
	}
	me->ConnRRunning = false;
	me->msgWriter->WriteLine(CSTR("MonConn RThread Stopped"));
	return 0;
}

UInt32 __stdcall Manage::MonConn::ConnTThread(AnyType conn)
{
	NN<Manage::MonConn> me = conn.GetNN<Manage::MonConn>();
	UnsafeArray<UInt8> data;
	NN<Net::TCPClient> cli;
	NN<Sync::Event> connTEvt;
	me->ConnTRunning = true;
	if (me->connTEvt.SetTo(connTEvt))
	{
		while (true)
		{
			if (me->ToStop)
			{
				if (me->cmdList.GetCount() == 0)
					break;
			}

			if (me->cli.SetTo(cli) && !me->cliErr)
			{
				Data::DateTime currTime;
				currTime.SetCurrTimeUTC();
				if (me->requesting)
				{
					if (currTime.DiffMS(me->lastReqTime) > 60000)//3000
					{
						me->requesting = false;
					}
				}
				else
				{
					if (currTime.DiffMS(me->lastKATime) > 60000)
					{
						UIntOS procId = Manage::Process::GetCurrProcId();
						me->AddCommand((UInt8*)&procId, 4, 5);
						me->lastKATime.SetCurrTimeUTC();
					}

					if (me->cmdList.GetCount() && me->cmdList.GetItem(0).SetTo(data))
					{
						me->requesting = true;
						me->lastReqTime.SetCurrTimeUTC();
						cli->Write(Data::ByteArrayR(data, ReadLUInt16(&data[2])));
					}
				}
			}
			connTEvt->Wait(500);
		}
	}
	if (me->cli.SetTo(cli))
	{
		cli->Close();
	}
	NN<Sync::Event> connREvt;
	if (me->connREvt.SetTo(connREvt))
		connREvt->Set();
	me->ConnTRunning = false;
	me->msgWriter->WriteLine(CSTR("MonConn TThread Stopped"));
	return 0;
}

void Manage::MonConn::AddCommand(UnsafeArray<UInt8> data, UIntOS dataSize, UInt16 cmdType)
{
	UnsafeArray<UInt8> buff = MemAllocArr(UInt8, dataSize + 10);
	Sync::MutexUsage mutUsage(this->cmdSeqMut);
	Manage::MonConn::BuildPacket(buff, data, dataSize, cmdType, cmdSeq++);
	mutUsage.EndUse();
	this->cmdList.Add(buff);
	NN<Sync::Event> connTEvt;
	if (this->connTEvt.SetTo(connTEvt))
		connTEvt->Set();
}

Manage::MonConn::MonConn(EventHandler hdlr, AnyType userObj, NN<Net::TCPClientFactory> clif, NN<IO::Writer> msgWriter, Data::Duration timeout)
{
	UTF8Char buff[256];
	UnsafeArray<UTF8Char> sptr;
	this->lastKATime.SetCurrTimeUTC();
	this->msgWriter = msgWriter;
	this->userObj = userObj;
	this->timeout = timeout;
	this->hdlr = hdlr;
	this->clif = clif;
	this->ConnTRunning = false;
	this->ConnRRunning = false;
	this->ToStop = false;
	this->svrMonConn = 0;
	this->port = 0;
	this->cli = nullptr;
	this->cmdSeq = 0;
	this->connREvt = nullptr;
	this->connTEvt = nullptr;
#if defined(_WIN32) || defined(_WIN64)
	SetErrorMode(SEM_FAILCRITICALERRORS | SEM_NOALIGNMENTFAULTEXCEPT | SEM_NOGPFAULTERRORBOX);
#endif

	sptr = IO::Path::GetTempFile(buff, UTF8STRC("SvrMonitor.dat"));
	{
		IO::FileStream file(CSTRZP(buff, sptr), IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
		if (!file.IsError())
		{
			file.Read(Data::ByteArray((UInt8*)&this->port, 2));
		}
	}
	if (this->port)
	{
		NEW_CLASSOPT(this->connREvt, Sync::Event());
		NEW_CLASSOPT(this->connTEvt, Sync::Event());
		Sync::ThreadUtil::Create(ConnRThread, this);
		Sync::ThreadUtil::Create(ConnTThread, this);
		while (!this->ConnTRunning || !this->ConnRRunning)
			Sync::SimpleThread::Sleep(10);
		UInt32 i = 30;
		while (i-- > 0)
		{
			if (this->svrMonConn)
				break;
			Sync::SimpleThread::Sleep(100);
		}
	}
}

Manage::MonConn::~MonConn()
{
	NN<Sync::Event> connTEvt;
	this->ToStop = true;
	if (this->connTEvt.SetTo(connTEvt))
		connTEvt->Set();

	while (this->ConnRRunning)
	{
		Sync::SimpleThread::Sleep(10);
	}
	while (this->ConnTRunning)
	{
		Sync::SimpleThread::Sleep(10);
	}
	this->connREvt.Delete();
	this->connTEvt.Delete();
	UnsafeArray<UInt8> data;
	UIntOS i = this->cmdList.GetCount();
	while (i-- > 0)
	{
		if (this->cmdList.GetItem(i).SetTo(data))
		{
			MemFreeArr(data);
		}
	}
}

Bool Manage::MonConn::IsError()
{
	return this->ConnRRunning == 0 || this->ConnTRunning == 0 || this->svrMonConn == 0;
}

void Manage::MonConn::StartProcess(Int32 name)
{
	UIntOS procId = Manage::Process::GetCurrProcId();
	UInt8 buff[8];
	WriteLUInt32(&buff[0], (UInt32)procId);
	WriteLInt32(&buff[4], name);
	AddCommand(buff, 8, 0);
}

void Manage::MonConn::EndProcess()
{
	UIntOS procId = Manage::Process::GetCurrProcId();
	UInt8 buff[4];
	WriteLUInt32(&buff[0], (UInt32)procId);
	AddCommand(buff, 4, 1);
}

void Manage::MonConn::StartTCPPort(UInt16 portNum)
{
	UIntOS procId = Manage::Process::GetCurrProcId();
	UInt8 buff[6];
	WriteLUInt32(&buff[0], (UInt32)procId);
	WriteLUInt16(&buff[4], portNum);
	AddCommand(buff, 6, 2);
}

void Manage::MonConn::StartUDPPort(UInt16 portNum)
{
	UIntOS procId = Manage::Process::GetCurrProcId();
	UInt8 buff[6];
	WriteLUInt32(&buff[0], (UInt32)procId);
	WriteLUInt16(&buff[4], portNum);
	AddCommand(buff, 6, 3);
}

void Manage::MonConn::AddLogMessage(Int32 name, Int32 name2, UInt16 logLevel, Text::CStringNN msg)
{
	UIntOS procId = Manage::Process::GetCurrProcId();
	UnsafeArray<UInt8> buff = MemAllocArr(UInt8, 14 + msg.leng + 1);
	WriteLUInt32(&buff[0], (UInt32)procId);
	WriteLInt32(&buff[4], name);
	WriteLInt32(&buff[8], name2);
	WriteLUInt16(&buff[12], logLevel);
	msg.ConcatTo((UTF8Char*)&buff[14]);
	AddCommand(buff, 14 + msg.leng, 4);
	MemFreeArr(buff);
}
