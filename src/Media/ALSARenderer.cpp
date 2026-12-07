#include "Stdafx.h"
#include "MyMemory.h"
#include "IO/WSConfigFile.h"
#include "Media/ALSARenderer.h"
#include "Media/MediaSource.h"
#include "Media/AudioSource.h"
#include "Media/LPCMConverter.h"
#include "Media/RefClock.h"
#include "Media/SOXRFilter.h"
#include "Sync/Event.h"
#include "Sync/SimpleThread.h"
#include "Sync/ThreadUtil.h"
#include "Text/MyString.h"
#include <alsa/asoundlib.h>
#include <stdio.h>

//#define VERBOSE

#define BUFFLENG 16384
//http://fossies.org/dox/alsa-util-1.0.28/aplay_8c_source.html

static void ALSARenderer_Event(snd_async_handler_t *ahandler)
{
	Media::ALSARenderer *me = (Media::ALSARenderer *)snd_async_handler_get_callback_private(ahandler);
	me->OnEvent();
}

snd_pcm_state_t ALSARenderer_GetState(void *hand)
{
	snd_pcm_state_t state;
	state = snd_pcm_state((snd_pcm_t*)hand);
	switch (state)
	{
	case SND_PCM_STATE_OPEN:
		printf("State: OPEN\r\n");
		break;
	case SND_PCM_STATE_SETUP:
		printf("State: SETUP\r\n");
		break;
	case SND_PCM_STATE_PREPARED:
		printf("State: PREPARED\r\n");
		break;
	case SND_PCM_STATE_RUNNING:
		printf("State: RUNNING\r\n");
		break;
	case SND_PCM_STATE_XRUN:
		printf("State: XRUN\r\n");
		break;
	case SND_PCM_STATE_DRAINING:
		printf("State: DRAINING\r\n");
		break;
	case SND_PCM_STATE_PAUSED:
		printf("State: PAUSED\r\n");
		break;
	case SND_PCM_STATE_SUSPENDED:
		printf("State: SUSPENDED\r\n");
		break;
	case SND_PCM_STATE_DISCONNECTED:
		printf("State: DISCONNECTED\r\n");
		break;
	case 1024://SND_PCM_STATE_PRIVATE1:
		printf("State: PRIVATE1\r\n");
		break;
	default:
		printf("State: Unknown\r\n");
		break;
	}
	return state;
}

