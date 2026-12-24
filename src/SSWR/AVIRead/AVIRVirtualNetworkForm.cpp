#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Crypto/SecureRandom.h"
#include "SSWR/AVIRead/AVIRVirtualNetworkForm.h"
#include "Text/MyString.h"
#include "Text/StringBuilderUTF8.h"

void __stdcall SSWR::AVIRead::AVIRVirtualNetworkForm::OnRandomMACClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRVirtualNetworkForm> me = userObj.GetNN<SSWR::AVIRead::AVIRVirtualNetworkForm>();
	UInt8 mac[6];
	if (!Crypto::SecureRandom::NextBytes(Data::ByteArray(mac, sizeof(mac))))
	{
		me->ui->ShowMsgOK(CSTR("Unable to generate a random MAC address."), CSTR("Virtual Network"), me);
		return;
	}
	mac[0] = (UInt8)((mac[0] & 0xfc) | 2);
	UTF8Char buff[18];
	UnsafeArray<UTF8Char> end = Text::StrHexBytes(buff, mac, 6, ':');
	me->txtMAC->SetText(CSTRZP(buff, end));
}

void __stdcall SSWR::AVIRead::AVIRVirtualNetworkForm::OnCalculatedMACClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRVirtualNetworkForm> me = userObj.GetNN<SSWR::AVIRead::AVIRVirtualNetworkForm>();
	NN<Net::ConnectionInfo> adapter;
	UInt8 mac[32];
	if (!me->cboNetworkAdapter->GetSelectedItem().GetOpt<Net::ConnectionInfo>().SetTo(adapter) ||
		adapter->GetPhysicalAddress(mac, sizeof(mac)) != 6)
	{
		me->ui->ShowMsgOK(CSTR("Select an adapter with a MAC address."), CSTR("Virtual Network"), me);
		return;
	}
	mac[0] = (UInt8)((mac[0] & 0xfc) | 2);
	mac[5] ^= 1;
	UTF8Char buff[18];
	UnsafeArray<UTF8Char> end = Text::StrHexBytes(buff, mac, 6, ':');
	me->txtMAC->SetText(CSTRZP(buff, end));
}

