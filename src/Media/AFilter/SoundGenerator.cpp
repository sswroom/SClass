#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "Math/Math_C.h"
#include "Media/AFilter/SoundGenerator.h"
#include "Media/AFilter/SoundGen/BellSoundGen.h"
#include "Text/MyString.h"

Media::AFilter::SoundGenerator::SoundGenerator(NN<AudioSource> sourceAudio) : Media::AudioFilter(sourceAudio)
{
	sourceAudio->GetFormat(this->format);
	NN<Media::AFilter::SoundGen::SoundTypeGen> sndGen;

	NEW_CLASSNN(sndGen, Media::AFilter::SoundGen::BellSoundGen(this->format.frequency));
	this->sndGenMap.Put(sndGen->GetSoundType(), sndGen);
}

Media::AFilter::SoundGenerator::~SoundGenerator()
{
	this->sndGenMap.DeleteAll();
}

void Media::AFilter::SoundGenerator::GetFormat(NN<AudioFormat> format)
{
	format->FromAudioFormat(this->format);
}

UIntOS Media::AFilter::SoundGenerator::ReadBlock(Data::ByteArray blk)
{
	UIntOS readSize = this->sourceAudio->ReadBlock(blk);
	NN<Media::AFilter::SoundGen::SoundTypeGen> sndGen;
	UIntOS sampleCnt = readSize / (this->format.align);
	UnsafeArray<Double> sndBuff;
	UIntOS i;
	i = this->sndGenMap.GetCount();
	if (i <= 0)
	{
		return readSize;
	}
	sndBuff = MemAllocAArr(Double, sampleCnt);
	MemClear(&sndBuff[0], sizeof(Double) * sampleCnt);
	while (i-- > 0)
	{
		sndGen = this->sndGenMap.GetItemNoCheck(i);
		sndGen->GenSignals(sndBuff, sampleCnt);
	}
	if (this->format.bitpersample == 16)
	{
		UIntOS i;
		UIntOS j;
		UIntOS l;
		Double v2;
		UIntOS sampleCnt = readSize / 2 / this->format.nChannels;
		l = 0;
		i = 0;
		while (i < sampleCnt)
		{
			j = this->format.nChannels;
			while (j-- > 0)
			{
				v2 = sndBuff[i] * 32768.0 + ReadLInt16(&blk[l]);
				if (v2 >= 32767.0)
				{
					WriteLInt16(&blk[l], 32767);
				}
				else if (v2 <= -32768.0)
				{
					WriteLInt16(&blk[l], -32768);
				}
				else
				{
					WriteLInt16(&blk[l], Double2Int32(v2));
				}
				l += 2;
			}

			i++;
		}
	}
	else if (this->format.bitpersample == 8)
	{
		UIntOS i;
		UIntOS j;
		UIntOS l;
		Double v2;
		UIntOS sampleCnt = readSize / this->format.nChannels;
		l = 0;
		i = 0;
		while (i < sampleCnt)
		{
			j = this->format.nChannels;
			while (j-- > 0)
			{
				v2 = sndBuff[i] * 128.0 + blk[l];
				if (v2 >= 255.0)
				{
					blk[l] = 255;
				}
				else if (v2 <= 0)
				{
					blk[l] = 0;
				}
				else
				{
					blk[l] = (UInt8)Double2Int32(v2);
				}
				l += 1;
			}

			i++;
		}
	}
	MemFreeAArr(sndBuff);
	return readSize;
}

void Media::AFilter::SoundGenerator::PrintStreamChain() const
{
	this->sourceAudio->PrintStreamChain();
	printf("-SoundGenerator\n");
}

Bool Media::AFilter::SoundGenerator::GenSound(Media::AFilter::SoundGen::SoundTypeGen::SoundType sndType, Double sampleVol)
{
	NN<Media::AFilter::SoundGen::SoundTypeGen> sndGen;
	if (this->sndGenMap.Get(sndType).SetTo(sndGen))
	{
		return sndGen->GenSound(sampleVol);
	}
	else
	{
		return false;
	}
}
