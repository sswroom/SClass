#ifndef _SM_IO_DEVICE_SIM7000
#define _SM_IO_DEVICE_SIM7000
#include "IO/GSMModemController.h"
#include "Net/SocketUtil.h"
#include "Text/StringBuilderUTF8.h"

namespace IO
{
	namespace Device
	{
		class SIM7000 : public IO::GSMModemController
		{
		public:
			typedef void (CALLBACKFUNC ReceiveHandler)(AnyType userObj, UIntOS index, UInt32 ip, UInt16 port, UnsafeArray<const UInt8> buff, UIntOS buffSize);
		private:
			Sync::Event respEvt;
			Sync::Mutex dnsMut;
			Text::CStringOptNZ dnsReq;
			Net::SocketUtil::AddressInfo *dnsResp;
			Bool dnsResult;

			UIntOS connInd;
			Int32 connResult;
			Bool nextReceive;
			UIntOS recvIndex;
			UIntOS recvSize;
			UInt32 recvIP;
			UInt16 recvPort;
			ReceiveHandler recvHdlr;
			AnyType recvHdlrObj;

			static Bool __stdcall CheckATCommand(AnyType userObj, UnsafeArray<const UTF8Char> cmd, UIntOS cmdLen);
		public:
			SIM7000(NN<IO::ATCommandChannel> channel, Bool needRelease);
			virtual ~SIM7000();

			void SetReceiveHandler(ReceiveHandler recvHdlr, AnyType userObj);

			Bool SIMCOMPowerDown(); //AT+CPOWD
			Bool SIMCOMReadADC(OutParam<Int32> adc); //AT+CADC
			//AT+CFGRI
			//AT+CLTS
			//AT+CBAND
			//AT+CNBP
			//AT+CNSMOD
			//AT+CSCLK
			UnsafeArrayOpt<UTF8Char> SIMCOMGetICCID(UnsafeArray<UTF8Char> ccid); //AT+CCID
			Bool SIMCOMGetFlashDeviceType(NN<Text::StringBuilderUTF8> sb); //AT+CDEVICE
			Bool SIMCOMGetDeviceProductID(NN<Text::StringBuilderUTF8> sb); //AT+GSV
			//AT+SGPIO
			//AT+SLEDS
			//AT+CNETLIGHT
			//AT+CSGS
			//AT+CGPIO
			//AT+CBATCHK
			//AT+CNMP
			//AT+CMNB
			//AT+CPSMS
			//AT+CEDRXS
			UnsafeArrayOpt<UTF8Char> SIMCOMGetUESysInfo(UnsafeArray<UTF8Char> buff); //AT+CPSI
			UnsafeArrayOpt<UTF8Char> SIMCOMGetNetworkAPN(UnsafeArray<UTF8Char> apn); //AT+CGNAPN
			//AT+CSDP
			//AT+MCELLLOCK
			//AT+NCELLLOCK
			//AT+NBSC
			//AT+CAPNMODE
			//AT+CRRCSTATE
			//AT+CBANDCFG
			//AT+CNACT
			//AT+CEDUMP
			//AT+CNBS
			//AT+CNDS
			//AT+CENG

			Bool NetSetMultiIP(Bool multiIP); //AT+CIPMUX
			Bool NetIPStartTCP(UIntOS index, UInt32 ip, UInt16 port); //AT+CIPSTART
			Bool NetIPStartUDP(UIntOS index, UInt32 ip, UInt16 port); //AT+CIPSTART
			Bool NetIPSend(UIntOS index, UnsafeArray<const UInt8> buff, UIntOS buffSize); //AT+CIPSEND
			//AT+CIPQSEND
			//AT+CIPACK
			Bool NetCloseSocket(UIntOS index); //AT+CIPCLOSE
			//AT+CIPSHUT
			Bool NetSetLocalPortTCP(UIntOS index, UInt16 port); //AT+CLPORT
			Bool NetSetLocalPortUDP(UIntOS index, UInt16 port); //AT+CLPORT
			Bool NetSetAPN(Text::CStringNZ apn); //AT+CSTT
			Bool NetDataStart(); //AT+CIICR
			UnsafeArrayOpt<UTF8Char> NetGetIFAddr(UnsafeArray<UTF8Char> addr); //AT+CIFSR
			//AT+CIFSREX
			//AT+CIPSTATUS
			Bool NetGetDNSList(NN<Data::ArrayListNative<UInt32>> dnsList); //AT+CDNSCFG
			Bool NetDNSResolveIP(Text::CStringNZ domain, NN<Net::SocketUtil::AddressInfo> addr); //AT+CDNSGIP //////////////////////////////
			//AT+CIPHEAD
			//AT+CIPATS
			//AT+CIPSPRT
			//AT+CIPSERVER
			//AT+CIPCSGP
			Bool NetShowRemoteIP(Bool show); //AT+CIPSRIP
			//AT+CIPDPDP
			//AT+CIPMODE
			//AT+CIPCCFG
			//AT+CIPSHOWTP
			//AT+CIPUDPMODE
			//AT+CIPRXGET
			//AT+CIPRDTIMER
			//AT+CIPSGTXT
			Bool NetSetSendHex(Bool hexSend);//AT+CIPSENDHEX
			Bool NetSetOutputHex(Bool hexOutput);//AT+CIPHEXS
			//AT+CIPTKA
			Bool NetSetDisableNagle(Bool disable); //AT+CIPOPTION

			Bool NetPing(UnsafeArray<const UTF8Char> addr, OutParam<UInt32> respTime, OutParam<UInt32> ttl);//AT+CIPPING
			//AT+CIPCTL
			//AT+CIPFLT
		};		
	}
}
#endif
