#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "IO/RAWMonitor.h"
#include "IO/FileAnalyse/PCapFileAnalyse.h"
#include "Net/PacketAnalyzer.h"
#include "Sync/MutexUsage.h"
#include "Text/StringBuilderUTF8.h"

void __stdcall IO::FileAnalyse::PCapFileAnalyse::ParseThread(NN<Sync::Thread> thread)
{
	NN<IO::FileAnalyse::PCapFileAnalyse> me = thread->GetUserObj().GetNN<IO::FileAnalyse::PCapFileAnalyse>();
	NN<IO::StreamData> fd;
	if (!me->fd.SetTo(fd))
		return;
	UInt64 dataSize;
	UInt64 ofst;
	UInt32 thisSize;
	UInt8 packetHdr[16];
	ofst = 24;
	dataSize = fd->GetDataSize();
	while (ofst < dataSize - 16 && !thread->IsStopping())
	{
		if (fd->GetRealData(ofst, 16, BYTEARR(packetHdr)) != 16)
			break;
		
		if (me->isBE)
		{
			thisSize = ReadMUInt32(&packetHdr[8]);
		}
		else
		{
			thisSize = ReadLUInt32(&packetHdr[8]);
		}
		if (thisSize + ofst > dataSize)
		{
			break;
		}
		Sync::MutexUsage mutUsage(me->dataMut);
		me->ofstList.Add(ofst);
		me->sizeList.Add(thisSize + 16);
		mutUsage.EndUse();
		ofst += thisSize + 16;
	}
}

IO::FileAnalyse::PCapFileAnalyse::PCapFileAnalyse(NN<IO::StreamData> fd) : packetBuff(65536), thread(ParseThread, this, CSTR("PCapFileAnalyse"))
{
	UInt8 buff[24];
	this->fd = nullptr;
	this->pauseParsing = false;
	this->isBE = false;
	if (fd->GetRealData(0, 24, BYTEARR(buff)) != 24)
	{
		return;
	}
	if (ReadLUInt32(buff) == 0xa1b2c3d4)
	{
		this->fd = fd->GetPartialData(0, fd->GetDataSize()).Ptr();
		this->isBE = false;
		this->linkType = ReadLUInt32(&buff[20]);
	}
	else if (ReadMUInt32(buff) == 0xa1b2c3d4)
	{
		this->fd = fd->GetPartialData(0, fd->GetDataSize()).Ptr();
		this->isBE = true;
		this->linkType = ReadMUInt32(&buff[20]);
	}
	else
	{
		return;
	}
	this->thread.Start();
}

IO::FileAnalyse::PCapFileAnalyse::~PCapFileAnalyse()
{
	this->thread.Stop();
	this->fd.Delete();
}

Text::CStringNN IO::FileAnalyse::PCapFileAnalyse::GetFormatName()
{
	return CSTR("pcap");
}

UIntOS IO::FileAnalyse::PCapFileAnalyse::GetFrameCount()
{
	return 1 + this->ofstList.GetCount();
}

Bool IO::FileAnalyse::PCapFileAnalyse::GetFrameName(UIntOS index, NN<Text::StringBuilderUTF8> sb)
{
	NN<IO::StreamData> fd;
	if (index == 0)
	{
		sb->AppendC(UTF8STRC("PCAP Header"));
		return true;
	}
	UInt64 ofst;
	UInt64 size;
	UInt32 psize;
	if (index > this->ofstList.GetCount())
	{
		return false;
	}
	if (!this->fd.SetTo(fd))
	{
		return false;
	}
	Sync::MutexUsage mutUsage(this->dataMut);
	ofst = this->ofstList.GetItem(index - 1);
	size = this->sizeList.GetItem(index - 1);
	mutUsage.EndUse();
	fd->GetRealData(ofst, (UIntOS)size, this->packetBuff);
	sb->AppendU64(ofst);
	sb->AppendC(UTF8STRC(", psize="));
	if (this->isBE)
	{
		psize = ReadMUInt32(&this->packetBuff[12]);
	}
	else
	{
		psize = ReadLUInt32(&this->packetBuff[12]);
	}
	sb->AppendU32(psize);
	sb->AppendC(UTF8STRC(", "));
	if (!Net::PacketAnalyzer::PacketDataGetName(this->linkType, &this->packetBuff[16], psize, sb))
	{
		sb->AppendC(UTF8STRC("Unknown"));
	}
	return true;
}

