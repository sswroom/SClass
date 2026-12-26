#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/DateTime.h"
#include "IO/Stream.h"
#include "IO/Console.h"
#include "Manage/HiResClock.h"
#include "Net/SocketFactory.h"
#include "Net/TCPClient.h"
#include "Net/TCPClientMgr.h"
#include "Sync/Event.h"
#include "Sync/Mutex.h"
#include "Sync/MutexUsage.h"
#include "Sync/SimpleThread.h"
#include "Sync/ThreadUtil.h"
#include <poll.h>
#include <unistd.h>
#include <stdio.h>

//#define VERBOSE
/*
TODO:
http://man7.org/linux/man-pages/man2/pipe.2.html
http://man7.org/linux/man-pages/man2/poll.2.html
*/

struct Net::TCPClientMgr::ClassData
{
	int piperdfd;
	int pipewrfd;
	Bool hasData;
};

void TCPClientMgr_RemoveCliStat(NN<Data::UInt64FastMapNN<Net::TCPClientMgr::TCPClientStatus>> cliMap, NN<Net::TCPClientMgr::TCPClientStatus> cliStat)
{
	UInt64 cliId = cliStat->cli->GetCliId();
//	printf("Removing CliId: %lld\r\n", cliId); //////////
	if (!cliMap->Remove(cliId).SetTo(cliStat))
	{
		printf("CliId not found\r\n");
	}
}

