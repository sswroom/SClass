#include "Stdafx.h"
#include "Net/ONVIFUtil.h"
#include "SSWR/AVIRead/AVIRONVIFForm.h"
#include "Sync/MutexUsage.h"

void __stdcall SSWR::AVIRead::AVIRONVIFForm::OnDiscoveryPacket(NN<const Net::SocketUtil::AddressInfo>, UInt16, Data::ByteArrayR data, AnyType userData)
{
	NN<SSWR::AVIRead::AVIRONVIFForm> me = userData.GetNN<SSWR::AVIRead::AVIRONVIFForm>();
	Data::ArrayListStringNN endpoints;
	Net::ONVIFUtil::ParseDiscoveryResponse(data, endpoints);
	{
		Sync::MutexUsage mutUsage(me->deviceMut);
		UIntOS i = 0;
		while (i < endpoints.GetCount())
		{
			NN<Text::String> endpoint = endpoints.GetItemNoCheck(i++);
			if (me->deviceList.IndexOfC(endpoint->ToCString()) == INVALID_INDEX)
			{
				me->deviceList.Add(endpoint->Clone());
				me->deviceListChanged = true;
			}
		}
	}
	endpoints.FreeAll();
}

void __stdcall SSWR::AVIRead::AVIRONVIFForm::OnSearchClicked(AnyType userData)
{
	NN<SSWR::AVIRead::AVIRONVIFForm> me = userData.GetNN<SSWR::AVIRead::AVIRONVIFForm>();
	{
		Sync::MutexUsage mutUsage(me->deviceMut);
		me->deviceList.FreeAll();
		me->deviceListChanged = true;
	}
	if (me->discovery->IsError())
	{
		me->ui->ShowMsgOK(CSTR("Unable to listen for ONVIF discovery responses"), CSTR("ONVIF"), me);
		return;
	}
	if (!Net::ONVIFUtil::Probe(me->discovery))
	{
		me->ui->ShowMsgOK(CSTR("Unable to send the ONVIF discovery request"), CSTR("ONVIF"), me);
	}
}

void __stdcall SSWR::AVIRead::AVIRONVIFForm::OnOpenClicked(AnyType userData)
{
	NN<SSWR::AVIRead::AVIRONVIFForm> me = userData.GetNN<SSWR::AVIRead::AVIRONVIFForm>();
	Optional<Text::String> selected = me->lvDevices->GetSelectedItemTextNew();
	NN<Text::String> selectedEndpoint;
	if (!selected.SetTo(selectedEndpoint))
	{
		me->ui->ShowMsgOK(CSTR("Please select a discovered ONVIF device"), CSTR("ONVIF"), me);
		return;
	}
	Text::StringBuilderUTF8 endpoint;
	endpoint.Append(selectedEndpoint->ToCString());
	selectedEndpoint->Release();

	Text::StringBuilderUTF8 userName;
	Text::StringBuilderUTF8 password;
	me->txtUserName->GetText(userName);
	me->txtPassword->GetText(password);
	Text::CString username = userName.ToCString();
	Text::CString passwd = password.ToCString();
	Text::EncodingFactory encFact;
	Text::StringBuilderUTF8 error;
	Data::Duration timeOffset(0);
	if (userName.GetLength() > 0 && !Net::ONVIFUtil::GetDeviceTimeOffset(me->core->GetTCPClientFactory(), me->ssl, endpoint.ToCString(), encFact, timeOffset, error))
	{
		Text::StringBuilderUTF8 message;
		message.AppendC(UTF8STRC("Unable to read the device clock. Authentication will use the computer's clock.\r\n"));
		message.Append(error.ToCString());
		me->ui->ShowMsgOK(message.ToCString(), CSTR("ONVIF"), me);
	}
	Text::StringBuilderUTF8 streamURL;
	if (!Net::ONVIFUtil::GetStreamURL(me->core->GetTCPClientFactory(), me->ssl, endpoint.ToCString(), username, passwd, timeOffset, encFact, streamURL, error))
	{
		me->ui->ShowMsgOK(error.ToCString(), CSTR("ONVIF"), me);
		return;
	}

	OPTSTR_DEL(me->streamURL);
	me->streamURL = Text::String::New(streamURL.ToCString());
	me->SetDialogResult(UI::GUIForm::DR_OK);
}

void __stdcall SSWR::AVIRead::AVIRONVIFForm::OnCancelClicked(AnyType userData)
{
	NN<SSWR::AVIRead::AVIRONVIFForm> me = userData.GetNN<SSWR::AVIRead::AVIRONVIFForm>();
	me->SetDialogResult(UI::GUIForm::DR_CANCEL);
}

