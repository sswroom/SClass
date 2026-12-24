#include "Stdafx.h"
#include "Data/ByteBuffer.h"
#include "Core/ByteTool_C.h"
#include "Data/UUID.h"
#include "IO/FileAnalyse/CCacheV2FileAnalyse.h"
#include "Math/Math_C.h"
#include "Text/MyStringW.h"
#include "Text/StringBuilderUTF8.h"

void __stdcall IO::FileAnalyse::CCacheV2FileAnalyse::ParseThread(NN<Sync::Thread> thread)
{
	NN<IO::FileAnalyse::CCacheV2FileAnalyse> me = thread->GetUserObj().GetNN<IO::FileAnalyse::CCacheV2FileAnalyse>();
	NN<IO::StreamData> fd;
//	UInt64 dataSize;
//	UInt64 ofst;
//	UInt32 lastSize;
//	Int32 rowSize;
//	UInt8 tagHdr[15];
	NN<IO::FileAnalyse::CCacheV2FileAnalyse::TagInfo> tag;
//	Bool lastIsFree = false;

	tag = MemAllocNN(IO::FileAnalyse::CCacheV2FileAnalyse::TagInfo);
	tag->ofst = 0;
	tag->size = 40;
	tag->row = 0;
	tag->col = 0;
	tag->tagType = TagType::Header;
	me->tags.Add(tag);

	tag = MemAllocNN(IO::FileAnalyse::CCacheV2FileAnalyse::TagInfo);
	tag->ofst = 40;
	tag->size = 0x20018;
	tag->row = 0;
	tag->col = 0;
	tag->tagType = TagType::UserHeader;
	me->tags.Add(tag);
	UInt8 index[0x20000];
	if (me->fd.SetTo(fd) && fd->GetRealData(64, 0x20000, BYTEARR(index)) == 0x20000)
	{
		UIntOS ofst;
		UInt64 idx;
		UInt64 tileOfst;
		UIntOS tileSize;
		UIntOS i = 0;
		UIntOS j;
		while (i < 128)
		{
			j = 0;
			while (j < 128)
			{
				ofst = i * 1024 + j * 8;
				idx = ReadLUInt64(&index[ofst]);
				tileOfst = idx % 0x10000000000LL;
				tileSize = (UIntOS)(idx / 0x10000000000LL);
				if (tileSize != 0)
				{
					tag = MemAllocNN(IO::FileAnalyse::CCacheV2FileAnalyse::TagInfo);
					tag->ofst = tileOfst - 4;
					tag->size = tileSize + 4;
					tag->row = i;
					tag->col = j;
					tag->tagType = TagType::Tile;
					me->tags.Add(tag);
				}
				j++;
			}
			i++;
		}
	}
}

IO::FileAnalyse::CCacheV2FileAnalyse::CCacheV2FileAnalyse(NN<IO::StreamData> fd) : thread(ParseThread, this, CSTR("CCacheV2FileAnalyse"))
{
	UInt8 buff[64];
	this->fd = nullptr;
	this->pauseParsing = false;
	fd->GetRealData(0, 64, BYTEARR(buff));
	if (ReadLUInt64(&buff[24]) != fd->GetDataSize())
	{
		return;
	}
	if (ReadLUInt32(&buff[40]) != 0x20014)
	{
		return;
	}
	this->maxRowSize = ReadLUInt32(&buff[4]);
	this->fd = fd->GetPartialData(0, fd->GetDataSize()).Ptr();
	this->thread.Start();
}

IO::FileAnalyse::CCacheV2FileAnalyse::~CCacheV2FileAnalyse()
{
	this->thread.Stop();
	this->fd.Delete();
	this->tags.MemFreeAll();
}

Text::CStringNN IO::FileAnalyse::CCacheV2FileAnalyse::GetFormatName()
{
	return CSTR("Compact Cache V2");
}

UIntOS IO::FileAnalyse::CCacheV2FileAnalyse::GetFrameCount()
{
	return this->tags.GetCount();
}

Bool IO::FileAnalyse::CCacheV2FileAnalyse::GetFrameName(UIntOS index, NN<Text::StringBuilderUTF8> sb)
{
	NN<IO::FileAnalyse::CCacheV2FileAnalyse::TagInfo> tag;
	if (!this->tags.GetItem(index).SetTo(tag))
		return false;
	sb->AppendU64(tag->ofst);
	sb->AppendC(UTF8STRC(": Type="));
	sb->Append(TagTypeGetName(tag->tagType));
	sb->AppendC(UTF8STRC(", size="));
	sb->AppendUIntOS(tag->size);
	return true;
}

