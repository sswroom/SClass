#ifndef _SM_NET_MQTTCONN
#define _SM_NET_MQTTCONN
#include "AnyType.h"
#include "Data/ArrayListNN.hpp"
#include "Data/ByteArray.h"
#include "Data/CallbackStorage.h"
#include "IO/ProtoHdlr/ProtoMQTTHandler.h"
#include "Net/SSLEngine.h"
#include "Net/TCPClient.h"
#include "Sync/Event.h"
#include "Sync/Mutex.h"
#include "Text/CString.h"

namespace Net
{
	class MQTTConn : public IO::ProtocolHandler::DataListener
	{
	public:
		typedef enum
		{
			CS_TIMEDOUT = -1,
			CS_ACCEPTED = 0,
			CS_VERERR = 1,
			CS_CLIENTID_ERR = 2,
			CS_SVR_UNAVAIL = 3,
			CS_BAD_LOGIN = 4,
			CS_NOT_AUTH = 5
		} ConnectStatus;

		typedef struct
		{
			UInt8 packetType;
			UIntOS size;
			UInt8 content[1];
		} PacketInfo;

		typedef void (CALLBACKFUNC PublishMessageHdlr)(AnyType userObj, Text::CStringNN topic, const Data::ByteArrayR &buff);
		typedef void (CALLBACKFUNC DisconnectHdlr)(AnyType userObj);
	private:
		IO::ProtoHdlr::ProtoMQTTHandler protoHdlr;
		Optional<IO::Stream> stm;
		AnyType cliData;
		Bool recvRunning;
		Bool recvStarted;

		Data::ArrayListObj<Data::CallbackStorage<PublishMessageHdlr>> hdlrList;
		Data::CallbackStorage<DisconnectHdlr> discHdlr;

		Data::ArrayListNN<PacketInfo> packetList;
		Sync::Mutex packetMut;
		Sync::Event packetEvt;
		Sync::Mutex cliMut;
		UInt64 totalUpload;
		UInt64 totalDownload;

		virtual void DataParsed(NN<IO::Stream> stm, AnyType stmObj, Int32 cmdType, Int32 seqId, UnsafeArray<const UInt8> cmd, UIntOS cmdSize);
		virtual void DataSkipped(NN<IO::Stream> stm, AnyType stmObj, UnsafeArray<const UInt8> buff, UIntOS buffSize);
		static UInt32 __stdcall RecvThread(AnyType userObj);

		void OnPublishMessage(Text::CStringNN topic, UnsafeArray<const UInt8> message, UIntOS msgSize);
		Optional<PacketInfo> GetNextPacket(UInt8 packetType, Data::Duration timeout);
		Bool SendPacket(UnsafeArray<const UInt8> packet, UIntOS packetSize);

		void InitStream(NN<IO::Stream> stm);
	public:
		MQTTConn(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Text::CStringZ host, UInt16 port, DisconnectHdlr discHdlr, AnyType discHdlrObj, Data::Duration timeout);
		MQTTConn(NN<IO::Stream> stm, DisconnectHdlr discHdlr, AnyType discHdlrObj);
		virtual ~MQTTConn();

		void HandlePublishMessage(PublishMessageHdlr hdlr, AnyType userObj);
		Bool IsError();

		Bool SendConnect(UInt8 protoVer, UInt16 keepAliveS, Text::CStringNZ clientId, Text::CStringOptNZ userName, Text::CStringOptNZ password);
		Bool SendPublish(Text::CStringNZ topic, Text::CStringNZ message, Bool dup, UInt8 qos, Bool retain);
		Bool SendPubAck(UInt16 packetId);
		Bool SendPubRec(UInt16 packetId);
		Bool SendPubRel(UInt16 packetId);
		Bool SendPubComp(UInt16 packetId);
		Bool SendSubscribe(UInt16 packetId, Text::CStringNZ topic);
		Bool SendPing();
		Bool SendDisconnect();

		ConnectStatus WaitConnAck(Data::Duration timeout);
		UInt8 WaitSubAck(UInt16 packetId, Data::Duration timeout); //0x80 = failure
		void ClearPackets();

		UInt64 GetTotalUpload();
		UInt64 GetTotalDownload();

		static Bool PublishMessage(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Text::CStringNN host, UInt16 port, Text::CString username, Text::CString password, Text::CStringNN topic, Text::CStringNN message, Data::Duration timeout);
	};
}
#endif