UInt32 __stdcall Net::TCPClientMgr::ClientThread(AnyType o)
{
	NN<Net::TCPClientMgr> me = o.GetNN<Net::TCPClientMgr>();
	NN<IO::SMTCWriter> logWriter;
	NN<ClassData> clsData;
	if (!me->clsData.SetTo(clsData))
		return 0;
	Data::Timestamp currTime;
	IntOS pollRet;
	UIntOS i;
	UIntOS readSize;
	UInt8 tmpBuff[16];
	NN<Net::TCPClientMgr::TCPClientStatus> cliStat;
	UIntOS pollfdCap = 16;
	struct pollfd *pollfds = MemAlloc(struct pollfd, pollfdCap);
	Net::TCPClientMgr::TCPClientStatus **pollCli = MemAlloc(Net::TCPClientMgr::TCPClientStatus*, pollfdCap);
	UIntOS pollCliCnt;
	UIntOS pollReqCnt;
	Bool pollPreData = false;

	Sync::ThreadUtil::SetName(CSTR("TCPCliMgr"));
	me->clientThreadRunning = true;
	Sync::ThreadUtil::SetPriority(Sync::ThreadUtil::TP_REALTIME);
	while (!me->toStop)
	{
		pollPreData = false;
		Sync::MutexUsage mutUsage(me->cliMut);
		pollCliCnt = me->cliMap.GetCount();
		if (pollCliCnt >= pollfdCap)
		{
			while (pollCliCnt >= pollfdCap)
			{
				pollfdCap = pollfdCap << 1;
			}
			MemFree(pollfds);
			MemFree(pollCli);
			pollfds = MemAlloc(struct pollfd, pollfdCap);
			pollCli = MemAlloc(Net::TCPClientMgr::TCPClientStatus*, pollfdCap);
		}
		pollReqCnt = 0;
		pollfds[0].fd = clsData->piperdfd;
		pollfds[0].events = POLLIN;
		pollfds[0].revents = 0;
		if (clsData->hasData)
		{
			pollfds[0].revents = POLLIN;
			pollPreData = true;
		}
		i = 0;
		while (i < pollCliCnt)
		{
			if (me->cliMap.GetItem(i).SetTo(cliStat) && cliStat->reading)
			{
				NN<Socket> s;
				if (!cliStat->cli->GetSocket().SetTo(s) || cliStat->cli->IsClosed())
				{
					TCPClientMgr_RemoveCliStat(me->cliMap, cliStat);
					Sync::MutexUsage readMutUsage(cliStat->readMut);
					readMutUsage.EndUse();
					if (me->logWriter.SetTo(logWriter)) logWriter->TCPDisconnect(cliStat->cli);
					me->evtHdlr(cliStat->cli, me->userObj, cliStat->cliData, Net::TCPClientMgr::TCP_EVENT_DISCONNECT);
					cliStat.Delete();
					i--;
					pollCliCnt--;
				}
				else if (cliStat->reading)
				{
					pollCli[pollReqCnt] = cliStat.Ptr();
					pollReqCnt++;
					pollfds[pollReqCnt].fd = -1 + (int)(IntOS)s.Ptr();
					pollfds[pollReqCnt].events = POLLIN;
					pollfds[pollReqCnt].revents = 0;
					if (cliStat->recvDataExist)
					{
						pollfds[pollReqCnt].revents = POLLIN;
						pollPreData = true;
					}
				}
			}

			i++;
		}
		mutUsage.EndUse();
		if (pollPreData)
		{
			pollRet = 1;
		}
		else
		{
//			printf("Poll Begin\r\n");
			pollRet = poll(pollfds, pollReqCnt + 1, -1);
//			printf("Poll End %d\r\n", i);
		}
		if (pollRet > 0)
		{
			if (pollfds[0].revents != 0)
			{
				pollRet = read(clsData->piperdfd, tmpBuff, 16);
				pollfds[0].revents = 0;
				clsData->hasData = false;
			}
			i = pollReqCnt;
			while (i-- > 0)
			{
				if (pollfds[i + 1].revents != 0)
				{
//					printf("Cli %d revents %d\r\n", i, pollfds[i + 1].revents);
					pollfds[i + 1].revents = 0;
					Sync::MutexUsage mutUsage(me->cliMut);
					if (cliStat.Set(pollCli[i]) && cliStat->reading)
					{
						Bool closed = false;
						Sync::MutexUsage readMutUsage(cliStat->readMut);
						if (cliStat->cli->IsClosed())
						{
							Sync::SimpleThread::Sleep(1);
							closed = true;
						}
						readSize = cliStat->cli->GetRecvBuffSize();
						if (!closed && readSize <= 0)
						{
#if defined(VERBOSE)
							printf("Cli %d Empty data found\r\n", cliStat->cli->GetRemotePort());
#endif
							cliStat->recvDataExist = false;
							readMutUsage.EndUse();
							readSize = 0;
							cliStat->cli->ShutdownSend();
							cliStat->cli->Close();
						}
						else
						{
#if defined(VERBOSE)
							printf("Cli %d Read Begin %d\r\n", cliStat->cli->GetRemotePort(), (UInt32)readSize);
#endif
							readSize = cliStat->cli->Read(Data::ByteArray(cliStat->buff, TCP_BUFF_SIZE));
//							printf("Cli Read End %d\r\n", readSize);
							readMutUsage.EndUse();
						}

						if (readSize == (UIntOS)-1)
						{
#if defined(VERBOSE)
							printf("Cli %d readSize = -1\r\n", cliStat->cli->GetRemotePort());
#endif
							currTime = Data::Timestamp::UtcNow();
							if (currTime.Diff(cliStat->lastDataTime) > me->timeout)
							{
#if defined(VERBOSE)
								printf("Cli %d disconnect\r\n", cliStat->cli->GetRemotePort());
#endif
								cliStat->cli->ShutdownSend();
								cliStat->cli->Close();
								Sync::SimpleThread::Sleep(1);
								TCPClientMgr_RemoveCliStat(me->cliMap, cliStat);
								mutUsage.EndUse();

								if (me->logWriter.SetTo(logWriter)) logWriter->TCPDisconnect(cliStat->cli);
								me->evtHdlr(cliStat->cli, me->userObj, cliStat->cliData, Net::TCPClientMgr::TCP_EVENT_DISCONNECT);
								cliStat.Delete();
							}
							else
							{
								mutUsage.EndUse();
							}
						}
						else if (readSize)
						{
#if defined(VERBOSE)
							printf("Cli %d read data, size = %d\r\n", cliStat->cli->GetRemotePort(), (UInt32)readSize);
#endif
							cliStat->reading = false;
							cliStat->lastDataTime = Data::Timestamp::UtcNow();
							mutUsage.EndUse();
							if (me->logWriter.SetTo(logWriter)) logWriter->TCPRecv(cliStat->cli, cliStat->buff, readSize);
							me->evtHdlr(cliStat->cli, me->userObj, cliStat->cliData, Net::TCPClientMgr::TCP_EVENT_HASDATA);
							cliStat->buffSize = readSize;
							me->ProcessClient(cliStat);
						}
						else
						{
#if defined(VERBOSE)
							printf("Cli %d end conn\r\n", cliStat->cli->GetRemotePort());
#endif							
							TCPClientMgr_RemoveCliStat(me->cliMap, cliStat);
							mutUsage.EndUse();

							if (me->logWriter.SetTo(logWriter)) logWriter->TCPDisconnect(cliStat->cli);
							me->evtHdlr(cliStat->cli, me->userObj, cliStat->cliData, Net::TCPClientMgr::TCP_EVENT_DISCONNECT);
							cliStat.Delete();
						}
					}
					else
					{
						mutUsage.EndUse();
					}
				}
			}
		}
	}
	MemFree(pollfds);
	MemFree(pollCli);
	me->clientThreadRunning = false;
	return 0;
}