void __stdcall Media::ALSARenderer::PlayThread(NN<Sync::Thread> thread)
{
	NN<Media::ALSARenderer> me = thread->GetUserObj().GetNN<Media::ALSARenderer>();
	Media::AudioFormat af;
	Int32 i;
	Data::Duration refStart;
	Data::Duration audStartTime;	
	UIntOS readBuffLeng = BUFFLENG;
	UIntOS outBuffLeng;
	UIntOS outBitPerSample;
	UIntOS outNChannels;
	UIntOS minLeng;
	Data::Duration thisT;
	Data::Duration lastT;
	NN<Media::RefClock> clk;
	NN<Media::AudioSource> audsrc;

	if (me->clk.SetTo(clk) && me->audsrc.SetTo(audsrc))
	{
		Sync::Event evt;
		audsrc->GetFormat(af);
		if (me->buffTime)
		{
			readBuffLeng = (me->buffTime * af.frequency / 1000) * af.align;
		}
		i = 4;
		audStartTime = audsrc->GetCurrTime();
		minLeng = audsrc->GetMinBlockSize();
		if (minLeng > readBuffLeng)
			readBuffLeng = minLeng;

		clk->Start(audStartTime);
		audsrc->Start(&evt, readBuffLeng);

		if (me->dataConv)
		{
			outBuffLeng = readBuffLeng * me->dataBits / af.bitpersample;
			outBitPerSample = me->dataBits;
			outNChannels = me->dataNChannel;
		}
		else
		{
			outBuffLeng = readBuffLeng;
			outBitPerSample = af.bitpersample;
			outNChannels = af.nChannels;
		}

		int err;
		err = snd_pcm_reset((snd_pcm_t*)me->hand);
		if (err < 0)
		{
			printf("ALSARenderer: snd_pcm_reset, %d, %s\r\n", err, snd_strerror(err));
		}
		snd_async_handler_t *ahandler;
		err = snd_async_add_pcm_handler(&ahandler, (snd_pcm_t*)me->hand, ALSARenderer_Event, me.Ptr());
		if (err < 0)
		{
			printf("ALSARenderer: snd_async_add_pcm_handler, %d, %s\r\n", err, snd_strerror(err));
		}
		lastT = thisT = GetCurrTime(me->hand);
		refStart = thisT - audStartTime;

		UIntOS buffSize[2];
		UIntOS outSize[2];
		UInt8 *outBuff[2];
		IntOS nextBlock;
		UIntOS readSize = 0;
		UInt8 *readBuff = 0;
		Bool isFirst = true;
		if (me->dataConv)
		{
			readBuff = MemAlloc(UInt8, readBuffLeng);
		}
		nextBlock = 0;
		i = 2;
		while (i-- > 0)
		{
	//		dataExist[i] = false;
			buffSize[i] = 0;
			outSize[i] = 0;
			outBuff[i] = MemAlloc(UInt8, outBuffLeng);
		}
		err = snd_pcm_prepare((snd_pcm_t*)me->hand);
		if (err < 0)
		{
			printf("ALSARenderer: snd_pcm_prepare, %d %s\r\n", err, snd_strerror(err));
		}
		i = 0;
		while (i < 2)
		{
			if (me->dataConv)
			{
				readSize = audsrc->ReadBlockLPCM(Data::ByteArray(readBuff, readBuffLeng), af);
				if (af.bitpersample == me->dataBits && af.formatId == 1)
				{
					buffSize[i] = Media::LPCMConverter::ChannelReduce(me->dataBits, af.nChannels, readBuff, readSize, me->dataNChannel, outBuff[i]);
				}
				else
				{
					buffSize[i] = Media::LPCMConverter::Convert(af.formatId, af.bitpersample, readBuff, readSize, 1, me->dataBits, outBuff[i]);
					if (af.nChannels != me->dataNChannel)
					{
						buffSize[i] = Media::LPCMConverter::ChannelReduce(me->dataBits, af.nChannels, outBuff[i], buffSize[i], me->dataNChannel, outBuff[i]);
					}
				}
			}
			else
			{
				buffSize[i] = audsrc->ReadBlockLPCM(Data::ByteArray(outBuff[i], outBuffLeng), af);
			}
#if defined(VERBOSE)
			printf("ALSARenderer: buffSize[%d] = %llu\r\n", i, buffSize[i]);
#endif
			outSize[i] = 0;
	//		dataExist[i] = true;
			i++;
		}

		if (me->nonBlock)
		{
			while (!thread->IsStopping())
			{
				if (isFirst)
				{
					isFirst = false;
					if (me->buffTime)
					{
						i = (Int32)(me->buffTime * af.frequency / 1000);
					}
					else
					{
						i = (Int32)(af.frequency >> 1);
					}
				}
				else
				{
					i = (Int32)snd_pcm_avail_update((snd_pcm_t*)me->hand);
				}
				if (i < 0)
				{
					printf("ALSARenderer: snd_pcm_avail_update, %d %s\r\n", i, snd_strerror(i));
					snd_pcm_state_t state = ALSARenderer_GetState(me->hand);
					if (state == SND_PCM_STATE_XRUN)
					{
						err = snd_pcm_prepare((snd_pcm_t*)me->hand);
						if (err < 0)
						{
							printf("ALSARenderer: snd_pcm_prepare, %d %s\r\n", err, snd_strerror(err));
						}
						
					}
				}
				i = (Int32)(i * (IntOS)(outBitPerSample >> 3) * (IntOS)outNChannels);
				while (i > 0)
				{
					if (buffSize[nextBlock] == 0)
					{
						thread->BeginStop();
						audsrc->Stop();
						break;
					}
					if ((UIntOS)i >= buffSize[nextBlock] - outSize[nextBlock])
					{
						err = (int)snd_pcm_writei((snd_pcm_t *)me->hand, &outBuff[nextBlock][outSize[nextBlock]], (buffSize[nextBlock] - outSize[nextBlock]) / (outBitPerSample >> 3) / outNChannels);
						if (err < 0)
						{
							printf("snd_pcm_writei(%d) return %d\r\n", (Int32)((buffSize[nextBlock] - outSize[nextBlock]) / (outBitPerSample >> 3) / outNChannels), err);
						}
						i -= (Int32)(buffSize[nextBlock] - outSize[nextBlock]);

						if (me->dataConv)
						{
							readSize = audsrc->ReadBlockLPCM(Data::ByteArray(readBuff, readBuffLeng), af);
							if (af.bitpersample == me->dataBits && af.formatId == 1)
							{
								buffSize[nextBlock] = Media::LPCMConverter::ChannelReduce(me->dataBits, af.nChannels, readBuff, readSize, me->dataNChannel, outBuff[nextBlock]);
							}
							else
							{
								buffSize[nextBlock] = Media::LPCMConverter::Convert(af.formatId, af.bitpersample, readBuff, readSize, 1, me->dataBits, outBuff[nextBlock]);
								if (af.nChannels != me->dataNChannel)
								{
									buffSize[nextBlock] = Media::LPCMConverter::ChannelReduce(me->dataBits, af.nChannels, outBuff[nextBlock], buffSize[nextBlock], me->dataNChannel, outBuff[nextBlock]);
								}
							}
						}
						else
						{
							buffSize[nextBlock] = audsrc->ReadBlockLPCM(Data::ByteArray(outBuff[nextBlock], outBuffLeng), af);
						}
#if defined(VERBOSE)
						printf("ALSARenderer: buffSize[%d] = %llu\r\n", (Int32)nextBlock, buffSize[nextBlock]);
#endif
						outSize[nextBlock] = 0;
		//				dataExist[nextBlock] = true;

						nextBlock = (nextBlock + 1) & 1;
					}
					else
					{
						snd_pcm_writei((snd_pcm_t *)me->hand, &outBuff[nextBlock][outSize[nextBlock]], (UInt32)i / (outBitPerSample >> 3) / outNChannels);
		//				printf("snd_pcm_writei(%d) return %d\r\n", (Int32)(i / (outBitPerSample >> 3) / outNChannels), (Int32)ret);
						outSize[nextBlock] += (UInt32)i;
						i = 0;
						break;
					}
				}

				thisT = GetCurrTime(me->hand);
				if (thisT.NotZero())
				{
					if (lastT > thisT)
					{
			//			waveOutReset((HWAVEOUT)me->hwo);
			//			waveOutRestart((HWAVEOUT)me->hwo);
						lastT = thisT = GetCurrTime(me->hand);
						refStart = thisT - audsrc->GetCurrTime();
					}
					else
					{
						clk->Start(thisT - refStart);
						lastT = thisT;
					}
				}
				else
				{
					lastT = thisT;
				}
				
				thread->Wait(1000);
			}
		}
		else
		{
			while (!thread->IsStopping())
			{
				if (buffSize[nextBlock] == 0)
				{
					thread->BeginStop();
					audsrc->Stop();
					break;
				}
				snd_pcm_writei((snd_pcm_t *)me->hand, &outBuff[nextBlock][outSize[nextBlock]], (buffSize[nextBlock] - outSize[nextBlock]) / (outBitPerSample >> 3) / outNChannels);
	//			printf("snd_pcm_writei(%d) return %d\r\n", (Int32)((buffSize[nextBlock] - outSize[nextBlock]) / (outBitPerSample >> 3) / outNChannels), (Int32)ret);
				i -= (Int32)(buffSize[nextBlock] - outSize[nextBlock]);

				if (me->dataConv)
				{
					readSize = audsrc->ReadBlockLPCM(Data::ByteArray(readBuff, readBuffLeng), af);
					if (af.bitpersample == me->dataBits && af.formatId == 1)
					{
						buffSize[nextBlock] = Media::LPCMConverter::ChannelReduce(me->dataBits, af.nChannels, readBuff, readSize, me->dataNChannel, outBuff[nextBlock]);
					}
					else
					{
						buffSize[nextBlock] = Media::LPCMConverter::Convert(af.formatId, af.bitpersample, readBuff, readSize, 1, me->dataBits, outBuff[nextBlock]);
						if (af.nChannels != me->dataNChannel)
						{
							buffSize[nextBlock] = Media::LPCMConverter::ChannelReduce(me->dataBits, af.nChannels, outBuff[nextBlock], buffSize[nextBlock], me->dataNChannel, outBuff[nextBlock]);
						}
					}
				}
				else
				{
					buffSize[nextBlock] = audsrc->ReadBlockLPCM(Data::ByteArray(outBuff[nextBlock], outBuffLeng), af);
				}
#if defined(VERBOSE)
				printf("ALSARenderer: buffSize[%d] = %llu\r\n", (Int32)nextBlock, buffSize[nextBlock]);
#endif
				outSize[nextBlock] = 0;
	//				dataExist[nextBlock] = true;

				nextBlock = (nextBlock + 1) & 1;
			}
		}
		snd_pcm_drop((snd_pcm_t*)me->hand);
		snd_pcm_reset((snd_pcm_t*)me->hand);

		i = 2;
		while (i-- > 0)
		{
			MemFree(outBuff[i]);
		}

		if (readBuff)
		{
			MemFree(readBuff);
			readBuff = 0;
		}
	}
}

