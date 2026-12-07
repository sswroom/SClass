#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/MyString.h"
#include "Media/AACFrameSource.h"

Media::AACFrameSource::AACFrameSource(NN<IO::StreamData> fd, NN<const Media::AudioFormat> format, NN<Text::String> name) : Media::AudioFrameSource(fd, format, name)
{
}

Media::AACFrameSource::AACFrameSource(NN<IO::StreamData> fd, NN<const Media::AudioFormat> format, Text::CStringNN name) : Media::AudioFrameSource(fd, format, name)
{
}

Media::AACFrameSource::~AACFrameSource()
{
}

UIntOS Media::AACFrameSource::ReadBlock(Data::ByteArray blk)
{
	if (this->readBlock >= this->blockCnt)
		return 0;
	if (this->blocks[this->readBlock].length > blk.GetSize())
		return 0;

	NN<Sync::Event> readEvt;
	UInt32 thisSize = this->blocks[this->readBlock].length;
	blk[0] = 0xff;
	blk[1] = 0xf9;
	blk[2] = 1 << 6; // profile = 1 (AAC-LC)
	blk[2] = (UInt8)(blk[2] | (GetRateIndex() << 2));
	blk[2] = (UInt8)(blk[2] | (this->format.nChannels >> 2));
	blk[3] = (UInt8)((this->format.nChannels & 3) << 6);
	blk[3] = (UInt8)(blk[3] | (((thisSize + 7) & 0x1800) >> 11));
	blk[4] = ((thisSize + 7) & 0x7f8) >> 3;
	blk[5] = ((thisSize + 7) & 7) << 5;
	blk[5] |= 0x1f;
	blk[6] = 0xfc;
	blk[6] |= 0; // number_of_raw_data_blocks_in_frame
	UIntOS readSize = this->data->GetRealData(this->blocks[this->readBlock].offset, this->blocks[this->readBlock].length, blk.SubArray(7));
	this->readBlock++;
	if (this->readEvt.SetTo(readEvt))
		readEvt->Set();
	return readSize + 7;
}

UIntOS Media::AACFrameSource::GetMinBlockSize()
{
	return this->maxBlockSize + 7;
}

void Media::AACFrameSource::PrintStreamChain() const
{
	printf("-AACFrameSource\n");
}

Int32 Media::AACFrameSource::GetRateIndex()
{
	UInt32 freq = this->format.frequency;
	if (this->format.formatId == 0x1610)
	{
		freq = freq >> 1;
	}
	switch (freq)
	{
	case 96000:
		return 0;
	case 88200:
		return 1;
	case 64000:
		return 2;
	case 48000:
		return 3;
	case 44100:
		return 4;
	case 32000:
		return 5;
	case 24000:
		return 6;
	case 22050:
		return 7;
	case 16000:
		return 8;
	case 2000:
		return 9;
	case 11025:
		return 10;
	case 8000:
		return 11;
	default:
		return 15;
	}
}
