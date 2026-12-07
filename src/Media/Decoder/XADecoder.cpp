#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/MyString.h"
#include "Media/Decoder/XADecoder.h"

//#define VERBOSE

Data::ByteArrayR Media::Decoder::XADecoder::ReadSource(UIntOS readSize)
{
	if (this->sourceDataOfst + readSize <= this->sourceDataSize)
	{
		Data::ByteArrayR ret = this->readBuff.SubArray(this->sourceDataOfst, readSize);
		this->sourceDataOfst += readSize;
		return ret;
	}
	NN<Media::AudioSource> sourceAudio;
	if (this->sourceAudio.SetTo(sourceAudio))
	{
		if (this->sourceDataOfst >= this->sourceDataSize)
		{
			this->sourceDataOfst = 0;
			this->sourceDataSize = sourceAudio->ReadBlock(this->readBuff);
		}
		else
		{
			this->readBuff.CopyInner(0, this->sourceDataOfst, this->sourceDataSize - this->sourceDataOfst);
			this->sourceDataSize -= this->sourceDataOfst;
			this->sourceDataOfst = 0;
			this->sourceDataSize += sourceAudio->ReadBlock(this->readBuff.SubArray(this->sourceDataSize));
		}
		if (this->sourceDataOfst + readSize <= this->sourceDataSize)
		{
			Data::ByteArrayR ret = this->readBuff.SubArray(this->sourceDataOfst, readSize);
			this->sourceDataOfst += readSize;
			return ret;
		}
		else
		{
			Data::ByteArrayR ret = this->readBuff.SubArray(this->sourceDataOfst, this->sourceDataSize - this->sourceDataOfst);
			this->sourceDataOfst = this->sourceDataSize;
			return ret;
		}
	}
	return this->readBuff.WithSize(0);
}

Media::Decoder::XADecoder::XADecoder(NN<Media::AudioSource> sourceAudio) : readBuff(16384)
{
	Media::AudioFormat fmt;
	this->sourceAudio = nullptr;
	this->nChannels = 0;
	this->sourceDataSize = 0;
	this->sourceDataOfst = 0;
	sourceAudio->GetFormat(fmt);
	if (fmt.formatId != 0x2082)
		return;
	if (fmt.nChannels == 1)
	{
		if (fmt.align != 128)
			return;
		this->nChannels = 1;
	}
	else if (fmt.nChannels == 2)
	{
		if (fmt.align != 128)
			return;
		this->nChannels = 2;
	}
	else
	{
		return;
	}
	this->sourceAudio = sourceAudio;
}

Media::Decoder::XADecoder::~XADecoder()
{
}

void Media::Decoder::XADecoder::GetFormat(NN<AudioFormat> format)
{
	NN<Media::AudioSource> sourceAudio;
	if (this->sourceAudio.SetTo(sourceAudio))
	{
		Media::AudioFormat fmt;
		sourceAudio->GetFormat(fmt);
		format->formatId = 1;
		format->bitpersample = 16;
		format->frequency = fmt.frequency;
		format->nChannels = fmt.nChannels;
		format->bitRate = fmt.frequency * fmt.nChannels << 4;
		format->align = (UInt32)(fmt.nChannels * 2);
		format->other = 0;
		format->intType = Media::AudioFormat::IT_NORMAL;
		format->extraSize = 0;
		format->extra = nullptr;
	}
	else
	{
		format->Clear();
	}
}

Data::Duration Media::Decoder::XADecoder::SeekToTime(Data::Duration time)
{
	NN<Media::AudioSource> sourceAudio;
	if (this->sourceAudio.SetTo(sourceAudio))
	{
		adxSample1[0] = 0;
		adxSample1[1] = 0;
		adxSample2[0] = 0;
		adxSample2[1] = 0;
		this->sourceDataOfst = 0;
		this->sourceDataSize = 0;
		return sourceAudio->SeekToTime(time);
	}
	return 0;
}

Bool Media::Decoder::XADecoder::Start(Optional<Sync::Event> evt, UIntOS blkSize)
{
	NN<Sync::Event> readEvt;
	NN<Media::AudioSource> sourceAudio;
	if (this->sourceAudio.SetTo(sourceAudio))
	{
		sourceAudio->Start(nullptr, blkSize);
		this->readEvt = evt;
		adxSample1[0] = 0;
		adxSample1[1] = 0;
		adxSample2[0] = 0;
		adxSample2[1] = 0;
		if (this->readEvt.SetTo(readEvt))
			readEvt->Set();
		return true;
	}
	return false;
}

void Media::Decoder::XADecoder::Stop()
{
	NN<Media::AudioSource> sourceAudio;
	if (this->sourceAudio.SetTo(sourceAudio))
	{
		sourceAudio->Stop();
	}
	this->readEvt = nullptr;
}

UIntOS Media::Decoder::XADecoder::ReadBlock(Data::ByteArray buff)
{
	UIntOS outSize;
	UIntOS readSize;
	Data::ByteArray dest;
	NN<Sync::Event> readEvt;
	NN<Media::AudioSource> sourceAudio;
#ifdef VERBOSE
	printf("XADecoder: Reading block requested size %u\n", (UInt32)buff.GetSize());
#endif

	if (!this->sourceAudio.SetTo(sourceAudio))
		return 0;

	UIntOS blkSize = buff.GetSize() / 448;
	readSize = blkSize << 7;
	Data::ByteArrayR readData = ReadSource(readSize);
	blkSize = readData.GetSize() >> 7;
	outSize = blkSize * 448;

	Data::ByteArrayR src = readData;
	dest = buff;
	while (blkSize-- > 0)
	{
		Convert(src, dest, 2, 0);
		src += 128;
		dest += 448;
	}
	if (this->readEvt.SetTo(readEvt))
		readEvt->Set();
#ifdef VERBOSE
	printf("XADecoder: Read block outSize %u\n", (UInt32)outSize);
#endif
	return outSize;
}