void __stdcall SSWR::AVIRead::AVIRVirtualNetworkForm::OnStartClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRVirtualNetworkForm> me = userObj.GetNN<SSWR::AVIRead::AVIRVirtualNetworkForm>();
	NN<Net::ConnectionInfo> adapter;
	if (!me->cboNetworkAdapter->GetSelectedItem().GetOpt<Net::ConnectionInfo>().SetTo(adapter))
	{
		me->ui->ShowMsgOK(CSTR("Select a network adapter."), CSTR("Virtual Network"), me);
		return;
	}
	if (!me->radStaticIP->IsSelected())
	{
		me->ui->ShowMsgOK(CSTR("DHCP is not yet supported. Select static IP."), CSTR("Virtual Network"), me);
		return;
	}
	UInt8 mac[6];
	Text::StringBuilderUTF8 sb;
	me->txtMAC->GetText(sb);
	Bool macValid = sb.GetLength() == 17;
	if (macValid)
	{
		for (UIntOS i = 0; i < 17; i++)
		{
			UTF8Char c = sb.v[i];
			if (i % 3 == 2)
				macValid = c == ':';
			else
				macValid = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
			if (!macValid) break;
		}
	}
	if (!macValid || Text::StrHex2BytesS(sb.ToString(), mac, ':') != 6 ||
		(mac[0] & 1) != 0 || (mac[0] | mac[1] | mac[2] | mac[3] | mac[4] | mac[5]) == 0)
	{
		me->ui->ShowMsgOK(CSTR("Enter a valid unicast MAC address (for example 02:00:00:00:00:01)."), CSTR("Virtual Network"), me);
		return;
	}
	UInt8 adapterMAC[32];
	if (adapter->GetPhysicalAddress(adapterMAC, sizeof(adapterMAC)) == 6 &&
		ReadMUInt32(mac) == ReadMUInt32(adapterMAC) && ReadMUInt16(&mac[4]) == ReadMUInt16(&adapterMAC[4]))
	{
		me->ui->ShowMsgOK(CSTR("The virtual MAC must differ from the adapter MAC."), CSTR("Virtual Network"), me);
		return;
	}
	Net::SocketUtil::AddressInfo addr;
	sb.ClearStr();
	me->txtIP->GetText(sb);
	if (!Net::SocketUtil::SetAddrInfo(addr, sb.ToCString()) || addr.addrType != Net::AddrType::IPv4)
	{
		me->ui->ShowMsgOK(CSTR("Enter a valid IPv4 address."), CSTR("Virtual Network"), me);
		return;
	}
	UInt32 ip = ReadNUInt32(addr.addr);
	sb.ClearStr();
	me->txtSubnet->GetText(sb);
	if (!Net::SocketUtil::SetAddrInfo(addr, sb.ToCString()) || addr.addrType != Net::AddrType::IPv4)
	{
		me->ui->ShowMsgOK(CSTR("Enter a valid IPv4 subnet mask."), CSTR("Virtual Network"), me);
		return;
	}
	UInt32 mask = ReadNUInt32(addr.addr);
	sb.ClearStr();
	me->txtGateway->GetText(sb);
	UInt32 gateway = 0;
	if (sb.GetLength() != 0)
	{
		if (!Net::SocketUtil::SetAddrInfo(addr, sb.ToCString()) || addr.addrType != Net::AddrType::IPv4)
		{
			me->ui->ShowMsgOK(CSTR("Enter a valid IPv4 gateway, or leave it blank."), CSTR("Virtual Network"), me);
			return;
		}
		gateway = ReadNUInt32(addr.addr);
	}
	if (!Net::RAWIPv4Interface::IsStaticAddressValid(ip, mask, gateway))
	{
		me->ui->ShowMsgOK(CSTR("Invalid static IP, subnet mask, or gateway. Use a unicast address and an on-subnet gateway."), CSTR("Virtual Network"), me);
		return;
	}
	NN<Net::RAWSocketFactory> sockf;
	NEW_CLASSNN(sockf, Net::RAWSocketFactory(me->core->GetSocketFactory(), adapter->GetIndex(), mac, adapter->GetMTU()));
	if (sockf->IsError())
	{
		sb.ClearStr();
		sb.Append(CSTR("Unable to open the raw network interface. Check platform support and raw-socket permissions. Error: "));
		sb.AppendI32(sockf->SocketGetLastError());
		me->ui->ShowMsgOK(sb.ToCString(), CSTR("Virtual Network"), me);
		sockf.Delete();
		return;
	}
	if (!sockf->SetStaticAddress(ip, mask, gateway))
	{
		me->ui->ShowMsgOK(CSTR("Invalid static IP, subnet mask, or gateway. Use a unicast address and an on-subnet gateway."), CSTR("Virtual Network"), me);
		sockf.Delete();
		return;
	}
	me->virtualSockf = sockf;
	me->SetDialogResult(UI::GUIForm::DR_OK);
}