UInt32 __stdcall Net::TCPClientMgr::WorkerThread(AnyType o)
{
	NN<Net::TCPClientMgr::WorkerStatus> stat = o.GetNN<Net::TCPClientMgr::WorkerStatus>();
	NN<Net::TCPClientMgr> me = stat->me;
	NN<ClassData> clsData;
	if (!me->clsData.SetTo(clsData))
	{
		return 0;
	}
	Data::Timestamp currTime;
	NN<Net::TCPClientMgr::TCPClientStatus> cliStat;
	Data::Timestamp lastCheckTime = nullptr;
	UIntOS i;
	UTF8Char sbuff[16];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("TCPCliMgr")), stat->index);
	Sync::ThreadUtil::SetName(CSTRZP(sbuff, sptr));
	{
		Sync::Event evt;
		stat->evt = evt;
		stat->state = WorkerState::Idle;
		while (!stat->toStop)
		{
			while (me->workerTasks.Get().SetTo(cliStat))
			{
				stat->state = WorkerState::Processing;
				currTime = Data::Timestamp::UtcNow();
				cliStat->timeStart = currTime;
				cliStat->timeAlerted = false;
				cliStat->processing = true;
#if defined(VERBOSE)
				printf("Cli %d Begin Process %d\r\n", cliStat->cli->GetRemotePort(), currTime.inst.nanosec);
#endif
				me->dataHdlr(cliStat->cli, me->userObj, cliStat->cliData, Data::ByteArrayR(cliStat->buff, cliStat->buffSize));
#if defined(VERBOSE)
				currTime = Data::Timestamp::UtcNow();
				printf("Cli %d End Process %d\r\n", cliStat->cli->GetRemotePort(), currTime.inst.nanosec);
#endif
				cliStat->processing = false;
				Sync::MutexUsage mutUsage(cliStat->readMut);
				cliStat->recvDataExist = cliStat->cli->GetRecvBuffSize() > 0;
				cliStat->reading = true;
				mutUsage.EndUse();
				clsData->hasData = true;
				if (write(clsData->pipewrfd, "", 1) == -1)
				{
					printf("TCPClientMgr: Error in writing to pipe\r\n");
				}
			}
			stat->state = WorkerState::Idle;
			if (stat->isPrimary)
			{
				currTime = Data::Timestamp::UtcNow();
				if (currTime.DiffMS(lastCheckTime) >= 10000)
				{
					lastCheckTime = currTime;
					Sync::MutexUsage mutUsage(me->cliMut);
					i = me->cliMap.GetCount();
					while (i-- > 0)
					{
						cliStat = me->cliMap.GetItemNoCheck(i);
						if (currTime.Diff(cliStat->lastDataTime) > cliStat->cli->GetTimeout())
						{
			//				printf("Client data timeout\r\n");
							cliStat->cli->Close();
						}
					}
					mutUsage.EndUse();
				}
			}
			stat->evt->Wait(700);
		}
	}
	stat->state = WorkerState::Stopped;
	return 0;
}

void Net::TCPClientMgr::ProcessClient(NN<Net::TCPClientMgr::TCPClientStatus> cliStat)
{
	if (!Text::StrEqualsC(cliStat->debug, 5, UTF8STRC("debug")))
	{
		printf("ProcessClient: not cliStat\r\n");
	}
	this->workerTasks.Put(cliStat);
	UnsafeArray<Net::TCPClientMgr::WorkerStatus> workers;
	if (this->workers.SetTo(workers))
	{
		UIntOS i = this->workerCnt;
		while (i-- > 0)
		{
			if (workers[i].state == WorkerState::Idle)
			{
				workers[i].evt->Set();
				return;
			}
		}
	}
}