UIntOS Media::Decoder::XADecoder::GetMinBlockSize()
{
	return 448;
}

void Media::Decoder::XADecoder::PrintStreamChain() const
{
	NN<Media::AudioSource> sourceAudio;
	if (this->sourceAudio.SetTo(sourceAudio))
		sourceAudio->PrintStreamChain();
	printf("-XADecoder\n");
}

#define ROUND64_32(x) \
if (x > 0x7fffffff) \
	x = 0x7fffffff; \
else if (((Int32*)&x)[1] < -1) \
	x = (Int64)0xffffffff80000000LL; \
else if (((Int32*)&x)[1] == -1) \
	if (((*(UInt32*)&x) & 0x80000000) == 0) \
		x = (Int64)0xffffffff80000000LL;

void Media::Decoder::XADecoder::Convert(Data::ByteArrayR src, Data::ByteArray dest, Int32 sampleByte, Int32 channel)
{
	Int32 j, r0, r1, f;
	Int32 i;
	Int64 y,x;

	Int32 iF00, iF01, iF10, iF11;
	Int32 iD;

	Int32 K0[5] = { 0x0000, 0x00f0, 0x01cc, 0x0188, 0x01E8};
	Int32 K1[5] = { 0x0000, 0x0000,-0x00d0,-0x00dc, -0x0F0};

	if (this->nChannels == 2)
	{
		i = 0;
		while (i < 4)
		{
			r0 = 28 - (src[i * 2 + 4] & 15);
			if ((f = src[i * 2 + 4] >> 4) > 4)
				f = 4;
			iF00 = K0[f];
			iF10 = K1[f];

			r1	= 28 - (src[i * 2 + 5] & 15);
			if ((f = src[i * 2 + 5] >> 4) > 4)
				f = 4;
			iF01 = K0[f];
			iF11 = K1[f];

			j = 0;
			while (j < 28)
			{
				iD = src[i + j * 4 + 16];
				x = iD & 0xf;
				if(x >= 8)
					x -= 16;

				x <<= r0;
				y = (adxSample1[0] * iF00 + adxSample2[0] * iF10) >> 7;
				x += (y >> 1) + (y & 1);
				adxSample2[0] = adxSample1[0];
				if (x > 0x7fffffff)
					x = 0x7fffffff;
				else if (((Int32*)&x)[1] < -1)
					x = (Int64)0xffffffff80000000LL;
				else if (((Int32*)&x)[1] == -1)
					if (((*(UInt32*)&x) & 0x80000000) == 0)
						x = (Int64)0xffffffff80000000LL;
				adxSample1[0] = x;
				dest.WriteNI16(0, (Int16)(x >> 16));
				dest += 2;

				x = iD >> 4;
				if(x >= 8)
					x -= 16;

				x <<= r1;
				y = (adxSample1[1] * iF01 + adxSample2[1] * iF11) >> 7;
				x += (y >> 1) + (y & 1);
				adxSample2[1] = adxSample1[1];
				if (x > 0x7fffffff)
					x = 0x7fffffff;
				else if (((Int32*)&x)[1] < -1)
					x = (Int64)0xffffffff80000000LL;
				else if (((Int32*)&x)[1] == -1)
					if (((*(UInt32*)&x) & 0x80000000) == 0)
						x = (Int64)0xffffffff80000000LL;
				adxSample1[1] = x;
				dest.WriteNI16(0, (Int16)(x >> 16));
				dest += 2;

				j++;
			}
			i++;
		}
	}
	else
	{
		i = 0;
		while (i < 4)
		{
			r0 = 28 - (src[i * 2 + 4] & 15);
			if ((f = src[i * 2 + 4] >> 4) > 4)
				f = 4;
			iF00 = K0[f];
			iF10 = K1[f];

			j = 0;
			while (j < 28)
			{
				iD = src[i + j * 4 + 16];
				x = iD & 0xf;
				if(x >= 8)
					x -= 16;

				x <<= r0;
				y = (adxSample1[0] * iF00 + adxSample2[0] * iF10) >> 7;
				x += (y >> 1) + (y & 1);
				adxSample2[0] = adxSample1[0];
				ROUND64_32(x);
				adxSample1[0] = x;
				dest.WriteNI16(0, (Int16)(x >> 16));
				dest += 2;
				j++;
			}

			r0 = 28 - (src[i * 2 + 5] & 15);
			if ((f = src[i * 2 + 5] >> 4) > 4)
				f = 4;
			iF00 = K0[f];
			iF10 = K1[f];

			j = 0;
			while (j < 28)
			{
				iD = src[i + j * 4 + 16];
				x = iD >> 4;
				if(x >= 8)
					x -= 16;

				x <<= r0;
				y = (adxSample1[0] * iF00 + adxSample2[0] * iF10) >> 7;
				x += (y >> 1) + (y & 1);
				adxSample2[0] = adxSample1[0];
				ROUND64_32(x);
				adxSample1[0] = x;
				dest.WriteNI16(0, (Int16)(x >> 16));
				dest += 2;
				j++;
			}
			i++;
		}
	}
}
