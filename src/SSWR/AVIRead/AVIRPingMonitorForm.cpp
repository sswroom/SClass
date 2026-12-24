#include "Stdafx.h"
#include "Manage/HiResClock.h"
#include "Net/ConnectionInfo.h"
#include "SSWR/AVIRead/AVIRPingMonitorForm.h"
#include "Sync/MutexUsage.h"
#include "Text/StringBuilderUTF8.h"

void __stdcall SSWR::AVIRead::AVIRPingMonitorForm::OnPingPacket(AnyType userData, UInt32 srcIP, UInt32 destIP, UInt8 ttl, UIntOS packetSize)
{
	NN<SSWR::AVIRead::AVIRPingMonitorForm> me = userData.GetNN<SSWR::AVIRead::AVIRPingMonitorForm>();
	Text::StringBuilderUTF8 sb;
	UInt32 sortableIP = Net::SocketUtil::IPv4ToSortable(srcIP);
	NN<IPInfo> ipInfo;
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	Sync::MutexUsage mutUsage(me->ipMut);
	if (!me->ipMap.Get(sortableIP).SetTo(ipInfo))
	{
		NN<Net::WhoisRecord> rec;
		ipInfo = MemAllocNN(IPInfo);
		ipInfo->ip = srcIP;
		ipInfo->count = 0;
		rec = me->whois.RequestIP(srcIP);
		if (rec->GetNetworkName(sbuff).SetTo(sptr))
		{
			ipInfo->name = Text::String::New(sbuff, (UIntOS)(sptr - sbuff));
		}
		else
		{
			ipInfo->name = Text::String::New(UTF8STRC("Unknown"));
		}
		if (rec->GetCountryCode(sbuff).SetTo(sptr))
		{
			ipInfo->country = Text::String::New(sbuff, (UIntOS)(sptr - sbuff));
		}
		else
		{
			ipInfo->country = Text::String::New(UTF8STRC("Unk"));
		}
		me->ipMap.Put(sortableIP, ipInfo);
		me->ipListUpdated = true;
	}
	ipInfo->count++;
	if (me->currIP == ipInfo.Ptr())
	{
		me->ipContUpdated = true;
	}
	mutUsage.EndUse();

	sb.AppendC(UTF8STRC("Received from "));
	sptr = Net::SocketUtil::GetIPv4Name(sbuff, srcIP);
	sb.AppendP(sbuff, sptr);
	sb.AppendC(UTF8STRC(" to "));
	sptr = Net::SocketUtil::GetIPv4Name(sbuff, destIP);
	sb.AppendP(sbuff, sptr);
	sb.AppendC(UTF8STRC(", size = "));
	sb.AppendUIntOS(packetSize);
	sb.AppendC(UTF8STRC(", ttl = "));
	sb.AppendU16(ttl);
	me->log.LogMessage(sb.ToCString(), IO::LogHandler::LogLevel::Command);
}

void __stdcall SSWR::AVIRead::AVIRPingMonitorForm::OnRAWData(AnyType userData, UnsafeArray<const UInt8> rawData, UIntOS packetSize)
{
	NN<SSWR::AVIRead::AVIRPingMonitorForm> me = userData.GetNN<SSWR::AVIRead::AVIRPingMonitorForm>();
	me->analyzer.PacketIPv4_2(rawData, packetSize, 0, 0);
}