Net::TCPClientMgr::TCPClientMgr(Int32 timeOutSeconds, TCPClientEvent evtHdlr, TCPClientData dataHdlr, AnyType userObj, UIntOS workerCnt, TCPClientTimeout toHdlr)
{
	this->timeout = Data::Duration::FromSecNS(timeOutSeconds, 0);
	this->evtHdlr = evtHdlr;
	this->dataHdlr = dataHdlr;
	this->toHdlr = toHdlr;
	this->userObj = userObj;
	this->toStop = false;
	this->logWriter = nullptr;
	this->clientThreadRunning = false;
	if (workerCnt <= 0)
		workerCnt = 1;
	this->workerCnt = workerCnt;
	NN<ClassData> clsData;
	int pipefd[2];
	if (pipe(pipefd) != -1)
	{
		clsData = MemAllocNN(ClassData);
		clsData->piperdfd = pipefd[0];
		clsData->pipewrfd = pipefd[1];
		clsData->hasData = false;
	}
	this->clsData = clsData;
	if (!this->clsData.SetTo(clsData))
	{
		this->workers = nullptr;
	}
	else
	{
		Sync::ThreadUtil::Create(ClientThread, this);
		UnsafeArray<WorkerStatus> workers;
		this->workers = workers = MemAllocArr(WorkerStatus, workerCnt);
		while (workerCnt-- > 0)
		{
			workers[workerCnt].index = workerCnt;
			workers[workerCnt].state = WorkerState::NotStarted;
			workers[workerCnt].toStop = false;
			workers[workerCnt].isPrimary = (workerCnt == 0);
			workers[workerCnt].me = *this;
			Sync::ThreadUtil::Create(WorkerThread, &workers[workerCnt]);
		}
	}
}

Net::TCPClientMgr::~TCPClientMgr()
{
	Optional<ClassData> clsData = this->clsData;
	NN<ClassData> nnclsData;
	UIntOS i = this->cliMap.GetCount();
	NN<Net::TCPClientMgr::TCPClientStatus> cliStat;
	if (i)
	{
		while (i-- > 0)
		{
			Sync::MutexUsage mutUsage(this->cliMut);
			if (this->cliMap.GetItem(i).SetTo(cliStat))
			{
				mutUsage.EndUse();
				cliStat->cli->Close();
			}
		}
	}
	if (clsData.SetTo(nnclsData))
	{
		nnclsData->hasData = true;
		i = (UIntOS)write(nnclsData->pipewrfd, "", 1);
	}
	while (this->cliMap.GetCount() > 0)
	{
		Sync::SimpleThread::Sleep(10);
	}
	this->toStop = true;
	if (clsData.SetTo(nnclsData))
	{
		nnclsData->hasData = true;
		i = (UIntOS)write(nnclsData->pipewrfd, "", 1);
	}
	while (clientThreadRunning)
	{
		Sync::SimpleThread::Sleep(10);
	}
	UnsafeArray<WorkerStatus> workers;
	if (this->workers.SetTo(workers))
	{
		i = this->workerCnt;
		while (i-- > 0)
		{
			workers[i].toStop = true;
			if (workers[i].state != WorkerState::NotStarted)
			{
				workers[i].evt->Set();
			}
		}
		Bool exist = true;
		while (exist)
		{
			exist = false;
			i = this->workerCnt;
			while (i-- > 0)
			{
				if (workers[i].state != WorkerState::Stopped)
				{
					exist = true;
					break;
				}
			}
			if (!exist)
				break;
			Sync::SimpleThread::Sleep(10);
		}
		MemFreeArr(this->workers);
	}

	if (clsData.SetTo(nnclsData))
	{
		close(nnclsData->pipewrfd);
		close(nnclsData->piperdfd);
		MemFreeNN(nnclsData);
	}
	this->logWriter.Delete();
}

void Net::TCPClientMgr::SetLogFile(Text::CStringNZ logFile)
{
	this->logWriter.Delete();
	NEW_CLASSOPT(this->logWriter, IO::SMTCWriter(logFile));
}