Data::Duration Media::ALSARenderer::GetCurrTime(void *hand)
{
	Data::Duration ret = 0;
	Int32 err;
	snd_pcm_status_t *status;
	snd_pcm_status_alloca(&status);
	err = snd_pcm_status((snd_pcm_t*)hand, status);
	if (err < 0)
	{
		printf("ALSARenderer: snd_pcm_status, %d\r\n", err);
	}
	else
	{
		snd_timestamp_t tscurr;
		snd_timestamp_t tsstart;
		snd_pcm_status_get_tstamp(status, &tscurr);
		snd_pcm_status_get_trigger_tstamp(status, &tsstart);
		ret = Data::Duration::FromSecNS(tscurr.tv_sec, (UInt32)tscurr.tv_usec * 1000);
	}
	return ret;
}

Bool Media::ALSARenderer::SetHWParams(NN<Media::AudioSource> audsrc, void *h)
{
	snd_pcm_hw_params_t *params;
	snd_pcm_t *hand = (snd_pcm_t*)h;
	snd_pcm_format_t sndFmt = SND_PCM_FORMAT_U8;
	Media::AudioFormat fmt;

	audsrc->GetFormat(fmt);
	if (fmt.formatId == 1)
	{
		switch (fmt.bitpersample)
		{
		case 8:
			sndFmt = SND_PCM_FORMAT_U8;
			break;
		case 16:
			sndFmt = SND_PCM_FORMAT_S16_LE;
			break;
		case 24:
			sndFmt = SND_PCM_FORMAT_S24_3LE;
			break;
		case 32:
			sndFmt = SND_PCM_FORMAT_S32_LE;
			break;
		default:
			return false;
		}
	}
	else if (fmt.formatId == 3)
	{
		switch (fmt.bitpersample)
		{
		case 32:
			sndFmt = SND_PCM_FORMAT_FLOAT_LE;
			break;
		default:
			return false;
		}
	}
	this->dataNChannel = fmt.nChannels;
	
	int err;
	err = snd_pcm_hw_params_malloc(&params);
	if (err < 0)
	{
		printf("ALSARenderer: snd_pcm_hw_params_malloc, err = %d\r\n", err);
		return false;
	}
	err = snd_pcm_hw_params_any(hand, params);
	if (err < 0)
	{
		printf("ALSARenderer: snd_pcm_hw_params_any, err = %d\r\n", err);
		snd_pcm_hw_params_free(params);
		return false;
	}
	err = snd_pcm_hw_params_set_access(hand, params, SND_PCM_ACCESS_RW_INTERLEAVED);
	if (err < 0)
	{
		printf("ALSARenderer: snd_pcm_hw_params_set_access, err = %d\r\n", err);
		snd_pcm_hw_params_free(params);
		return false;
	}
	UInt32 rrate = fmt.frequency;
	err = snd_pcm_hw_params_set_rate_near(hand, params, &rrate, 0);
	if (err < 0)
	{
		printf("ALSARenderer: snd_pcm_hw_params_set_rate_near, err = %d\r\n", err);
		snd_pcm_hw_params_free(params);
		return false;
	}
	if (rrate != fmt.frequency)
	{
		printf("ALSARenderer: Sample rate conversion required: %d -> %d\r\n", fmt.frequency, rrate);
		fmt.bitRate = fmt.bitRate * rrate / fmt.frequency;
		fmt.frequency = rrate;
		this->resampleFreq = rrate;
	}
	this->dataBits = fmt.bitpersample;
	err = snd_pcm_hw_params_set_format(hand, params, sndFmt);
	if (err < 0)
	{
		if (snd_pcm_hw_params_set_format(hand, params, SND_PCM_FORMAT_S16_LE) >= 0)
		{
			this->dataConv = true;
			this->dataBits = 16;
		}
		else if (snd_pcm_hw_params_set_format(hand, params, SND_PCM_FORMAT_S32_LE) >= 0)
		{
			this->dataConv = true;
			this->dataBits = 32;
		}
		else if (snd_pcm_hw_params_set_format(hand, params, SND_PCM_FORMAT_S24_LE) >= 0)
		{
			this->dataConv = true;
			this->dataBits = 24;
		}
		else
		{
			printf("ALSARenderer: snd_pcm_hw_params_set_format(%d), err = %d (%s)\r\n", sndFmt, err, snd_strerror(err));
			snd_pcm_hw_params_free(params);
			return false;
		}
		printf("ALSARenderer: Data Convert required, bit count = %d > %d\r\n", fmt.bitpersample, this->dataBits);
	}
	err = snd_pcm_hw_params_set_channels(hand, params, fmt.nChannels);
	if (err < 0)
	{
		if (fmt.nChannels > 2)
		{
			err = snd_pcm_hw_params_set_channels(hand, params, 2);
			if (err < 0)
			{
				printf("ALSARenderer: snd_pcm_hw_params_set_channels (%d), err = %d %s\r\n", fmt.nChannels, err, snd_strerror(err));
				snd_pcm_hw_params_free(params);
				return false;
			}
			else
			{
				printf("ALSARenderer: Data Convert required, NChannel = %d > %d\r\n", fmt.nChannels, 2);
				this->dataConv = true;
				this->dataNChannel = 2;
			}
		}
		else
		{
			printf("ALSARenderer: snd_pcm_hw_params_set_channels (%d), err = %d %s\r\n", fmt.nChannels, err, snd_strerror(err));
			snd_pcm_hw_params_free(params);
			return false;
		}
	}
	if (this->buffTime)
	{
		snd_pcm_uframes_t usize = (this->buffTime * fmt.frequency / 1000);
		err = snd_pcm_hw_params_set_buffer_size_near(hand, params, &usize);
		if (err < 0)
		{
			printf("ALSARenderer: snd_pcm_hw_params_set_buffer_size_near, err = %d\r\n", err);
		}
		usize = usize >> 1;
		err = snd_pcm_hw_params_set_period_size_near(hand, params, &usize, 0);
		if (err < 0)
		{
			printf("ALSARenderer: snd_pcm_hw_params_set_period_size_near, err = %d\r\n", err);
		}
	}

	err = snd_pcm_hw_params(hand, params);
	if (err < 0)
	{
		printf("ALSARenderer: snd_pcm_hw_params, err = %d (%s)\r\n", err, snd_strerror(err));
		snd_pcm_hw_params_free(params);
		return false;
	}
//	snd_pcm_hw_params_free(params);
	return true;
}

