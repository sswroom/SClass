#ifndef _SM_MEDIA_DECODER_XADECODER
#define _SM_MEDIA_DECODER_XADECODER
#include "Data/ByteBuffer.h"
#include "Media/Decoder/ADecoderBase.h"

namespace Media
{
	namespace Decoder
	{
		class XADecoder : public Media::Decoder::ADecoderBase
		{
		private:
			Int32 nChannels;
			Int64 adxSample1[2];
			Int64 adxSample2[2];

			Data::ByteBuffer readBuff;
			UIntOS sourceDataSize;
			UIntOS sourceDataOfst;
			Optional<Sync::Event> readEvt;

			Data::ByteArrayR ReadSource(UIntOS readSize);
		public:
			XADecoder(NN<AudioSource> sourceAudio);
			virtual ~XADecoder();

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