void __stdcall SSWR::AVIRead::AVIRONVIFForm::OnTimerTick(AnyType userData)
{
	NN<SSWR::AVIRead::AVIRONVIFForm> me = userData.GetNN<SSWR::AVIRead::AVIRONVIFForm>();
	me->UpdateDeviceList();
}

void SSWR::AVIRead::AVIRONVIFForm::UpdateDeviceList()
{
	Sync::MutexUsage mutUsage(this->deviceMut);
	if (!this->deviceListChanged)
		return;
	this->deviceListChanged = false;
	this->lvDevices->BeginUpdate();
	this->lvDevices->ClearItems();
	UIntOS i = 0;
	UIntOS cnt = this->deviceList.GetCount();
	while (i < cnt)
	{
		this->lvDevices->AddItem(this->deviceList.GetItemNoCheck(i)->ToCString(), nullptr);
		i++;
	}
	this->lvDevices->EndUpdate();
}

SSWR::AVIRead::AVIRONVIFForm::AVIRONVIFForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, Optional<Net::SSLEngine> ssl) : UI::GUIForm(parent, 768, 480, ui)
{
	this->core = core;
	this->ssl = ssl;
	this->streamURL = nullptr;
	this->deviceListChanged = false;
	this->SetText(CSTR("ONVIF Device"));
	this->SetFont(nullptr, 8.25, false);
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
	NEW_CLASSNN(this->discovery, Net::WSDiscoveryClient(this->core->GetSocketFactory()));
	this->discovery->SetPacketHandler(OnDiscoveryPacket, this);

	this->pnlControl = ui->NewPanel(*this);
	this->pnlControl->SetRect(0, 0, 100, 32, false);
	this->pnlControl->SetDockType(UI::GUIControl::DockType::Top);
	this->btnSearch = ui->NewButton(this->pnlControl, CSTR("Search"));
	this->btnSearch->SetRect(4, 4, 90, 23, false);
	this->btnSearch->HandleButtonClick(OnSearchClicked, this);

	this->lvDevices = ui->NewListView(*this, UI::ListViewStyle::Table, 1);
	this->lvDevices->SetDockType(UI::GUIControl::DockType::Fill);
	this->lvDevices->SetFullRowSelect(true);
	this->lvDevices->SetShowGrid(true);
	this->lvDevices->AddColumn(CSTR("ONVIF Device Service"), 620);

	this->pnlCredentials = ui->NewPanel(*this);
	this->pnlCredentials->SetRect(0, 0, 100, 32, false);
	this->pnlCredentials->SetDockType(UI::GUIControl::DockType::Bottom);
	this->lblUserName = ui->NewLabel(this->pnlCredentials, CSTR("User Name"));
	this->lblUserName->SetRect(4, 4, 80, 23, false);
	this->txtUserName = ui->NewTextBox(this->pnlCredentials, CSTR(""));
	this->txtUserName->SetRect(84, 4, 180, 23, false);
	this->lblPassword = ui->NewLabel(this->pnlCredentials, CSTR("Password"));
	this->lblPassword->SetRect(276, 4, 70, 23, false);
	this->txtPassword = ui->NewTextBox(this->pnlCredentials, CSTR(""));
	this->txtPassword->SetRect(346, 4, 180, 23, false);
	this->txtPassword->SetPasswordChar('*');

	this->pnlButtons = ui->NewPanel(*this);
	this->pnlButtons->SetRect(0, 0, 100, 36, false);
	this->pnlButtons->SetDockType(UI::GUIControl::DockType::Bottom);
	this->btnOpen = ui->NewButton(this->pnlButtons, CSTR("Open Stream"));
	this->btnOpen->SetRect(4, 4, 100, 23, false);
	this->btnOpen->HandleButtonClick(OnOpenClicked, this);
	this->btnCancel = ui->NewButton(this->pnlButtons, CSTR("Cancel"));
	this->btnCancel->SetRect(112, 4, 80, 23, false);
	this->btnCancel->HandleButtonClick(OnCancelClicked, this);

	this->AddTimer(250, OnTimerTick, this);
}

SSWR::AVIRead::AVIRONVIFForm::~AVIRONVIFForm()
{
	this->discovery.Delete();
	this->deviceList.FreeAll();
	OPTSTR_DEL(this->streamURL);
}

void SSWR::AVIRead::AVIRONVIFForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}

Optional<Text::String> SSWR::AVIRead::AVIRONVIFForm::GetStreamURL() const
{
	return this->streamURL;
}
