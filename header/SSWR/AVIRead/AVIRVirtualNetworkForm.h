#ifndef _SM_SSWR_AVIREAD_AVIRVIRTUALNETWORKFORM
#define _SM_SSWR_AVIREAD_AVIRVIRTUALNETWORKFORM
#include "Net/ConnectionInfo.h"
#include "Net/RAWSocketFactory.h"
#include "SSWR/AVIRead/AVIRCore.h"
#include "UI/GUIButton.h"
#include "UI/GUIComboBox.h"
#include "UI/GUIForm.h"
#include "UI/GUILabel.h"
#include "UI/GUIRadioButton.h"
#include "UI/GUITextBox.h"

namespace SSWR
{
	namespace AVIRead
	{
		class AVIRVirtualNetworkForm : public UI::GUIForm
		{
		private:
			NN<SSWR::AVIRead::AVIRCore> core;
			Optional<Net::RAWSocketFactory> virtualSockf;
			Data::ArrayListNN<Net::ConnectionInfo> adapters;

			NN<UI::GUILabel> lblNetworkAdapter;
			NN<UI::GUIComboBox> cboNetworkAdapter;
			NN<UI::GUILabel> lblMAC;
			NN<UI::GUITextBox> txtMAC;
			NN<UI::GUIButton> btnRandomMAC;
			NN<UI::GUIButton> btnCalculatedMAC;
			NN<UI::GUIRadioButton> radDHCP;
			NN<UI::GUIRadioButton> radStaticIP;
			NN<UI::GUILabel> lblIP;
			NN<UI::GUITextBox> txtIP;
			NN<UI::GUILabel> lblSubnet;
			NN<UI::GUITextBox> txtSubnet;
			NN<UI::GUILabel> lblGateway;
			NN<UI::GUITextBox> txtGateway;
			NN<UI::GUIButton> btnStart;
			NN<UI::GUILabel> lblStatus;

			static void __stdcall OnRandomMACClicked(AnyType userObj);
			static void __stdcall OnCalculatedMACClicked(AnyType userObj);
			static void __stdcall OnStartClicked(AnyType userObj);
		public:
			AVIRVirtualNetworkForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core);
			virtual ~AVIRVirtualNetworkForm();

			virtual void OnMonitorChanged();
			Optional<Net::SocketFactory> GetVirtualSockf();
		};
	}
}
#endif