UIntOS Media::ALSARenderer::GetDeviceCount()
{
	Int32 card = -1;
	UIntOS count = 0;
	card = -1;
	while (snd_card_next(&card) >= 0 && card >= 0)
	{
		count++;
	}
	return count;
}

UnsafeArrayOpt<UTF8Char> Media::ALSARenderer::GetDeviceName(UnsafeArray<UTF8Char> buff, UIntOS devNo)
{
	snd_ctl_t *handle;
	snd_ctl_card_info_t *info;
	Int32 card = -1;
	UnsafeArrayOpt<UTF8Char> ret;
	char name[32];
	const char *cardName;
	card = -1;
	snd_ctl_card_info_alloca(&info);
	while (snd_card_next(&card) >= 0 && card >= 0)
	{
		if (devNo <= 0)
		{
			sprintf(name, "hw:%d", card);
			if (snd_ctl_open(&handle, name, 0) < 0)
			{
				return nullptr;
			}
			if (snd_ctl_card_info(handle, info) < 0)
			{
				snd_ctl_close(handle);
				return nullptr;
			}
			cardName = snd_ctl_card_info_get_name(info);
			if (cardName)
			{
				ret = Text::StrConcat(buff, (const UTF8Char*)cardName);
			}
			else
			{
				ret = nullptr;
			}
			
			snd_ctl_close(handle);
			return ret;
		}
		else
		{
			devNo--;
		}
	}
	return nullptr;
}