Bool IO::FileAnalyse::PCapFileAnalyse::GetFrameDetail(UIntOS index, NN<Text::StringBuilderUTF8> sb)
{
	NN<IO::StreamData> fd;
	if (!this->fd.SetTo(fd))
	{
		return false;
	}
	if (index == 0)
	{
		UInt16 version_major;
		UInt16 version_minor;
		Int32  thiszone;
		UInt32 sigfigs;
		UInt32 snaplen;
		UInt32 network;
		Text::CStringNN cstr;
		sb->AppendC(UTF8STRC("PCAP Header"));
		fd->GetRealData(0, 24, this->packetBuff);
		if (this->isBE)
		{
			version_major = ReadMUInt16(&this->packetBuff[4]);
			version_minor = ReadMUInt16(&this->packetBuff[6]);
			thiszone = ReadMInt32(&this->packetBuff[8]);
			sigfigs = ReadMUInt32(&this->packetBuff[12]);
			snaplen = ReadMUInt32(&this->packetBuff[16]);
			network = ReadMUInt32(&this->packetBuff[20]);
		}
		else
		{
			version_major = ReadLUInt16(&this->packetBuff[4]);
			version_minor = ReadLUInt16(&this->packetBuff[6]);
			thiszone = ReadLInt32(&this->packetBuff[8]);
			sigfigs = ReadLUInt32(&this->packetBuff[12]);
			snaplen = ReadLUInt32(&this->packetBuff[16]);
			network = ReadLUInt32(&this->packetBuff[20]);
		}
		sb->AppendC(UTF8STRC("\r\nVersionMajor="));
		sb->AppendU16(version_major);
		sb->AppendC(UTF8STRC("\r\nVersionMinor="));
		sb->AppendU16(version_minor);
		sb->AppendC(UTF8STRC("\r\nThisZone="));
		sb->AppendI32(thiszone);
		sb->AppendC(UTF8STRC("\r\nSigfigs="));
		sb->AppendU32(sigfigs);
		sb->AppendC(UTF8STRC("\r\nSnapLen="));
		sb->AppendU32(snaplen);
		sb->AppendC(UTF8STRC("\r\nNetwork="));
		sb->AppendU32(network);
		if (IO::RAWMonitor::LinkTypeGetName(network).SetTo(cstr))
		{
			sb->AppendC(UTF8STRC(" ("));
			sb->Append(cstr);
			sb->AppendC(UTF8STRC(")"));
		}
		return true;
	}
	UInt64 ofst;
	UInt64 size;
	UInt32 psize;
	if (index > this->ofstList.GetCount())
	{
		return false;
	}
	Sync::MutexUsage mutUsage(this->dataMut);
	ofst = this->ofstList.GetItem(index - 1);
	size = this->sizeList.GetItem(index - 1);
	mutUsage.EndUse();
	fd->GetRealData(ofst, (UIntOS)size, this->packetBuff);
	sb->AppendC(UTF8STRC("Offset="));
	sb->AppendU64(ofst);
	sb->AppendC(UTF8STRC("\r\nTotalSize="));
	sb->AppendU64(size);
	Data::DateTime dt;
	if (this->isBE)
	{
		dt.SetUnixTimestamp(ReadMUInt32(&this->packetBuff[0]));
		dt.SetNS(ReadMUInt32(&this->packetBuff[4]) * 1000);
		psize = ReadMUInt32(&this->packetBuff[12]);
	}
	else
	{
		dt.SetUnixTimestamp(ReadLUInt32(&this->packetBuff[0]));
		dt.SetNS(ReadLUInt32(&this->packetBuff[4]) * 1000);
		psize = ReadLUInt32(&this->packetBuff[12]);
	}
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr;
	dt.ToLocalTime();
	sptr = dt.ToString(sbuff, "yyyy-MM-dd HH:mm:ss.fff");
	sb->AppendC(UTF8STRC("\r\nTime="));
	sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
	sb->AppendC(UTF8STRC("\r\nPacketSize="));
	sb->AppendU32(psize);
	Net::PacketAnalyzer::PacketDataGetDetail(linkType, &this->packetBuff[16], psize, sb);
	return true;
}

UIntOS IO::FileAnalyse::PCapFileAnalyse::GetFrameIndex(UInt64 ofst)
{
	if (ofst < 24)
	{
		return 0;
	}
	IntOS i = 0;
	IntOS j = (IntOS)this->ofstList.GetCount() - 1;
	IntOS k;
	UInt64 packOfst;
	while (i <= j)
	{
		k = (i + j) >> 1;
		packOfst = this->ofstList.GetItem((UIntOS)k);
		if (ofst < packOfst)
		{
			j = k - 1;
		}
		else if (ofst >= packOfst + this->sizeList.GetItem((UIntOS)k))
		{
			i = k + 1;
		}
		else
		{
			return (UIntOS)k + 1;
		}
	}
	return INVALID_INDEX;
}

