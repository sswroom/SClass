#ifndef _SM_NET_RTSPCLIENT
#define _SM_NET_RTSPCLIENT
#include "AnyType.h"
#include "Data/ArrayListArr.hpp"
#include "Net/RTPController.h"
#include "Net/RTPCliChannel.h"
#include "Net/SDPFile.h"
#include "Net/TCPClientFactory.h"
#include "Sync/Mutex.h"
#include "Text/String.h"

namespace Net
{
	class RTSPClient : public RTPController
	{
	private:
		struct ClientData
		{
			Int32 useCnt;

			NN<Net::TCPClientFactory> clif;
			Optional<Net::TCPClient> cli;
			Sync::Mutex cliMut;
			NN<Text::String> host;
			UInt16 port;
			Int32 nextSeq;
			Data::Duration timeout;

			Sync::Event reqEvt;
			Sync::Mutex reqMut;
			UInt8 *reqReply;
			UIntOS reqReplySize;
			Int32 reqReplyStatus;
			Bool reqSuccess;
			Optional<Text::String> reqStrs;

			Bool threadRunning;
			Bool threadToStop;
		};
	private:
		NN<ClientData> cliData;

		static UInt32 __stdcall ControlThread(AnyType userObj);
		Int32 NextRequest();
		Bool WaitForReply();
		Bool SendData(UnsafeArray<const UInt8> buff, UIntOS buffSize);

		RTSPClient(NN<const RTSPClient> cli);
	public:
		RTSPClient(NN<Net::TCPClientFactory> clif, Text::CStringNZ host, UInt16 port, Data::Duration timeout);
		~RTSPClient();


		Bool GetOptions(Text::CStringNZ url, NN<Data::ArrayListArr<const UTF8Char>> options);
		Optional<Net::SDPFile> GetMediaInfo(Text::CStringNZ url);

		static Optional<IO::ParsedObject> ParseURL(NN<Net::TCPClientFactory> clif, Text::CStringNZ url, Data::Duration timeout, NN<IO::LogTool> log);

	private:
		UnsafeArrayOpt<UTF8Char> SetupRTP(UnsafeArray<UTF8Char> sessIdOut, Text::CStringNZ url, NN<Net::RTPCliChannel> rtpChannel);

		Bool Play(Text::CStringNZ url, Text::CStringNZ sessId);
		Bool Close(Text::CStringNZ url, Text::CStringNZ sessId);

	public:
		virtual Bool Init(NN<Net::RTPCliChannel> rtpChannel);
		virtual Bool Play(NN<Net::RTPCliChannel> rtpChannel);
		virtual Bool KeepAlive(NN<Net::RTPCliChannel> rtpChannel);
		virtual Bool StopPlay(NN<Net::RTPCliChannel> rtpChannel);
		virtual Bool Deinit(NN<Net::RTPCliChannel> rtpChannel);

		virtual NN<Net::RTPController> Clone() const;
	};
}
#endif