void Media::ALSARenderer::OnEvent()
{
	this->thread.Notify();
}

Media::ALSARenderer::ALSARenderer(UnsafeArrayOpt<const UTF8Char> devName) : thread(PlayThread, this, CSTR("ALSARenderer"))
{
	UnsafeArray<const UTF8Char> nndevName;
	if (!devName.SetTo(nndevName))
	{
		this->devName = nullptr;
		NN<IO::ConfigFile> cfg;
		if (IO::WSConfigFile::Parse(CSTR("/etc/asound.conf")).SetTo(cfg))
		{
			NN<Text::String> s;
			if (cfg->GetValue(CSTR("defaults.pcm.card")).SetTo(s))
			{
				UTF8Char sbuff[32];
				UnsafeArray<UTF8Char> sptr;
				sptr = s->ConcatTo(Text::StrConcatC(sbuff, UTF8STRC("hw:")));
				this->devName = Text::StrCopyNewC(sbuff, (UIntOS)(sptr - sbuff));
			}
			cfg.Delete();
		}
		if (this->devName.IsNull())
		{
			this->devName = Text::StrCopyNewC(UTF8STRC("hw:0"));
		}
	}
	else
	{
		this->devName = Text::StrCopyNew(nndevName);
	}
	this->audsrc = nullptr;
	this->resampler = nullptr;
	this->endHdlr = 0;
	this->buffTime = 500;
	this->hand = 0;
	this->nonBlock = false;
	this->dataConv = false;
	this->dataBits = 0;
	this->dataNChannel = 0;
}