void __stdcall SSWR::AVIRead::AVIRPingMonitorForm::OnInfoClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRPingMonitorForm> me = userObj.GetNN<SSWR::AVIRead::AVIRPingMonitorForm>();
	if (me->listener.NotNull())
	{
		me->listener.Delete();
		me->webHdlr.Delete();
		me->txtInfo->SetReadOnly(false);
		return;
	}
	UInt16 port;
	Text::StringBuilderUTF8 sb;
	me->txtInfo->GetText(sb);
	if (!sb.ToUInt16(port))
	{
		me->ui->ShowMsgOK(CSTR("Info port is not valid"), CSTR("Ping Monitor"), me);
		return;
	}
	NN<Net::EthernetWebHandler> webHdlr;
	NN<Net::WebServer::WebListener> listener;
	NEW_CLASSNN(webHdlr, Net::EthernetWebHandler(me->analyzer));
	NEW_CLASSNN(listener, Net::WebServer::WebListener(me->clif, nullptr, webHdlr, port, 60, 1, 3, CSTR("PingMonitor/1.0"), false, Net::WebServer::KeepAlive::Default, true));
	if (listener->IsError())
	{
		listener.Delete();
		webHdlr.Delete();
		me->ui->ShowMsgOK(CSTR("Error in listening to info port"), CSTR("Ping Monitor"), me);
		return;
	}
	me->listener = listener;
	me->webHdlr = webHdlr;
	me->txtInfo->SetReadOnly(true);
}

void __stdcall SSWR::AVIRead::AVIRPingMonitorForm::OnStartClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRPingMonitorForm> me = userObj.GetNN<SSWR::AVIRead::AVIRPingMonitorForm>();
	if (me->socMon.NotNull())
	{
		me->socMon.Delete();
		me->cboIP->SetEnabled(true);
		return;
	}

	UInt32 ip = (UInt32)me->cboIP->GetSelectedItem().GetIntOS();
	if (ip)
	{
		NN<Socket> soc;
		if (me->clif->GetSocketFactory()->CreateICMPIPv4Socket(ip).SetTo(soc))
		{
			NEW_CLASSOPT(me->socMon, Net::SocketMonitor(me->clif->GetSocketFactory(), soc, OnRAWData, me, 3));
			me->cboIP->SetEnabled(false);
		}
		else
		{
			me->ui->ShowMsgOK(CSTR("Error in listening to ping"), CSTR("Error"), me);
			return;
		}
	}
}

void __stdcall SSWR::AVIRead::AVIRPingMonitorForm::OnLogSelChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRPingMonitorForm> me = userObj.GetNN<SSWR::AVIRead::AVIRPingMonitorForm>();
	NN<Text::String> s;
	if (me->lbLog->GetSelectedItemTextNew().SetTo(s))
	{
		me->txtLog->SetText(s->ToCString());
		s->Release();
	}
}

void __stdcall SSWR::AVIRead::AVIRPingMonitorForm::OnIPSelChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRPingMonitorForm> me = userObj.GetNN<SSWR::AVIRead::AVIRPingMonitorForm>();
	me->currIP = (IPInfo*)me->lbIP->GetSelectedItem().p;
	me->ipContUpdated = false;
	NN<IPInfo> currIP;
	if (me->currIP.SetTo(currIP))
	{
		UTF8Char sbuff[32];
		UnsafeArray<UTF8Char> sptr;
		sptr = Text::StrInt64(sbuff, currIP->count);
		me->txtIPCount->SetText(CSTRZP(sbuff, sptr));
		me->txtIPName->SetText(currIP->name->ToCString());
		me->txtIPCountry->SetText(currIP->country->ToCString());

		Text::StringBuilderUTF8 sb;
		NN<Net::WhoisRecord> rec = me->whois.RequestIP(currIP->ip);
		sb.AppendJoin(rec->Iterator(), CSTR("\r\n"));
		me->txtIPWhois->SetText(sb.ToCString());
	}
	else
	{
		me->txtIPCount->SetText(CSTR(""));
		me->txtIPName->SetText(CSTR(""));
		me->txtIPCountry->SetText(CSTR(""));
		me->txtIPWhois->SetText(CSTR(""));
	}
}

