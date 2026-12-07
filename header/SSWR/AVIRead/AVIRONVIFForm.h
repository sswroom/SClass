#ifndef _SM_SSWR_AVIREAD_AVIRONVIFFORM
#define _SM_SSWR_AVIREAD_AVIRONVIFFORM
#include "Data/ArrayListStringNN.h"
#include "Net/SSLEngine.h"
#include "Net/WSDiscoveryClient.h"
#include "SSWR/AVIRead/AVIRCore.h"
#include "Sync/Mutex.h"
#include "UI/GUIButton.h"
#include "UI/GUIForm.h"
#include "UI/GUILabel.h"
#include "UI/GUIListView.h"
#include "UI/GUIPanel.h"
#include "UI/GUITextBox.h"

namespace SSWR
{
	namespace AVIRead
	{
		class AVIRONVIFForm : public UI::GUIForm
		{
		private:
			NN<SSWR::AVIRead::AVIRCore> core;
			Optional<Net::SSLEngine> ssl;
			NN<Net::WSDiscoveryClient> discovery;
			Sync::Mutex deviceMut;
			Data::ArrayListStringNN deviceList;
			Bool deviceListChanged;
			Optional<Text::String> streamURL;

			NN<UI::GUIPanel> pnlControl;
			NN<UI::GUIButton> btnSearch;
			NN<UI::GUIListView> lvDevices;
			NN<UI::GUIPanel> pnlCredentials;
			NN<UI::GUILabel> lblUserName;
			NN<UI::GUITextBox> txtUserName;
			NN<UI::GUILabel> lblPassword;
			NN<UI::GUITextBox> txtPassword;
			NN<UI::GUIPanel> pnlButtons;
			NN<UI::GUIButton> btnOpen;
			NN<UI::GUIButton> btnCancel;

			static void __stdcall OnDiscoveryPacket(NN<const Net::SocketUtil::AddressInfo> addr, UInt16 port, Data::ByteArrayR data, AnyType userData);
			static void __stdcall OnSearchClicked(AnyType userData);
			static void __stdcall OnOpenClicked(AnyType userData);
			static void __stdcall OnCancelClicked(AnyType userData);
			static void __stdcall OnTimerTick(AnyType userData);

			void UpdateDeviceList();

		public:
			AVIRONVIFForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, Optional<Net::SSLEngine> ssl);
			virtual ~AVIRONVIFForm();

			virtual void OnMonitorChanged();

			Optional<Text::String> GetStreamURL() const;
		};
	}
}
#endif