Media::ALSARenderer::~ALSARenderer()
{
	if (this->audsrc.NotNull())
	{
		BindAudio(nullptr);
	}
	SDEL_TEXT(this->devName);
}

Bool Media::ALSARenderer::IsError()
{
	return false;
}

Bool Media::ALSARenderer::BindAudio(Optional<Media::AudioSource> audsrc)
{
	Media::AudioFormat fmt;
	if (this->thread.IsRunning())
	{
		Stop();
	}
	if (this->audsrc.NotNull())
	{
		snd_pcm_close((snd_pcm_t*)this->hand);
		this->audsrc = nullptr;
		this->resampler.Delete();
		this->hand = 0;
	}
	NN<Media::AudioSource> asrc;
	if (!audsrc.SetTo(asrc))
		return false;

	asrc->GetFormat(fmt);
	if (fmt.formatId != 1 && fmt.formatId != 3)
	{
		return false;
	}

	this->resampleFreq = 0;
	this->dataConv = false;
	this->dataBits = 16;
	this->dataNChannel = 2;
	
	snd_pcm_t *hand;
	snd_pcm_sw_params_t *swparams;
	int err;
//	Char *cdevName;
	Char cbuff[256];

	UnsafeArray<const UTF8Char> nndevName;
	if (this->devName.SetTo(nndevName))
	{
		if (Text::StrStartsWith(nndevName, (const UTF8Char*)"hw:"))
		{
			Text::StrConcat((UTF8Char*)cbuff, nndevName);
		}
		else
		{
			Bool found = false;
			snd_ctl_t *handle;
			snd_ctl_card_info_t *info;
			Int32 card = -1;
			const char *cardName;
			card = -1;
			snd_ctl_card_info_alloca(&info);
			while (snd_card_next(&card) >= 0 && card >= 0)
			{
				sprintf(cbuff, "hw:%d", card);
				if (snd_ctl_open(&handle, cbuff, 0) < 0)
				{
					
				}
				else if (snd_ctl_card_info(handle, info) < 0)
				{
					snd_ctl_close(handle);
				}
				else
				{
					cardName = snd_ctl_card_info_get_name(info);
					if (cardName)
					{
						if (Text::StrEquals((const UTF8Char*)cardName, nndevName))
						{
							found = true;
						}
					}
					snd_ctl_close(handle);

				}
				if (found)
				{
					break;
				}
			}
		}
	}
	int mode = 0;
	if (this->nonBlock)
	{
		mode = SND_PCM_NONBLOCK;
	}
	err = snd_pcm_open(&hand, cbuff, SND_PCM_STREAM_PLAYBACK, mode);
	if (err < 0)
	{
		printf("ALSARenderer: snd_pcm_open(%s), err = %d %s, try default\r\n", cbuff, err, snd_strerror(err));
		err = snd_pcm_open(&hand, "default", SND_PCM_STREAM_PLAYBACK, mode);
		if (err < 0)
		{
			printf("ALSARenderer: snd_pcm_open(default), err = %d %s\r\n", err, snd_strerror(err));
			return false;
		}
	}
	if (!this->SetHWParams(asrc, hand))
	{
		snd_pcm_close(hand);
		return false;
	}

	err = snd_pcm_sw_params_malloc(&swparams);
	if (err < 0)
	{
		printf("ALSARenderer: snd_pcm_sw_params_malloc, err = %d\r\n", err);
		snd_pcm_close(hand);
		return false;
	}

	err = snd_pcm_sw_params_current(hand, swparams);
	if (err < 0)
	{
		printf("ALSARenderer: snd_pcm_sw_params_current, err = %d\r\n", err);
		snd_pcm_sw_params_free(swparams);
		snd_pcm_close(hand);
		return false;
	}
	err = snd_pcm_sw_params_set_avail_min(hand, swparams, (this->buffTime * fmt.frequency / 2000));
	if (err < 0)
	{
		printf("ALSARenderer: snd_pcm_sw_params_set_avail_min, err = %d\r\n", err);
		snd_pcm_sw_params_free(swparams);
		snd_pcm_close(hand);
		return false;
	}
	err = snd_pcm_sw_params(hand, swparams);
	if (err < 0)
	{
		printf("ALSARenderer: snd_sw_params_current, err = %d\r\n", err);
		snd_pcm_sw_params_free(swparams);
		snd_pcm_close(hand);
		return false;
	}

	this->hand = hand;
	if (this->resampleFreq != 0)
	{
		NEW_CLASSOPT(this->resampler, Media::SOXRFilter(asrc, this->resampleFreq));
		this->audsrc = this->resampler;
	}
	else
	{
		this->audsrc = audsrc;
	}
#ifdef VERBOSE
	NN<Media::AudioSource> audSrc;
	if (this->audsrc.SetTo(audSrc))
	{
		printf("ALSARenderer: Audio Source chain:\n");
		audSrc->PrintStreamChain();
	}
#endif
	return true;
}

