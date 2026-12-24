#include "Stdafx.h"
#include "DB/DBConn.h"
#include "IO/Path.h"
#include "SSWR/AVIRead/AVIRMySQLConnForm.h"
#include "SSWR/AVIRead/AVIRODBCDSNForm.h"
#include "SSWR/AVIRead/AVIRRESTfulForm.h"
#include "Sync/ThreadUtil.h"
#include "Text/MyString.h"
#include "Text/StringBuilderUTF8.h"

void __stdcall SSWR::AVIRead::AVIRRESTfulForm::OnDatabaseMySQLClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRRESTfulForm> me = userObj.GetNN<SSWR::AVIRead::AVIRRESTfulForm>();
	SSWR::AVIRead::AVIRMySQLConnForm frm(nullptr, me->GetUI(), me->core);
	if (frm.ShowDialog(me) == UI::GUIForm::DR_OK)
	{
		me->dbCache.Delete();
		me->dbModel.Delete();
		me->db.Delete();
		me->dbConn.Delete();
		me->dbConn = frm.GetDBConn();
		me->InitDB();
	}
}

void __stdcall SSWR::AVIRead::AVIRRESTfulForm::OnDatabaseODBCDSNClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRRESTfulForm> me = userObj.GetNN<SSWR::AVIRead::AVIRRESTfulForm>();
	SSWR::AVIRead::AVIRODBCDSNForm frm(nullptr, me->GetUI(), me->core);
	if (frm.ShowDialog(me) == UI::GUIForm::DR_OK)
	{
		me->dbCache.Delete();
		me->dbModel.Delete();
		me->db.Delete();
		me->dbConn.Delete();
		me->dbConn = frm.GetDBConn();
		me->InitDB();
	}
}

void __stdcall SSWR::AVIRead::AVIRRESTfulForm::OnStartClick(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRRESTfulForm> me = userObj.GetNN<SSWR::AVIRead::AVIRRESTfulForm>();
	if (me->svr.NotNull())
	{
		return;
	}
	NN<DB::DBModel> dbModel;
	NN<DB::DBCache> dbCache;
	if (me->dbConn.IsNull() || !me->dbModel.SetTo(dbModel) || !me->dbCache.SetTo(dbCache))
	{
		me->ui->ShowMsgOK(CSTR("No database is connected"), CSTR("RESTful Server"), me);
		return;
	}
	UInt16 port = 0;
	Bool valid = true;
	Text::StringBuilderUTF8 sb;
	me->txtPort->GetText(sb);
	if (sb.ToUInt16(port) && port > 0 && port <= 65535)
	{
		NN<Net::WebServer::WebListener> svr;
		NN<Net::WebServer::RESTfulHandler> restHdlr;
		NEW_CLASSNN(restHdlr, Net::WebServer::RESTfulHandler(dbCache));
		NEW_CLASSNN(svr, Net::WebServer::WebListener(me->core->GetTCPClientFactory(), nullptr, restHdlr, port, 120, 2, Sync::ThreadUtil::GetThreadCnt(), CSTR("sswr"), me->chkAllowProxy->IsChecked(), me->chkAllowKA->IsChecked()?Net::WebServer::KeepAlive::Always:Net::WebServer::KeepAlive::Default, false));
		if (svr->IsError())
		{
			valid = false;
			svr.Delete();
			restHdlr.Delete();
			me->ui->ShowMsgOK(CSTR("Error in listening to port"), CSTR("RESTful Server"), me);
		}
		else
		{
			me->restHdlr = restHdlr;
			me->svr = svr;
			sb.ClearStr();
			me->txtLogDir->GetText(sb);
			if (sb.GetEndPtr()[-1] != IO::Path::PATH_SEPERATOR)
			{
				sb.AppendUTF8Char(IO::Path::PATH_SEPERATOR);
			}
			sb.AppendC(UTF8STRC("Acccess"));

			if (!me->chkSkipLog->IsChecked())
			{
				me->log.AddFileLog(sb.ToCString(), IO::LogHandler::LogType::PerDay, IO::LogHandler::LogGroup::PerMonth, IO::LogHandler::LogLevel::Raw, "yyyy-MM-dd HH:mm:ss.fff", false);
				svr->SetAccessLog(&me->log, IO::LogHandler::LogLevel::Raw);
				NN<UI::ListBoxLogger> logger;
				NEW_CLASSNN(logger, UI::ListBoxLogger(me, me->lbLog, 500, true));
				me->logger = logger;
				me->log.AddLogHandler(logger, IO::LogHandler::LogLevel::Raw);
			}

			me->lvTable->ClearItems();
			Data::ArrayListObj<Text::CString> tableNames;
			Text::CStringNN tableName;
			UTF8Char sbuff[32];
			UnsafeArray<UTF8Char> sptr;
			UIntOS i;
			UIntOS j;
			UIntOS k;
			dbModel->GetTableNames(tableNames);
			i = 0;
			j = tableNames.GetCount();
			while (i < j)
			{
				tableName = tableNames.GetItem(i).OrEmpty();
				k = me->lvTable->AddItem(tableName, 0);
				sptr = Text::StrIntOS(sbuff, dbCache->GetRowCount(tableName));
				me->lvTable->SetSubItem(k, 1, CSTRZP(sbuff, sptr));
				i++;
			}
			
			if (!svr->Start())
			{
				valid = false;
				me->ui->ShowMsgOK(CSTR("Error in starting server"), CSTR("RESTful Server"), me);
			}
		}

		if (valid)
		{
			me->txtPort->SetReadOnly(true);
			me->txtLogDir->SetReadOnly(true);
			me->chkAllowProxy->SetEnabled(false);
			me->chkSkipLog->SetEnabled(false);
			me->chkAllowKA->SetEnabled(false);
			me->btnDatabaseMySQL->SetEnabled(false);
			me->btnDatabaseODBCDSN->SetEnabled(false);
		}
		else
		{
			me->svr.Delete();
			me->restHdlr.Delete();
			NN<UI::ListBoxLogger> logger;
			if (me->logger.SetTo(logger))
			{
				me->log.RemoveLogHandler(logger);
				me->logger.Delete();
			}
		}
	}
	else
	{
		me->ui->ShowMsgOK(CSTR("Port is not valid"), CSTR("RESTful Server"), me);
	}
}

