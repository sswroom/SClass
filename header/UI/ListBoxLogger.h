#ifndef _SM_UI_LISTBOXLOGGER
#define _SM_UI_LISTBOXLOGGER
#include "IO/LogTool.h"
#include "Sync/Mutex.h"
#include "UI/GUIForm.h"
#include "UI/GUIListBox.h"
#include "UI/GUITextBox.h"

namespace UI
{
	class ListBoxLogger : public IO::LogHandler
	{
	private:
		Sync::Mutex mut;
		NN<UI::GUIListBox> lb;
		NN<UI::GUITimer> tmr;
		NN<UI::GUIForm> frm;
		UIntOS maxLog;
		UIntOS maxMessageBytes;
		Bool reverse;
		UnsafeArray<Optional<Text::String>> logArr;
		UnsafeArray<Optional<Text::String>> tmpLogArr;
		UnsafeArrayOpt<const Char> timeFormat;
		UIntOS logIndex;
		UInt32 logCnt;
		Optional<UI::GUITextBox> txt;

		static void __stdcall TimerTick(AnyType userObj);
		static void __stdcall OnListBoxSelChg(AnyType userObj);
	public:
		// A zero byte limit disables truncation; truncated messages retain at least the last 16 bytes.
		ListBoxLogger(NN<UI::GUIForm> frm, NN<UI::GUIListBox> lb, UIntOS maxLog, Bool reverse, UIntOS maxMessageBytes = 0);
		virtual ~ListBoxLogger();
		virtual void LogClosed();
		virtual void LogAdded(const Data::Timestamp &logTime, Text::CStringNZ logMsg, IO::LogHandler::LogLevel logLev);

		void SetTimeFormat(UnsafeArray<const Char> timeFormat);

		static NN<ListBoxLogger> CreateUI(NN<UI::GUIForm> frm, NN<UI::GUICore> ui, NN<UI::GUIClientControl> ctrl, UIntOS maxLog, Bool reverse, UIntOS maxMessageBytes = 0);
	};
}
#endif