void Media::ALSARenderer::AudioInit(Optional<Media::RefClock> clk)
{
	if (this->thread.IsRunning())
		return;
	if (this->audsrc.IsNull())
		return;
	this->clk = clk;
}

void Media::ALSARenderer::Start()
{
	if (this->thread.IsRunning())
		return;
	if (this->audsrc.IsNull())
		return;
	this->thread.Start();
}

void Media::ALSARenderer::Stop()
{
	if (!this->thread.IsRunning())
		return;
	this->thread.BeginStop();
	NN<Media::AudioSource> audsrc;
	if (this->audsrc.SetTo(audsrc))
	{
		audsrc->Stop();
	}
	this->thread.WaitForEnd();
}

Bool Media::ALSARenderer::IsPlaying()
{
	return this->thread.IsRunning();
}

void Media::ALSARenderer::SetEndNotify(EndNotifier endHdlr, AnyType endHdlrObj)
{
	this->endHdlr = endHdlr;
	this->endHdlrObj = endHdlrObj;
}

Int32 Media::ALSARenderer::GetDeviceVolume()
{
/*	HMIXER hMxr;
	Int32 vol = -1;
	if (mixerOpen(&hMxr, 0, 0, 0, MIXER_OBJECTF_MIXER) != MMSYSERR_NOERROR)
	{
		hMxr = 0;
	}
	else
	{
		MIXERLINE ml;
		MIXERLINECONTROLS mlc;
		MIXERCONTROL mc;
		MIXERCONTROLDETAILS mcd;
		ZeroMemory(&mlc, sizeof(mlc));
		ZeroMemory(&ml, sizeof(ml));
		ml.cbStruct = sizeof(ml);
		ml.dwComponentType = MIXERLINE_COMPONENTTYPE_DST_SPEAKERS;
		if (mixerGetLineInfo((HMIXEROBJ)hMxr, &ml, MIXER_GETLINEINFOF_COMPONENTTYPE) == MMSYSERR_NOERROR)
		{
			mlc.cbStruct = sizeof(mlc);
			mlc.dwLineID = ml.dwLineID;
			mlc.dwControlType = MIXERCONTROL_CONTROLTYPE_VOLUME;
			mlc.cControls = 1;
			mlc.cbmxctrl = sizeof(mc);
		    mlc.pamxctrl = &mc;
			mc.cbStruct = sizeof(mc);
			if (mixerGetLineControls((HMIXEROBJ)hMxr, &mlc, MIXER_GETLINECONTROLSF_ONEBYTYPE) == MMSYSERR_NOERROR)
			{
				mcd.cbStruct = sizeof(mcd);
				mcd.dwControlID = mc.dwControlID;
				mcd.cChannels = 1;
				mcd.hwndOwner = 0;
				mcd.cbDetails = sizeof(vol);
				mcd.paDetails = &vol;
				mixerGetControlDetails((HMIXEROBJ)hMxr, &mcd, MIXER_OBJECTF_HMIXER);
			}
		}
		mixerClose(hMxr);
	}
	return vol;*/
	return 0;
}

