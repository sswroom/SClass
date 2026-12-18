#include "Stdafx.h"
#include "Net/MySQLTCPClient.h"
#include "Net/SSLEngineFactory.h"
#include "SSWR/AVIRead/AVIRMySQLConnForm.h"
#include "Text/MyString.h"

void __stdcall SSWR::AVIRead::AVIRMySQLConnForm::OnOKClicked(AnyType userObj)
{
	Text::StringBuilderUTF8 sb;
	Text::StringBuilderUTF8 sb2;
	Text::StringBuilderUTF8 sb3;
	Text::StringBuilderUTF8 sb4;
	Text::StringBuilderUTF8 sbPort;
	NN<SSWR::AVIRead::AVIRMySQLConnForm> me = userObj.GetNN<SSWR::AVIRead::AVIRMySQLConnForm>();
	me->txtServer->GetText(sb);
	me->txtUID->GetText(sb2);
	me->txtPWD->GetText(sb3);
	me->txtDatabase->GetText(sb4);
	me->txtPort->GetText(sbPort);
	UInt16 port;

	NN<Net::MySQLTCPClient> conn;
	NN<Net::TCPClientFactory> clif = me->core->GetTCPClientFactory();
	Net::SocketUtil::AddressInfo addr;
	if (!sbPort.ToUInt16(port))
	{
		me->ui->ShowMsgOK(CSTR("Port is not valid"), CSTR("MySQL Connection"), me);
		return;
	}
	else if (!clif->GetSocketFactory()->DNSResolveIP(sb.ToCString(), addr))
	{
		me->ui->ShowMsgOK(CSTR("Error in resolving server host"), CSTR("MySQL Connection"), me);
		return;
	}
	NEW_CLASSNN(conn, Net::MySQLTCPClient(clif, me->ssl, addr, port, sb2.ToCString(), sb3.ToCString(), sb4.ToCString(), me->chkUTF8MB4->IsChecked()));
	if (conn->IsError())
	{
		conn.Delete();
		me->ui->ShowMsgOK(CSTR("Error in opening MySQL connection"), CSTR("MySQL Connection"), me);
		return;
	}
	me->conn = conn;
	me->ssl = nullptr;
	conn->SetReleaseSSL(true);
	me->SetDialogResult(UI::GUIForm::DR_OK);
}

void __stdcall SSWR::AVIRead::AVIRMySQLConnForm::OnCancelClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRMySQLConnForm> me = userObj.GetNN<SSWR::AVIRead::AVIRMySQLConnForm>();
	me->SetDialogResult(UI::GUIForm::DR_CANCEL);
}

SSWR::AVIRead::AVIRMySQLConnForm::AVIRMySQLConnForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core) : UI::GUIForm(parent, 340, 188, ui)
{
	this->SetFont(nullptr, 8.25, false);
	this->SetText(CSTR("MySQL Connection"));

	this->core = core;
	this->conn = nullptr;
	this->ssl = Net::SSLEngineFactory::Create(this->core->GetTCPClientFactory(), false);
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
	this->SetNoResize(true);

	this->lblServer = ui->NewLabel(*this, CSTR("Server"));
	this->lblServer->SetRect(4, 4, 100, 23, false);
	this->txtServer = ui->NewTextBox(*this, CSTR("127.0.0.1"));
	this->txtServer->SetRect(104, 4, 200, 23, false);
	this->lblPort = ui->NewLabel(*this, CSTR("Port"));
	this->lblPort->SetRect(4, 28, 100, 23, false);
	this->txtPort = ui->NewTextBox(*this, CSTR("3306"));
	this->txtPort->SetRect(104, 28, 100, 23, false);
	this->lblUID = ui->NewLabel(*this, CSTR("User Name"));
	this->lblUID->SetRect(4, 52, 100, 23, false);
	this->txtUID = ui->NewTextBox(*this, CSTR(""));
	this->txtUID->SetRect(104, 52, 200, 23, false);
	this->lblPWD = ui->NewLabel(*this, CSTR("Password"));
	this->lblPWD->SetRect(4, 76, 100, 23, false);
	this->txtPWD = ui->NewTextBox(*this, CSTR(""));
	this->txtPWD->SetRect(104, 76, 200, 23, false);
	this->txtPWD->SetPasswordChar('*');
	this->lblDatabase = ui->NewLabel(*this, CSTR("Database"));
	this->lblDatabase->SetRect(4, 100, 100, 23, false);
	this->txtDatabase = ui->NewTextBox(*this, CSTR(""));
	this->txtDatabase->SetRect(104, 100, 200, 23, false);
	this->lblUTF8MB4 = ui->NewLabel(*this, CSTR("UTF8MB4"));
	this->lblUTF8MB4->SetRect(4, 124, 100, 23, false);
	this->chkUTF8MB4 = ui->NewCheckBox(*this, CSTR("Enabled"), false);
	this->chkUTF8MB4->SetRect(104, 124, 200, 23, false);
	this->btnOK = ui->NewButton(*this, CSTR("OK"));
	this->btnOK->SetRect(104, 148, 75, 23, false);
	this->btnOK->HandleButtonClick(OnOKClicked, this);
	this->btnCancel = ui->NewButton(*this, CSTR("Cancel"));
	this->btnCancel->SetRect(184, 148, 75, 23, false);
	this->btnCancel->HandleButtonClick(OnCancelClicked, this);

	this->SetDefaultButton(this->btnOK);
	this->SetCancelButton(this->btnCancel);
	this->txtServer->Focus();
}

SSWR::AVIRead::AVIRMySQLConnForm::~AVIRMySQLConnForm()
{
	this->ssl.Delete();
}

void SSWR::AVIRead::AVIRMySQLConnForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}

Optional<DB::DBConn> SSWR::AVIRead::AVIRMySQLConnForm::GetDBConn() const
{
	return this->conn;
}