void __stdcall SSWR::AVIRead::AVIRPingMonitorForm::OnTimerTick(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRPingMonitorForm> me = userObj.GetNN<SSWR::AVIRead::AVIRPingMonitorForm>();
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	if (me->ipContUpdated)
	{
		me->ipContUpdated = false;
		NN<IPInfo> currIP;
		if (me->currIP.SetTo(currIP))
		{
			sptr = Text::StrInt64(sbuff, currIP->count);
			me->txtIPCount->SetText(CSTRZP(sbuff, sptr));
		}
	}
	if (me->ipListUpdated)
	{
		NN<IPInfo> ipInfo;
		UIntOS i;
		UIntOS j;
		me->ipListUpdated = false;
		Sync::MutexUsage mutUsage(me->ipMut);
		me->lbIP->ClearItems();
		i = 0;
		j = me->ipMap.GetCount();
		while (i < j)
		{
			ipInfo = me->ipMap.GetItemNoCheck(i);
			sptr = Net::SocketUtil::GetIPv4Name(sbuff, ipInfo->ip);
			me->lbIP->AddItem(CSTRZP(sbuff, sptr), ipInfo);
			if (ipInfo.Ptr() == me->currIP.OrNull())
			{
				me->lbIP->SetSelectedIndex(i);
			}
			i++;
		}
		mutUsage.EndUse();
	}
}

