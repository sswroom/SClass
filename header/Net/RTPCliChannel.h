#ifndef _SM_NET_RTPCLICHANNEL
#define _SM_NET_RTPCLICHANNEL
#include "AnyType.h"
#include "Data/ArrayListStringNN.h"
#include "Data/FastMapNN.hpp"
#include "Media/AudioSource.h"
#include "Media/MediaSource.h"
#include "Media/VideoSource.h"
#include "Net/RTPController.h"
#include "Net/UDPServer.h"
#include "Sync/Mutex.h"

namespace Net
{
	class RTPPayloadHandler;

	class RTPCliChannel
	{
	private:
		typedef struct
		{
			UInt32 seqNum;
			Int32 payloadType;
			UInt32 ts;
			UInt8 *buff;
			UIntOS dataSize;
		} PacketBuff;

		struct ChannelData
		{
			Int32 useCnt;

			NN<Net::UDPServer> rtpUDP;
			NN<Net::UDPServer> rtcpUDP;
			AnyType userData;
			Optional<Text::String> controlURL;
			UInt32 lastSSRC;
			UInt32 lastSeqNumHi;
			UInt32 lastSeqNumLo;
			Data::FastMapNN<Int32, Net::RTPPayloadHandler> payloadMap;
			Media::MediaType mediaType;
			NN<Net::SocketFactory> sockf;

			UIntOS threadCnt;
			UIntOS buffCnt;

			Sync::Mutex packMut;
			PacketBuff *packBuff; 
			UIntOS packCnt;

			Optional<Net::RTPController> playCtrl;

			Bool playing;
			Bool playToStop;
			Sync::Event playEvt;
		};

	private:
		NN<ChannelData> chData;

	private:
		static void __stdcall PacketHdlr(NN<const Net::SocketUtil::AddressInfo> addr, UInt16 port, Data::ByteArrayR data, AnyType userData);
		static void __stdcall PacketCtrlHdlr(NN<const Net::SocketUtil::AddressInfo> addr, UInt16 port, Data::ByteArrayR data, AnyType userData);
		static UInt32 __stdcall PlayThread(AnyType userObj);

	private:
		void SetControlURL(Text::CStringNN url);
		void SetPlayControl(NN<Net::RTPController> playCtrl);

		RTPCliChannel(NN<Net::SocketFactory> sockf, UInt16 port, NN<IO::LogTool> log);
		RTPCliChannel(NN<RTPCliChannel> ch);
	public:
		~RTPCliChannel();

		UInt16 GetPort();
		UnsafeArray<UTF8Char> GetTransportDesc(UnsafeArray<UTF8Char> sbuff);
		Optional<Text::String> GetControlURL();
		Media::MediaType GetMediaType();
		void SetMediaType(Media::MediaType mediaType);
		Optional<Media::VideoSource> GetVideo(UIntOS index);
		Optional<Media::AudioSource> GetAudio(UIntOS index);
		Optional<Media::VideoSource> CreateShadowVideo(UIntOS index);
		Optional<Media::AudioSource> CreateShadowAudio(UIntOS index);

		AnyType GetUserData();
		void SetUserData(AnyType userData);

		Bool StartPlay();
		Bool StopPlay();
		Bool IsRunning();

		Bool MapPayloadType(Int32 payloadType, Text::CStringNN typ, UInt32 freq, UInt32 nChannel);
		Bool SetPayloadFormat(Int32 paylodType, UnsafeArray<const UTF8Char> format);

		static NN<RTPCliChannel> CreateChannel(NN<Net::SocketFactory> sockf, NN<Data::ArrayListStringNN> sdpDesc, Text::CStringNN ctrlURL, NN<Net::RTPController> playCtrl, NN<IO::LogTool> log);
	};
}
#endif
