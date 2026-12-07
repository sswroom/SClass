#ifndef _SM_MEDIA_AFILTER_AUDIOCAPTUREFILTER
#define _SM_MEDIA_AFILTER_AUDIOCAPTUREFILTER
#include "AnyType.h"
#include "IO/FileStream.h"
#include "Media/AudioFilter.h"
#include "Sync/Event.h"
#include "Sync/Mutex.h"

namespace Media
{
	namespace AFilter
	{
		class AudioCaptureFilter : public AudioFilter
		{
		private:
			Optional<IO::FileStream> waveStm;
			UInt32 dataOfst;
			UInt64 dataSize;
			UInt64 fileSize;

			UnsafeArray<UInt8> readBuff;
			UIntOS readBuffSize;
			UnsafeArray<UInt8> writeBuff;
			Sync::Mutex readMut;
			Sync::Mutex writeMut;
			Bool writing;
			Bool running;
			Bool toStop;
			Sync::Event evt;

			static UInt32 __stdcall CaptureThread(AnyType userObj);
		public:
			AudioCaptureFilter(NN<AudioSource> sourceAudio);
			virtual ~AudioCaptureFilter();

			virtual Data::Duration SeekToTime(Data::Duration time);
			virtual UIntOS ReadBlock(Data::ByteArray blk); //ret actual block size
			virtual void PrintStreamChain() const;

			Bool StartCapture(Text::CStringNN fileName);
			void StopCapture();
		};
	}
}
#endif
