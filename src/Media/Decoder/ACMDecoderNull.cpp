#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/MyString.h"
#include "Media/Decoder/ACMDecoder.h"

void Media::Decoder::ACMDecoder::FreeACM()
{
}

void Media::Decoder::ACMDecoder::InitACM()
{
}

Media::Decoder::ACMDecoder::ACMDecoder(NN<Media::AudioSource> sourceAudio)
{
	this->sourceAudio = nullptr;
	this->hAcmStream = 0;
	this->acmFmt = 0;
	this->decFmt = 0;
	this->acmsh = 0;
	this->acmInpBuff = 0;
	this->acmOupBuff = 0;
	this->seeked = true;
	this->sourceAudio = sourceAudio.Ptr();
	this->srcFormatTag = 0;
	InitACM();
}

Media::Decoder::ACMDecoder::~ACMDecoder()
{
	FreeACM();
}

void Media::Decoder::ACMDecoder::GetFormat(NN<AudioFormat> format)
{
	format->formatId = 0;
}

Data::Duration Media::Decoder::ACMDecoder::SeekToTime(Data::Duration time)
{
	NN<Media::AudioSource> sourceAudio;
	if (this->sourceAudio.SetTo(sourceAudio))
	{
		this->seeked = true;
		this->acmOupBuffLeft = 0;
		return sourceAudio->SeekToTime(time);
	}
	return 0;
}

Bool Media::Decoder::ACMDecoder::Start(Optional<Sync::Event> evt, UIntOS blkSize)
{
	NN<Sync::Event> readEvt;
	NN<Media::AudioSource> sourceAudio;
	if (this->sourceAudio.SetTo(sourceAudio))
	{
		this->seeked = true;
		this->acmOupBuffLeft = 0;
		sourceAudio->Start(nullptr, blkSize);
		this->readEvt = evt;

		if (this->readEvt.SetTo(readEvt))
			readEvt->Set();
		return true;
	}
	return false;
}

void Media::Decoder::ACMDecoder::Stop()
{
	NN<Media::AudioSource> sourceAudio;
	if (this->sourceAudio.SetTo(sourceAudio))
	{
		sourceAudio->Stop();
	}
	this->readEvt = nullptr;
}

UIntOS Media::Decoder::ACMDecoder::ReadBlock(Data::ByteArray blk)
{
	return 0;
}

UIntOS Media::Decoder::ACMDecoder::GetMinBlockSize()
{
	return 1;
}

void Media::Decoder::ACMDecoder::PrintStreamChain() const
{
	printf("-ACMDecoder\n");
}