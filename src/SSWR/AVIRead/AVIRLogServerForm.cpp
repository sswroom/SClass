#include "Stdafx.h"
#include "IO/Path.h"
#include "SSWR/AVIRead/AVIRLogServerForm.h"
#include "Sync/MutexUsage.h"
#include "Text/MyString.h"
#include "Text/StringBuilderUTF8.h"

void __stdcall SSWR::AVIRead::AVIRLogServerForm::OnStartClick(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRLogServerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRLogServerForm>();
	NN<Net::LogServer> svr;
	if (me->svr.SetTo(svr))
	{
		svr.Delete();
		me->svr = nullptr;
		me->txtPort->SetReadOnly(false);
	}
	else
	{
		Text::StringBuilderUTF8 sb;
		UInt16 port;
		UTF8Char sbuff[512];
		UnsafeArray<UTF8Char> sptr;
		me->txtPort->GetText(sb);
		if (sb.ToUInt16(port))
		{
			sptr = IO::Path::GetProcessFileName(sbuff).Or(sbuff);
			sptr = IO::Path::AppendPath(sbuff, sptr, CSTR("LogSvr"));
			NEW_CLASSNN(svr, Net::LogServer(me->core->GetSocketFactory(), port, CSTRZP(sbuff, sptr), me->log, false, false));
			if (svr->IsError())
			{
				me->ui->ShowMsgOK(CSTR("Error in listening the port"), CSTR("Error"), me);
				svr.Delete();
			}
			else
			{

				svr->HandleClientLog(OnClientLog, me);
				me->svr = svr;
				if (svr->Start())
				{
					me->txtPort->SetReadOnly(true);
				}
				else
				{
					me->ui->ShowMsgOK(CSTR("Error in starting LogServer"), CSTR("Error"), me);
					svr.Delete();
					me->svr = nullptr;
				}
			}
		}
		else
		{
			me->ui->ShowMsgOK(CSTR("Invalid port number"), CSTR("Error"), me);
		}
	}
}

void __stdcall SSWR::AVIRead::AVIRLogServerForm::OnClientSelChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRLogServerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRLogServerForm>();
	me->currIP = (UInt32)(UIntOS)me->lbClient->GetSelectedItem().p;
	me->lbLog->ClearItems();
	me->msgListUpd = true;
}

void __stdcall SSWR::AVIRead::AVIRLogServerForm::OnLogSelChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRLogServerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRLogServerForm>();
	NN<Text::String> txt = Text::String::OrEmpty(me->lbLog->GetSelectedItemTextNew());
	me->txtLog->SetText(txt->ToCString());
	txt->Release();
}

void __stdcall SSWR::AVIRead::AVIRLogServerForm::OnClientLog(AnyType userObj, UInt32 ip, Text::CStringNN message)
{
	NN<SSWR::AVIRead::AVIRLogServerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRLogServerForm>();
	NN<IPLog> ipLog;
	Sync::MutexUsage mutUsage(me->ipMut);
	if (!me->ipMap.Get(ip).SetTo(ipLog))
	{
		NEW_CLASSNN(ipLog, IPLog());
		ipLog->ip = ip;
		me->ipMap.Put(ip, ipLog);
		me->ipListUpd = true;
	}

	while (ipLog->logMessage.GetCount() >= 100)
	{
		OPTSTR_DEL(ipLog->logMessage.RemoveAt(0));
	}
	ipLog->logMessage.Add(Text::String::New(message));
	if (me->currIP == ip)
	{
		me->msgListUpd = true;
	}
}

void __stdcall SSWR::AVIRead::AVIRLogServerForm::OnTimerTick(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRLogServerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRLogServerForm>();
	UTF8Char sbuff[20];
	UnsafeArray<UTF8Char> sptr;
	UIntOS i;
	UIntOS j;
	if (me->ipListUpd)
	{
		me->ipListUpd = false;
		Sync::MutexUsage mutUsage(me->ipMut);
		me->lbClient->ClearItems();
		i = 0;
		j = me->ipMap.GetCount();
		while (i < j)
		{
			sptr = Net::SocketUtil::GetIPv4Name(sbuff, me->ipMap.GetKey(i));
			me->lbClient->AddItem(CSTRZP(sbuff, sptr), (void*)(IntOS)me->ipMap.GetKey(i));
			i++;
		}
		mutUsage.EndUse();
	}
	if (me->msgListUpd)
	{
		me->msgListUpd = false;
		NN<IPLog> ipLog;
		Sync::MutexUsage mutUsage(me->ipMut);
		me->lbLog->ClearItems();
		if (me->ipMap.Get(me->currIP).SetTo(ipLog))
		{
			i = ipLog->logMessage.GetCount();
			while (i-- > 0)
			{
				me->lbLog->AddItem(Text::String::OrEmpty(ipLog->logMessage.GetItem(i)), 0);
			}
		}
		mutUsage.EndUse();
	}
}

SSWR::AVIRead::AVIRLogServerForm::AVIRLogServerForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core) : UI::GUIForm(parent, 1024, 768, ui)
{
	this->core = core;
	this->SetText(CSTR("Log Server"));
	this->SetFont(nullptr, 8.25, false);
	this->svr = nullptr;
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));

	this->currIP = 0;
	this->ipListUpd = false;
	this->msgListUpd = false;

	this->pnlControl = ui->NewPanel(*this);
	this->pnlControl->SetRect(0, 0, 100, 31, false);
	this->pnlControl->SetDockType(UI::GUIControl::DockType::Top);
	this->lblPort = ui->NewLabel(this->pnlControl, CSTR("Port"));
	this->lblPort->SetRect(4, 4, 100, 23, false);
	this->txtPort = ui->NewTextBox(this->pnlControl, CSTR("1234"));
	this->txtPort->SetRect(104, 4, 100, 23, false);
	this->btnStart = ui->NewButton(this->pnlControl, CSTR("Start"));
	this->btnStart->SetRect(204, 4, 75, 23, false);
	this->btnStart->HandleButtonClick(OnStartClick, this);
	this->lbClient = ui->NewListBox(*this, false);
	this->lbClient->SetRect(0, 0, 150, 23, false);
	this->lbClient->SetDockType(UI::GUIControl::DockType::Left);
	this->lbClient->HandleSelectionChange(OnClientSelChg, this);
	this->hspClient = ui->NewHSplitter(*this, 3, false);
	this->txtLog = ui->NewTextBox(*this, CSTR(""));
	this->txtLog->SetRect(0, 0, 100, 23, false);
	this->txtLog->SetReadOnly(true);
	this->txtLog->SetDockType(UI::GUIControl::DockType::Bottom);
	this->lbLog = ui->NewListBox(*this, false);
	this->lbLog->SetDockType(UI::GUIControl::DockType::Fill);
	this->lbLog->HandleSelectionChange(OnLogSelChg, this);

	this->AddTimer(1000, OnTimerTick, this);
}

SSWR::AVIRead::AVIRLogServerForm::~AVIRLogServerForm()
{
	this->svr.Delete();

	NN<IPLog> ipLog;
	UIntOS i = this->ipMap.GetCount();
	UIntOS j;
	while (i-- > 0)
	{
		ipLog = this->ipMap.GetItemNoCheck(i);
		j = ipLog->logMessage.GetCount();
		while (j-- > 0)
		{
			OPTSTR_DEL(ipLog->logMessage.GetItem(j));
		}
		ipLog.Delete();
	}
}

void SSWR::AVIRead::AVIRLogServerForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