void __stdcall SSWR::AVIRead::AVIRRESTfulForm::OnStopClick(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRRESTfulForm> me = userObj.GetNN<SSWR::AVIRead::AVIRRESTfulForm>();
	if (me->svr.IsNull())
	{
		return;
	}
	me->svr.Delete();
	me->restHdlr.Delete();
	me->logger.Delete();
	me->txtPort->SetReadOnly(false);
	me->txtLogDir->SetReadOnly(false);
	me->chkAllowProxy->SetEnabled(true);
	me->chkSkipLog->SetEnabled(true);
	me->chkAllowKA->SetEnabled(true);
	me->btnDatabaseMySQL->SetEnabled(true);
	me->btnDatabaseODBCDSN->SetEnabled(true);
}

void __stdcall SSWR::AVIRead::AVIRRESTfulForm::OnLogSel(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRRESTfulForm> me = userObj.GetNN<SSWR::AVIRead::AVIRRESTfulForm>();
	Optional<Text::String> s = me->lbLog->GetSelectedItemTextNew();
	me->txtLog->SetText(Text::String::OrEmpty(s)->ToCString());
	OPTSTR_DEL(s);
}

void SSWR::AVIRead::AVIRRESTfulForm::InitDB()
{
	NN<DB::DBTool> db;
	NN<DB::DBModel> dbModel;
	NN<DB::DBConn> dbConn;
	if (this->dbConn.SetTo(dbConn))
	{
		Text::StringBuilderUTF8 sb;
		dbConn->GetConnName(sb);
		NEW_CLASSNN(db, DB::DBTool(dbConn, false, this->log, CSTR("DB: ")));
		NEW_CLASSNN(dbModel, DB::DBModel());
		this->db = db;
		this->dbModel = dbModel;
		dbModel->LoadDatabase(db, nullptr, nullptr);
		NEW_CLASSOPT(this->dbCache, DB::DBCache(dbModel, db));
		this->txtDatabase->SetText(sb.ToCString());
	}
}

