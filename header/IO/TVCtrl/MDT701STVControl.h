#ifndef _SM_IO_TVCTRL_MDT701STVCONTROL
#define _SM_IO_TVCTRL_MDT701STVCONTROL
#include "AnyType.h"
#include "Data/DateTime.h"
#include "IO/Stream.h"
#include "IO/TVControl.h"
#include "Sync/Mutex.h"

#define MDT701STVCONTROL_RECVBUFFSIZE 256
namespace IO
{
	namespace TVCtrl
	{
		class MDT701STVControl : public IO::TVControl
		{
		private:
			NN<IO::Stream> stm;
			Int32 monId;
			Data::DateTime nextTime;

			Sync::Mutex mut;
			UInt8 recvBuff[MDT701STVCONTROL_RECVBUFFSIZE];
			UIntOS recvSize;
			Bool recvRunning;
			Bool recvToStop;
			Sync::Event recvEvt;

			static UInt32 __stdcall RecvThread(AnyType userObj);
			Bool SendBasicCommand(const Char *buff, UIntOS buffSize, const Char *cmdReply, UIntOS replySize, UInt32 cmdTimeout, UInt32 cmdInterval);
		public:
			MDT701STVControl(NN<IO::Stream> stm, Int32 monId);
			virtual ~MDT701STVControl();

			virtual Bool SendInstruction(CommandType ct);
			virtual Bool SendGetCommand(CommandType ct, OutParam<Int32> val, UnsafeArray<UTF8Char> sbuff);
			virtual Bool SendSetCommand(CommandType ct, Int32 val);
			virtual void GetSupportedCmd(NN<Data::ArrayListNative<CommandType>> cmdList, NN<Data::ArrayListNative<CommandFormat>> cmdFormats);
			static Bool GetInfo(NN<IO::TVControl::TVInfo> info);
		};
	}
}
#endif
