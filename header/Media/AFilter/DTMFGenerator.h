#ifndef _SM_MEDIA_AFILTER_DTMFGENERATOR
#define _SM_MEDIA_AFILTER_DTMFGENERATOR
#include "Media/AudioFilter.h"
#include "Sync/Mutex.h"
#include "Text/String.h"

namespace Media
{
	namespace AFilter
	{
		class DTMFGenerator : public AudioFilter
		{
		protected:
			AudioFormat format;

			Double freq1Curr;
			Double freq1Step;
			Double freq2Curr;
			Double freq2Step;
			Double vol;

			Sync::Mutex tonesMut;
			UInt32 tonesSignalSamples;
			UInt32 tonesBreakSamples;
			Double tonesVol;
			UInt32 tonesCurrSample;
			Optional<Text::String> tonesVals;
			
		public:
			DTMFGenerator(NN<AudioSource> sourceAudio);
			virtual ~DTMFGenerator();

			virtual void GetFormat(NN<AudioFormat> format);
			virtual UIntOS ReadBlock(Data::ByteArray blk); //ret actual block size
			virtual void PrintStreamChain() const;

			void SetTone(UTF8Char tone); // 0-9, *#, ABCD
			void SetVolume(Double vol);

			Bool GenTones(UInt32 signalTime, UInt32 breakTime, Double vol, UnsafeArray<const UTF8Char> tones);
		};
	}
}
#endif
