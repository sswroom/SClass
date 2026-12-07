#ifndef _SM_MEDIA_AUDIOSOURCE
#define _SM_MEDIA_AUDIOSOURCE
#include "Data/ByteArray.h"
#include "Media/AudioFormat.h"
#include "Media/MediaSource.h"
#include "Sync/Event.h"

namespace Media
{
	class AudioSource : public MediaSource
	{
	public:
		virtual UnsafeArrayOpt<UTF8Char> GetSourceName(UnsafeArray<UTF8Char> buff) = 0;
		virtual Bool CanSeek() = 0;
		virtual Data::Duration GetStreamTime() = 0;
		virtual Data::Duration SeekToTime(Data::Duration time) = 0;
		virtual Bool TrimStream(UInt32 trimTimeStart, UInt32 trimTimeEnd, OptOut<Int32> syncTime) = 0;

		virtual void GetFormat(NN<AudioFormat> format) = 0;

		virtual Bool Start(Optional<Sync::Event> evt, UIntOS blkSize) = 0;
		virtual void Stop() = 0;
		virtual UIntOS ReadBlock(Data::ByteArray blk) = 0; //ret actual block size
		virtual UIntOS GetMinBlockSize() = 0;
		virtual Data::Duration GetCurrTime() = 0;
		virtual Bool IsEnd() = 0;
		virtual void PrintStreamChain() const = 0;
		virtual MediaType GetMediaType();

		virtual Bool SupportSampleRead();
		virtual UIntOS ReadSample(UInt64 sampleOfst, UIntOS sampleCount, Data::ByteArray buff);
		virtual Int64 GetSampleCount(); // -1 = infinity

		UIntOS ReadBlockLPCM(Data::ByteArray blk, NN<const AudioFormat> format);
	};
}
#endif