void Media::ALSARenderer::SetDeviceVolume(Int32 volume)
{
/*	HMIXER hMxr;
	if (volume > 65535)
		volume = 65535;
	if (mixerOpen(&hMxr, 0, 0, 0, MIXER_OBJECTF_MIXER) != MMSYSERR_NOERROR)
	{
		hMxr = 0;
	}
	else
	{
		MIXERLINE ml;
		MIXERLINECONTROLS mlc;
		MIXERCONTROL mc;
		MIXERCONTROLDETAILS mcd;
		ZeroMemory(&mlc, sizeof(mlc));
		ZeroMemory(&ml, sizeof(ml));
		ml.cbStruct = sizeof(ml);
		ml.dwComponentType = MIXERLINE_COMPONENTTYPE_DST_SPEAKERS;
		if (mixerGetLineInfo((HMIXEROBJ)hMxr, &ml, MIXER_GETLINEINFOF_COMPONENTTYPE) == MMSYSERR_NOERROR)
		{
			mlc.cbStruct = sizeof(mlc);
			mlc.dwLineID = ml.dwLineID;
			mlc.dwControlType = MIXERCONTROL_CONTROLTYPE_VOLUME;
			mlc.cControls = 1;
			mlc.cbmxctrl = sizeof(mc);
		    mlc.pamxctrl = &mc;
			mc.cbStruct = sizeof(mc);
			if (mixerGetLineControls((HMIXEROBJ)hMxr, &mlc, MIXER_GETLINECONTROLSF_ONEBYTYPE) == MMSYSERR_NOERROR)
			{
				mcd.cbStruct = sizeof(mcd);
				mcd.dwControlID = mc.dwControlID;
				mcd.cChannels = 1;
				mcd.hwndOwner = 0;
				mcd.cbDetails = sizeof(volume);
				mcd.paDetails = &volume;
				mixerSetControlDetails((HMIXEROBJ)hMxr, &mcd, MIXER_OBJECTF_HMIXER);
			}
		}
		mixerClose(hMxr);
	}*/
}

void Media::ALSARenderer::SetBufferTime(UInt32 ms)
{
	NN<Media::AudioSource> audsrc;
	this->buffTime = ms;
	if (!this->thread.IsRunning() && this->hand && this->audsrc.SetTo(audsrc))
	{
		this->SetHWParams(audsrc, this->hand);
	}
}