UIntOS IO::FileAnalyse::CCacheV2FileAnalyse::GetFrameIndex(UInt64 ofst)
{
	IntOS i = 0;
	IntOS j = (IntOS)this->tags.GetCount() - 1;
	IntOS k;
	NN<TagInfo> pack;
	while (i <= j)
	{
		k = (i + j) >> 1;
		pack = this->tags.GetItemNoCheck((UIntOS)k);
		if (ofst < pack->ofst)
		{
			j = k - 1;
		}
		else if (ofst >= pack->ofst + pack->size)
		{
			i = k + 1;
		}
		else
		{
			return (UIntOS)k;
		}
	}
	return INVALID_INDEX;
}

Optional<IO::FileAnalyse::FrameDetail> IO::FileAnalyse::CCacheV2FileAnalyse::GetFrameDetail(UIntOS index)
{
	NN<IO::FileAnalyse::FrameDetail> frame;
	UTF8Char sbuff[1024];
	UnsafeArray<UTF8Char> sptr;
	NN<IO::FileAnalyse::CCacheV2FileAnalyse::TagInfo> tag;
	NN<IO::StreamData> fd;
	if (!this->tags.GetItem(index).SetTo(tag))
		return nullptr;
	if (!this->fd.SetTo(fd))
		return nullptr;
	
	NEW_CLASSNN(frame, IO::FileAnalyse::FrameDetail(tag->ofst, tag->size));
	sptr = TagTypeGetName(tag->tagType).ConcatTo(Text::StrConcatC(sbuff, UTF8STRC("Type=")));
	frame->AddHeader(CSTRZP(sbuff, sptr));

	Data::ByteBuffer tagData(tag->size);
	fd->GetRealData(tag->ofst, tag->size, tagData);
	if (tag->tagType == TagType::Header)
	{
		frame->AddUInt(0, 4, CSTR("Version"), ReadLUInt32(&tagData[0]));
		frame->AddUInt(4, 4, CSTR("Record Count"), ReadLUInt32(&tagData[4]));
		frame->AddUInt(8, 4, CSTR("Maximum Tile Size"), ReadLUInt32(&tagData[8]));
		frame->AddUInt(12, 4, CSTR("Offset Byte Count"), ReadLUInt32(&tagData[12]));
		frame->AddUInt64(16, CSTR("Slack Space"), ReadLUInt64(&tagData[16]));
		frame->AddUInt64(24, CSTR("File Size"), ReadLUInt64(&tagData[24]));
		frame->AddUInt64(32, CSTR("User Header Offset"), ReadLUInt64(&tagData[32]));
	}
	else if (tag->tagType == TagType::UserHeader)
	{
		frame->AddUInt(0, 4, CSTR("User Header Size"), ReadLUInt32(&tagData[0]));
		frame->AddUInt(4, 4, CSTR("Legacy1"), ReadLUInt32(&tagData[4]));
		frame->AddUInt(8, 4, CSTR("Legacy2"), ReadLUInt32(&tagData[8]));
		frame->AddUInt(12, 4, CSTR("Legacy3"), ReadLUInt32(&tagData[12]));
		frame->AddUInt(16, 4, CSTR("Legacy4"), ReadLUInt32(&tagData[16]));
		frame->AddUInt(20, 4, CSTR("Index Size"), ReadLUInt32(&tagData[20]));
		UInt64 idx;
		UIntOS ofst;
		Text::StringBuilderUTF8 sb;
		UIntOS i = 0;
		UIntOS j;
		while (i < 128)
		{
			j = 0;
			while (j < 128)
			{
				ofst = 24 + i * 1024 + j * 8;
				idx = ReadLUInt64(&tagData[ofst]);
				sb.ClearStr();
				sb.AppendUTF8Char('R');
				sb.AppendUIntOS(i);
				sb.AppendUTF8Char('C');
				sb.AppendUIntOS(j);
				sb.Append(CSTR("TileOffset"));
				frame->AddUInt64(ofst, sb.ToCString(), idx % 0x10000000000LL);
				sb.RemoveChars(10);
				sb.Append(CSTR("TileSize"));
				frame->AddUInt64(ofst, sb.ToCString(), idx / 0x10000000000LL);
				j++;
			}
			i++;
		}
	}
	else if (tag->tagType == TagType::Tile)
	{
		frame->AddUInt(0, 4, CSTR("Tile Size"), ReadLUInt32(&tagData[0]));
	}
	return frame;
}

Bool IO::FileAnalyse::CCacheV2FileAnalyse::IsError()
{
	return this->fd.IsNull();
}

Bool IO::FileAnalyse::CCacheV2FileAnalyse::IsParsing()
{
	return this->thread.IsRunning();
}

Bool IO::FileAnalyse::CCacheV2FileAnalyse::TrimPadding(Text::CStringNN outputFile)
{
	return false;
}

Text::CStringNN IO::FileAnalyse::CCacheV2FileAnalyse::TagTypeGetName(TagType tagType)
{
	switch (tagType)
	{
	case TagType::Header:
		return CSTR("Header");
	case TagType::UserHeader:
		return CSTR("UserHeader");
	case TagType::Tile:
		return CSTR("Tile");
	default:
		return CSTR("Unknown");
	}
}