void Net::TCPClientMgr::AddClient(NN<TCPClient> cli, AnyType cliData)
{
#if defined(VERBOSE)
	printf("Cli %d added and set timeout to %lld\r\n", cli->GetRemotePort(), this->timeout.GetSeconds());
#endif
	cli->SetNoDelay(true);
	cli->SetTimeout(this->timeout);
	NN<ClassData> clsData;
	NN<IO::SMTCWriter> logWriter;
	UInt64 cliId = cli->GetCliId();
	if (this->logWriter.SetTo(logWriter)) logWriter->TCPConnect(cli);
	if (cliId == 0 || !this->clsData.SetTo(clsData))
	{
		if (this->logWriter.SetTo(logWriter)) logWriter->TCPDisconnect(cli);
		this->evtHdlr(cli, this->userObj, cliData, Net::TCPClientMgr::TCP_EVENT_DISCONNECT);
		return;
	}
//	printf("Adding Client Id %lld\r\n", cliId);
	Sync::MutexUsage mutUsage(this->cliMut);
	NN<Net::TCPClientMgr::TCPClientStatus> cliStat;
	NEW_CLASSNN(cliStat, Net::TCPClientMgr::TCPClientStatus());
	Text::StrConcatC(cliStat->debug, UTF8STRC("debug"));
	cliStat->cli = cli;
	cliStat->cliData = cliData;
	cliStat->lastDataTime = Data::Timestamp::UtcNow();
	cliStat->reading = false;
	cliStat->processing = false;
	cliStat->timeAlerted = false;
	cliStat->timeStart = nullptr;
	Sync::MutexUsage readMutUsage(cliStat->readMut);
	cliStat->reading = true;
	cliStat->recvDataExist = false;
	IntOS i = this->cliMap.GetIndex(cliId);
	if (i >= 0)
	{
		printf("TCPClientMgr: Duplicate Client %p Id %llx\r\n", cli->GetSocket().OrNull(), cliId);
		readMutUsage.EndUse();
		cliStat.Delete();
		cli.Delete();
		return;
	}
	else
	{
		this->cliMap.Put(cliId, cliStat);
	}
	readMutUsage.EndUse();
	mutUsage.EndUse();
	if (write(clsData->pipewrfd, "", 1) == -1)
	{
		printf("TCPClientMgr: Error in writing to pipe\r\n");
	}
}

Bool Net::TCPClientMgr::SendClientData(UInt64 cliId, UnsafeArray<const UInt8> data, UIntOS buffSize)
{
	NN<Net::TCPClientMgr::TCPClientStatus> cliStat;
	NN<IO::SMTCWriter> logWriter;
	Sync::MutexUsage mutUsage(this->cliMut);
	if (this->cliMap.Get(cliId).SetTo(cliStat))
	{
		mutUsage.EndUse();
		if (this->logWriter.SetTo(logWriter)) logWriter->TCPSend(cliStat->cli, data, buffSize);
		return cliStat->cli->Write(Data::ByteArrayR(data, buffSize)) == buffSize;
	}
	else
	{
		return false;
	}
}

Bool Net::TCPClientMgr::IsError()
{
	return false;
}

void Net::TCPClientMgr::CloseAll()
{
	Sync::MutexUsage mutUsage(this->cliMut);
	UIntOS i = this->cliMap.GetCount();
	while (i-- > 0)
	{
		NN<Net::TCPClientMgr::TCPClientStatus> cliStat;
		if (this->cliMap.GetItem(i).SetTo(cliStat))
		{
			cliStat->cli->Close();
		}
	}
	mutUsage.EndUse();
}

void Net::TCPClientMgr::UseGetClient(NN<Sync::MutexUsage> mutUsage)
{
	mutUsage->ReplaceMutex(this->cliMut);
}

UIntOS Net::TCPClientMgr::GetClientCount() const
{
	return this->cliMap.GetCount();
}

void Net::TCPClientMgr::ExtendTimeout(NN<Net::TCPClient> cli)
{
	Sync::MutexUsage mutUsage(this->cliMut);
	NN<Net::TCPClientMgr::TCPClientStatus> cliStat;
	if (this->cliMap.Get(cli->GetCliId()).SetTo(cliStat))
	{
		cliStat->lastDataTime = Data::Timestamp::UtcNow();
	}
}

Optional<Net::TCPClient> Net::TCPClientMgr::GetClient(UIntOS index, OutParam<AnyType> cliData)
{
	NN<Net::TCPClientMgr::TCPClientStatus> cliStat;
	if (this->cliMap.GetItem(index).SetTo(cliStat))
	{
		cliData.Set(cliStat->cliData);
		return cliStat->cli;
	}
	return nullptr;
}


Optional<IO::SMTCWriter> Net::TCPClientMgr::GetLogWriter() const
{
	return this->logWriter;
}