SSWR::AVIRead::AVIRVirtualNetworkForm::AVIRVirtualNetworkForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core) : UI::GUIForm(parent, 520, 245, ui)
{
	this->SetText(CSTR("Virtual Network"));
	this->SetFont(nullptr, 8.25, false);
	this->SetNoResize(true);
	this->core = core;
	this->virtualSockf = nullptr;
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));

	this->lblNetworkAdapter = ui->NewLabel(*this, CSTR("Network adapter"));
	this->lblNetworkAdapter->SetRect(4, 4, 110, 23, false);
	this->cboNetworkAdapter = ui->NewComboBox(*this, false);
	this->cboNetworkAdapter->SetRect(114, 4, 380, 23, false);
	this->lblMAC = ui->NewLabel(*this, CSTR("Virtual MAC"));
	this->lblMAC->SetRect(4, 32, 110, 23, false);
	this->txtMAC = ui->NewTextBox(*this, CSTR(""));
	this->txtMAC->SetRect(114, 32, 150, 23, false);
	this->btnRandomMAC = ui->NewButton(*this, CSTR("Random"));
	this->btnRandomMAC->SetRect(270, 32, 80, 23, false);
	this->btnRandomMAC->HandleButtonClick(OnRandomMACClicked, this);
	this->btnCalculatedMAC = ui->NewButton(*this, CSTR("From adapter"));
	this->btnCalculatedMAC->SetRect(354, 32, 120, 23, false);
	this->btnCalculatedMAC->HandleButtonClick(OnCalculatedMACClicked, this);
	this->radStaticIP = ui->NewRadioButton(*this, CSTR("Static IP"), true);
	this->radStaticIP->SetRect(114, 60, 110, 23, false);
	this->radDHCP = ui->NewRadioButton(*this, CSTR("DHCP (not supported)"), false);
	this->radDHCP->SetRect(230, 60, 180, 23, false);
	this->radDHCP->SetEnabled(false);
	this->lblIP = ui->NewLabel(*this, CSTR("IPv4 address"));
	this->lblIP->SetRect(4, 88, 110, 23, false);
	this->txtIP = ui->NewTextBox(*this, CSTR(""));
	this->txtIP->SetRect(114, 88, 150, 23, false);
	this->lblSubnet = ui->NewLabel(*this, CSTR("Subnet mask"));
	this->lblSubnet->SetRect(4, 116, 110, 23, false);
	this->txtSubnet = ui->NewTextBox(*this, CSTR("255.255.255.0"));
	this->txtSubnet->SetRect(114, 116, 150, 23, false);
	this->lblGateway = ui->NewLabel(*this, CSTR("Gateway (optional)"));
	this->lblGateway->SetRect(4, 144, 110, 23, false);
	this->txtGateway = ui->NewTextBox(*this, CSTR(""));
	this->txtGateway->SetRect(114, 144, 150, 23, false);
	this->btnStart = ui->NewButton(*this, CSTR("Start"));
	this->btnStart->SetRect(114, 174, 100, 23, false);
	this->btnStart->HandleButtonClick(OnStartClicked, this);
	this->lblStatus = ui->NewLabel(*this, CSTR("Stopped"));
	this->lblStatus->SetRect(4, 203, 490, 23, false);

	Data::ArrayListNN<Net::ConnectionInfo> allAdapters;
	this->core->GetSocketFactory()->GetConnInfoList(allAdapters);
	for (UIntOS i = 0; i < allAdapters.GetCount(); i++)
	{
		NN<Net::ConnectionInfo> adapter = allAdapters.GetItemNoCheck(i);
		UInt8 mac[32];
		Bool duplicate = false;
		for (UIntOS j = 0; j < this->adapters.GetCount(); j++)
		{
			if (this->adapters.GetItemNoCheck(j)->GetIndex() == adapter->GetIndex())
			{
				duplicate = true;
				break;
			}
		}
		if (!duplicate && adapter->GetIndex() != 0 && adapter->GetMTU() >= 68 && adapter->GetMTU() <= 65535 &&
			adapter->GetConnectionStatus() == Net::ConnectionInfo::CS_UP &&
			adapter->GetConnectionType() != Net::ConnectionInfo::ConnectionType::Loopback &&
			adapter->GetConnectionType() != Net::ConnectionInfo::ConnectionType::DialUp &&
			adapter->GetConnectionType() != Net::ConnectionInfo::ConnectionType::Cellular &&
			adapter->GetPhysicalAddress(mac, sizeof(mac)) == 6)
		{
			UTF8Char buff[512];
			UnsafeArray<UTF8Char> end;
			if (adapter->GetName(buff).SetTo(end) && end != buff)
			{
				this->adapters.Add(adapter);
				this->cboNetworkAdapter->AddItem(CSTRZP(buff, end), adapter);
				continue;
			}
		}
		adapter.Delete();
	}
	if (this->adapters.GetCount() > 0)
	{
		this->cboNetworkAdapter->SetSelectedIndex(0);
		OnCalculatedMACClicked(this);
	}
	else
	{
		this->lblStatus->SetText(CSTR("No suitable active adapter found"));
	}
}

SSWR::AVIRead::AVIRVirtualNetworkForm::~AVIRVirtualNetworkForm()
{
	this->adapters.DeleteAll();
}

void SSWR::AVIRead::AVIRVirtualNetworkForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}

Optional<Net::SocketFactory> SSWR::AVIRead::AVIRVirtualNetworkForm::GetVirtualSockf()
{
	return this->virtualSockf;
}