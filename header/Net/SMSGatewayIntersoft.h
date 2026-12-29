#ifndef _SM_NET_SMSGATEWAYINTERSOFT
#define _SM_NET_SMSGATEWAYINTERSOFT
#include "IO/LogTool.h"
#include "IO/SMSGateway.h"
#include "Net/SSLEngine.h"
#include "Text/EncodingFactory.h"
#include "Text/String.h"

namespace Net
{
	class SMSGatewayIntersoft : public IO::SMSGateway
	{
	private:
		Optional<IO::LogTool> log;
		NN<Net::SocketFactory> sockf;
		Optional<Net::SSLEngine> ssl;
		NN<Text::EncodingFactory> encFact;
		Optional<Text::String> userName;
		Optional<Text::String> password;
	public:
		SMSGatewayIntersoft(NN<Net::SocketFactory> sockf, Optional<Net::SSLEngine> ssl, NN<Text::EncodingFactory> encFact, Optional<IO::LogTool> log);
		virtual ~SMSGatewayIntersoft();

		virtual Bool IsTargetValid(Text::CStringNZ targetNum);
		virtual Bool SendSMS(Text::CStringNZ targetNum, Text::CStringNZ msg);

		void SetAccount(Text::CStringNZ userName, Text::CStringNZ password);
		Bool SendSMS(Text::CStringNZ userName, Text::CStringNZ password, Text::CStringNZ targetNum, Text::CStringNZ msg);
	};
}
#endif