Optional<IO::FileAnalyse::FrameDetail> IO::FileAnalyse::PCapFileAnalyse::GetFrameDetail(UIntOS index)
{
	NN<IO::StreamData> fd;
	if (!this->fd.SetTo(fd))
	{
		return nullptr;
	}
	Text::StringBuilderUTF8 sb;
	NN<IO::FileAnalyse::FrameDetail> frame;
	UTF8Char sbuff[128];
	UnsafeArray<UTF8Char> sptr;
	if (index == 0)
	{
		UInt16 version_major;
		UInt16 version_minor;
		Int32  thiszone;
		UInt32 sigfigs;
		UInt32 snaplen;
		UInt32 network;
		NEW_CLASSNN(frame, IO::FileAnalyse::FrameDetail(0, 24));
		frame->AddHeader(CSTR("PCAP Header"));
		fd->GetRealData(0, 24, this->packetBuff);
		if (this->isBE)
		{
			frame->AddField(0, 4, CSTR("Endian"), CSTR("Big Endian"));
			version_major = ReadMUInt16(&this->packetBuff[4]);
			version_minor = ReadMUInt16(&this->packetBuff[6]);
			thiszone = ReadMInt32(&this->packetBuff[8]);
			sigfigs = ReadMUInt32(&this->packetBuff[12]);
			snaplen = ReadMUInt32(&this->packetBuff[16]);
			network = ReadMUInt32(&this->packetBuff[20]);
		}
		else
		{
			frame->AddField(0, 4, CSTR("Endian"), CSTR("Little Endian"));
			version_major = ReadLUInt16(&this->packetBuff[4]);
			version_minor = ReadLUInt16(&this->packetBuff[6]);
			thiszone = ReadLInt32(&this->packetBuff[8]);
			sigfigs = ReadLUInt32(&this->packetBuff[12]);
			snaplen = ReadLUInt32(&this->packetBuff[16]);
			network = ReadLUInt32(&this->packetBuff[20]);
		}
		frame->AddUInt(4, 2, CSTR("VersionMajor"), version_major);
		frame->AddUInt(6, 2, CSTR("VersionMinor"), version_minor);
		frame->AddInt(8, 4, CSTR("ThisZone"), thiszone);
		frame->AddUInt(12, 4, CSTR("Sigfigs"), sigfigs);
		frame->AddUInt(16, 4, CSTR("SnapLen"), snaplen);
		frame->AddUIntName(20, 4, CSTR("Network"), network, IO::RAWMonitor::LinkTypeGetName(network));
		return frame;
	}
	UInt64 ofst;
	UInt64 size;
	UInt32 storeSize;
	UInt32 psize;
	if (index > this->ofstList.GetCount())
	{
		return nullptr;
	}
	Sync::MutexUsage mutUsage(this->dataMut);
	ofst = this->ofstList.GetItem(index - 1);
	size = this->sizeList.GetItem(index - 1);
	mutUsage.EndUse();
	NEW_CLASSNN(frame, IO::FileAnalyse::FrameDetail(ofst, size));
	fd->GetRealData(ofst, (UIntOS)size, this->packetBuff);
	sptr = Text::StrUInt64(Text::StrConcatC(sbuff, UTF8STRC("TotalSize=")), size);
	frame->AddHeader(CSTRZP(sbuff, sptr));
	Data::DateTime dt;
	if (this->isBE)
	{
		dt.SetUnixTimestamp(ReadMUInt32(&this->packetBuff[0]));
		dt.SetNS(ReadMUInt32(&this->packetBuff[4]) * 1000);
		storeSize = ReadMUInt32(&this->packetBuff[8]);
		psize = ReadMUInt32(&this->packetBuff[12]);
	}
	else
	{
		dt.SetUnixTimestamp(ReadLUInt32(&this->packetBuff[0]));
		dt.SetNS(ReadLUInt32(&this->packetBuff[4]) * 1000);
		storeSize = ReadLUInt32(&this->packetBuff[8]);
		psize = ReadLUInt32(&this->packetBuff[12]);
	}
	dt.ToLocalTime();
	sptr = dt.ToString(sbuff, "yyyy-MM-dd HH:mm:ss.fff");
	frame->AddField(0, 8, CSTR("Time"), CSTRZP(sbuff, sptr));
	frame->AddUInt(8, 4, CSTR("StorageSize"), storeSize);
	frame->AddUInt(12, 4, CSTR("PacketSize"), psize);
	Net::PacketAnalyzer::PacketDataGetDetail(linkType, &this->packetBuff[16], psize, 16, frame);
	return frame;
}

Bool IO::FileAnalyse::PCapFileAnalyse::IsError()
{
	return this->fd.IsNull();
}

Bool IO::FileAnalyse::PCapFileAnalyse::IsParsing()
{
	return this->thread.IsRunning();
}

Bool IO::FileAnalyse::PCapFileAnalyse::TrimPadding(Text::CStringNN outputFile)
{
	return false;
}
