#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/Core.h"
#include "IO/Path.h"
#include "IO/StmData/FileData.h"
#include "Manage/ExceptionRecorder.h"
#include "Net/OSSocketFactory.h"
#include "SSWR/AVIRead/AVIRCoreWin.h"
#include "SSWR/AVIRead/AVIRSelStreamForm.h"
#include "SSWR/AVIRead/AVIRSNBDongleForm.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	NN<UI::GUICore> ui;
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;

//	MemSetBreakPoint(0x014746E8);
	MemSetLogFile(UTF8STRCPTR("Memory.log"));
	sptr = IO::Path::GetProcessFileName(sbuff).Or(sbuff);
#ifdef _WIN64
	sptr = IO::Path::AppendPath(sbuff, sptr, CSTR("SNBControl64.log"));
#else
	sptr = IO::Path::AppendPath(sbuff, sptr, CSTR("SNBControl.log"));
#endif
	Manage::ExceptionRecorder exHdlr(CSTRZP(sbuff, sptr), Manage::ExceptionRecorder::EA_CLOSE);
	if (progCtrl->CreateGUICore(progCtrl).SetTo(ui))
	{
		NN<Net::OSSocketFactory> sockf;
		NEW_CLASSNN(sockf, Net::OSSocketFactory(true));
		SSWR::AVIRead::AVIRCoreWin core(ui, sockf);
		Optional<SSWR::AVIRead::AVIRSNBDongleForm> snbFrm = nullptr;
		NN<SSWR::AVIRead::AVIRSNBDongleForm> nnsnbFrm;
		IO::LogTool log;
		{
			SSWR::AVIRead::AVIRSelStreamForm frm(nullptr, ui, core, false, nullptr, log);
			frm.SetText(CSTR("Select SNB Dongle"));
			if (frm.ShowDialog(nullptr) == UI::GUIForm::DR_OK)
			{
				NEW_CLASSNN(nnsnbFrm, SSWR::AVIRead::AVIRSNBDongleForm(nullptr, ui, core, frm.GetStream()));
				snbFrm = nnsnbFrm;
				nnsnbFrm->SetExitOnClose(true);
				nnsnbFrm->Show();
			}
		}
		if (snbFrm.NotNull())
		{
			ui->Run();
		}
		ui.Delete();
	}
	return 0;
}