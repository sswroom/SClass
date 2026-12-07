#ifndef _SM_MEDIA_AFILTER_DYNAMICVOLBOOSTER
#define _SM_MEDIA_AFILTER_DYNAMICVOLBOOSTER
#include "Media/AudioFilter.h"
#include "Sync/Mutex.h"

namespace Media
{
	namespace AFilter
	{
		class DynamicVolBooster : public AudioFilter
		{
		private:
			UInt32 soundBuffLeng;
			UnsafeArrayOpt<Int32> soundBuff;
			Int32 maxVol;
			Int32 lastVol;
			Int32 thisVol;
			UIntOS maxIndex;
			UIntOS soundIndex;
			UInt32 nChannels;
			UInt32 bitCount;
			Bool enabled;
			Double bgLevel;
			Sync::Mutex mut;
		private:
			void ResetStatus();
		public:
			DynamicVolBooster(NN<AudioSource> sourceAudio);
			virtual ~DynamicVolBooster();

			virtual void GetFormat(NN<AudioFormat> format);
			virtual Data::Duration SeekToTime(Data::Duration time);
			virtual UIntOS ReadBlock(Data::ByteArray blk); //ret actual block size
			virtual void PrintStreamChain() const;

			void SetEnabled(Bool enabled);
			void SetBGLevel(Double bgLevel);
		};
	}
}
#endif