SSWR::AVIRead::AVIRRESTfulForm::AVIRRESTfulForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core) : UI::GUIForm(parent, 1024, 768, ui)
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	UIntOS i;
	this->core = core;
	this->SetText(CSTR("RESTful Server"));
	this->SetFont(nullptr, 8.25, false);
	this->svr = nullptr;
	this->logger = nullptr;
	this->db = nullptr;
	this->dbConn = nullptr;
	this->dbCache = nullptr;
	this->dbModel = nullptr;
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));

	this->tcMain = ui->NewTabControl(*this);
	this->tcMain->SetDockType(UI::GUIControl::DockType::Fill);

	this->tpControl = this->tcMain->AddTabPage(CSTR("Control"));
	this->grpParam = ui->NewGroupBox(this->tpControl, CSTR("Parameters"));
	this->grpParam->SetRect(0, 0, 620, 176, false);
	this->grpParam->SetDockType(UI::GUIControl::DockType::Top);
	this->lblPort = ui->NewLabel(this->grpParam, CSTR("Port"));
	this->lblPort->SetRect(8, 8, 100, 23, false);
	this->txtPort = ui->NewTextBox(this->grpParam, CSTR("12345"));
	this->txtPort->SetRect(108, 8, 50, 23, false);
	this->lblLogDir = ui->NewLabel(this->grpParam, CSTR("Log Path"));
	this->lblLogDir->SetRect(8, 32, 100, 23, false);
	sptr = IO::Path::GetProcessFileName(sbuff).Or(sbuff);
	i = Text::StrLastIndexOfCharC(sbuff, (UIntOS)(sptr - sbuff), IO::Path::PATH_SEPERATOR);
	sbuff[i] = IO::Path::PATH_SEPERATOR;
	sptr = Text::StrConcatC(&sbuff[i+1], UTF8STRC("log"));
	this->txtLogDir = ui->NewTextBox(this->grpParam, CSTRZP(sbuff, sptr));
	this->txtLogDir->SetRect(108, 32, 500, 23, false);
	this->lblAllowProxy = ui->NewLabel(this->grpParam, CSTR("Proxy Connection"));
	this->lblAllowProxy->SetRect(8, 56, 100, 23, false);
	this->chkAllowProxy = ui->NewCheckBox(this->grpParam, CSTR("Allow"), true);
	this->chkAllowProxy->SetRect(108, 56, 100, 23, false);
	this->lblSkipLog = ui->NewLabel(this->grpParam, CSTR("Skip Logging"));
	this->lblSkipLog->SetRect(8, 80, 100, 23, false);
	this->chkSkipLog = ui->NewCheckBox(this->grpParam, CSTR("Enable"), false);
	this->chkSkipLog->SetRect(108, 80, 100, 23, false);
	this->lblAllowKA = ui->NewLabel(this->grpParam, CSTR("Allow KA"));
	this->lblAllowKA->SetRect(8, 104, 100, 23, false);
	this->chkAllowKA = ui->NewCheckBox(this->grpParam, CSTR("Enable"), true);
	this->chkAllowKA->SetRect(108, 104, 100, 23, false);
	this->lblDatabase = ui->NewLabel(this->grpParam, CSTR("Database"));
	this->lblDatabase->SetRect(8, 128, 100, 23, false);
	this->txtDatabase = ui->NewTextBox(this->grpParam, CSTR(""));
	this->txtDatabase->SetRect(108, 128, 150, 23, false);
	this->txtDatabase->SetReadOnly(true);
	this->btnDatabaseMySQL = ui->NewButton(this->grpParam, CSTR("MySQL"));
	this->btnDatabaseMySQL->SetRect(258, 128, 75, 23, false);
	this->btnDatabaseMySQL->HandleButtonClick(OnDatabaseMySQLClicked, this);
	this->btnDatabaseODBCDSN = ui->NewButton(this->grpParam, CSTR("ODBC"));
	this->btnDatabaseODBCDSN->SetRect(338, 128, 75, 23, false);
	this->btnDatabaseODBCDSN->HandleButtonClick(OnDatabaseODBCDSNClicked, this);
	this->btnStart = ui->NewButton(this->tpControl, CSTR("Start"));
	this->btnStart->SetRect(200, 188, 75, 23, false);
	this->btnStart->HandleButtonClick(OnStartClick, this);
	this->btnStop = ui->NewButton(this->tpControl, CSTR("Stop"));
	this->btnStop->SetRect(300, 188, 75, 23, false);
	this->btnStop->HandleButtonClick(OnStopClick, this);

	this->tpTable = this->tcMain->AddTabPage(CSTR("Table"));
	this->lvTable = ui->NewListView(this->tpTable, UI::ListViewStyle::Table, 2);
	this->lvTable->SetDockType(UI::GUIControl::DockType::Fill);
	this->lvTable->SetFullRowSelect(true);
	this->lvTable->SetShowGrid(true);
	this->lvTable->AddColumn(CSTR("TableName"), 150);
	this->lvTable->AddColumn(CSTR("Row Count"), 100);

	this->tpLog = this->tcMain->AddTabPage(CSTR("Log"));
	this->txtLog = ui->NewTextBox(this->tpLog, CSTR(""));
	this->txtLog->SetRect(0, 0, 100, 23, false);
	this->txtLog->SetReadOnly(true);
	this->txtLog->SetDockType(UI::GUIControl::DockType::Bottom);
	this->lbLog = ui->NewListBox(this->tpLog, false);
	this->lbLog->SetDockType(UI::GUIControl::DockType::Fill);
	this->lbLog->HandleSelectionChange(OnLogSel, this);
}

SSWR::AVIRead::AVIRRESTfulForm::~AVIRRESTfulForm()
{
	this->svr.Delete();
	this->restHdlr.Delete();
	this->dbCache.Delete();
	this->dbModel.Delete();
	this->db.Delete();
	this->dbConn.Delete();
	NN<UI::ListBoxLogger> logger;
	if (this->logger.SetTo(logger))
	{
		this->log.RemoveLogHandler(logger);
		this->logger.Delete();
	}
}

void SSWR::AVIRead::AVIRRESTfulForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
