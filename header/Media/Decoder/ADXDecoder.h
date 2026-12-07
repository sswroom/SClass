#ifndef _SM_MEDIA_DECODER_ADXDECODER
#define _SM_MEDIA_DECODER_ADXDECODER
#include "Data/ByteBuffer.h"
#include "Media/Decoder/ADecoderBase.h"

namespace Media
{
	namespace Decoder
	{
		class ADXDecoder : public Media::Decoder::ADecoderBase
		{
		private:
			Int32 nChannels;
			Int64 adxSample1[2];
			Int64 adxSample2[2];

			Data::ByteBuffer readBuff;
			UIntOS sourceDataOfst;
			UIntOS sourceDataSize;
			Optional<Sync::Event> readEvt;

			Data::ByteArrayR ReadSource(UIntOS readSize);
		public:
			ADXDecoder(NN<AudioSource> sourceAudio);
			virtual ~ADXDecoder();

			virtual void GetFormat(NN<AudioFormat> format);

			virtual Data::Duration SeekToTime(Data::Duration time);
			virtual Bool Start(Optional<Sync::Event> evt, UIntOS blkSize);
			virtual void Stop();
			virtual UIntOS ReadBlock(Data::ByteArray blk); //ret actual block size
			virtual UIntOS GetMinBlockSize();
			virtual void PrintStreamChain() const;

		private:
			void Convert(Data::ByteArrayR src, Data::ByteArray dest, Int32 sampleByte, Int32 channel);
		};
	}
}
#endif