SSWR::AVIRead::AVIRPingMonitorForm::AVIRPingMonitorForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core) : UI::GUIForm(parent, 1024, 768, ui), whois(core->GetSocketFactory(), 15000), analyzer(nullptr, Net::EthernetAnalyzer::AT_ICMP, CSTR("PingMonitor"))
{
	this->SetFont(nullptr, 8.25, false);
	this->SetText(CSTR("Ping Monitor"));

	this->core = core;
	this->clif = core->GetTCPClientFactory();
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
	this->listener = nullptr;
	this->webHdlr = nullptr;
	this->ipListUpdated = false;
	this->ipContUpdated = false;
	this->currIP = nullptr;
	this->analyzer.HandlePingv4Request(OnPingPacket, this);

	this->pnlControl = ui->NewPanel(*this);
	this->pnlControl->SetRect(0, 0, 100, 55, false);
	this->pnlControl->SetDockType(UI::GUIControl::DockType::Top);
	this->lblInfo = ui->NewLabel(this->pnlControl, CSTR("Info Port"));
	this->lblInfo->SetRect(4, 4, 100, 23, false);
	this->txtInfo = ui->NewTextBox(this->pnlControl, CSTR("8089"));
	this->txtInfo->SetRect(104, 4, 80, 23, false);
	this->btnInfo = ui->NewButton(this->pnlControl, CSTR("Start"));
	this->btnInfo->SetRect(184, 4, 75, 23, false);
	this->btnInfo->HandleButtonClick(OnInfoClicked, this);
	this->lblIP = ui->NewLabel(this->pnlControl, CSTR("IP"));
	this->lblIP->SetRect(4, 28, 100, 23, false);
	this->cboIP = ui->NewComboBox(this->pnlControl, false);
	this->cboIP->SetRect(104, 28, 150, 23, false);
	this->btnStart = ui->NewButton(this->pnlControl, CSTR("Start"));
	this->btnStart->SetRect(254, 28, 75, 23, false);
	this->btnStart->HandleButtonClick(OnStartClicked, this);
	this->tcMain = ui->NewTabControl(*this);
	this->tcMain->SetDockType(UI::GUIControl::DockType::Fill);
	
	this->tpIP = this->tcMain->AddTabPage(CSTR("IP"));
	this->lbIP = ui->NewListBox(this->tpIP, false);
	this->lbIP->SetRect(0, 0, 150, 23, false);
	this->lbIP->SetDockType(UI::GUIControl::DockType::Left);
	this->lbIP->HandleSelectionChange(OnIPSelChg, this);
	this->hspIP = ui->NewHSplitter(this->tpIP, 3, false);
	this->tcIP = ui->NewTabControl(this->tpIP);
	this->tcIP->SetDockType(UI::GUIControl::DockType::Fill);
	this->tpIPInfo = this->tcIP->AddTabPage(CSTR("Info"));
	this->lblIPCount = ui->NewLabel(this->tpIPInfo, CSTR("Count"));
	this->lblIPCount->SetRect(4, 4, 100, 23, false);
	this->txtIPCount = ui->NewTextBox(this->tpIPInfo, CSTR("0"));
	this->txtIPCount->SetRect(104, 4, 100, 23, false);
	this->txtIPCount->SetReadOnly(true);
	this->lblIPName = ui->NewLabel(this->tpIPInfo, CSTR("Name"));
	this->lblIPName->SetRect(4, 28, 100, 23, false);
	this->txtIPName = ui->NewTextBox(this->tpIPInfo, CSTR(""));
	this->txtIPName->SetRect(104, 28, 200, 23, false);
	this->txtIPName->SetReadOnly(true);
	this->lblIPCountry = ui->NewLabel(this->tpIPInfo, CSTR("Country"));
	this->lblIPCountry->SetRect(4, 52, 100, 23, false);
	this->txtIPCountry = ui->NewTextBox(this->tpIPInfo, CSTR(""));
	this->txtIPCountry->SetRect(104, 52, 100, 23, false);
	this->txtIPCountry->SetReadOnly(true);
	this->tpIPWhois = this->tcIP->AddTabPage(CSTR("Whois"));
	this->txtIPWhois = ui->NewTextBox(this->tpIPWhois, CSTR(""), true);
	this->txtIPWhois->SetDockType(UI::GUIControl::DockType::Fill);
	this->txtIPWhois->SetReadOnly(true);

	this->tpLog = this->tcMain->AddTabPage(CSTR("Log"));
	this->txtLog = ui->NewTextBox(this->tpLog, CSTR(""));
	this->txtLog->SetReadOnly(true);
	this->txtLog->SetRect(0, 0, 100, 23, false);
	this->txtLog->SetDockType(UI::GUIControl::DockType::Bottom);
	this->lbLog = ui->NewListBox(this->tpLog, false);
	this->lbLog->SetDockType(UI::GUIControl::DockType::Fill);
	this->lbLog->HandleSelectionChange(OnLogSelChg, this);

	NEW_CLASSNN(this->logger, UI::ListBoxLogger(*this, this->lbLog, 500, true));
	this->log.AddLogHandler(this->logger, IO::LogHandler::LogLevel::Raw);

	Data::ArrayListNN<Net::ConnectionInfo> connInfoList;
	NN<Net::ConnectionInfo> connInfo;
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	UIntOS i;
	UIntOS j;
	UIntOS k;
	UInt32 ip;
	this->clif->GetSocketFactory()->GetConnInfoList(connInfoList);
	i = 0;
	j = connInfoList.GetCount();
	while (i < j)
	{
		connInfo = connInfoList.GetItemNoCheck(i);
		if (connInfo->GetConnectionStatus() == Net::ConnectionInfo::CS_UP)
		{
			k = 0;
			while (true)
			{
				ip = connInfo->GetIPAddress(k);
				if (ip == 0)
					break;
				sptr = Net::SocketUtil::GetIPv4Name(sbuff, ip);
				this->cboIP->AddItem(CSTRZP(sbuff, sptr), (void*)(IntOS)ip);
				k++;
			}
		}
		connInfo.Delete();
		i++;
	}
	if (this->cboIP->GetCount() > 0)
	{
		this->cboIP->SetSelectedIndex(0);
	}
	this->socMon = nullptr;
	this->AddTimer(1000, OnTimerTick, this);
}

SSWR::AVIRead::AVIRPingMonitorForm::~AVIRPingMonitorForm()
{
	this->socMon.Delete();
	this->listener.Delete();
	this->webHdlr.Delete();
	this->log.RemoveLogHandler(this->logger);
	this->logger.Delete();

	NN<IPInfo> ipInfo;
	UIntOS i;
	i = this->ipMap.GetCount();
	while (i-- > 0)
	{
		ipInfo = this->ipMap.GetItemNoCheck(i);
		ipInfo->name->Release();
		ipInfo->country->Release();
		MemFreeNN(ipInfo);
	}
}

void SSWR::AVIRead::AVIRPingMonitorForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
