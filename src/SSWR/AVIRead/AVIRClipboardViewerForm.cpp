#include "Stdafx.h"
#include "SSWR/AVIRead/AVIRClipboardViewerForm.h"
#include "UI/Clipboard.h"

void __stdcall SSWR::AVIRead::AVIRClipboardViewerForm::OnTypeSelChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRClipboardViewerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRClipboardViewerForm>();
	UInt32 fmtId = (UInt32)(UIntOS)me->lbType->GetSelectedItem().p;
	if (fmtId)
	{
		Text::StringBuilderUTF8 sb;
		me->clipboard->GetDataText(fmtId, sb);
		me->txtMain->SetText(sb.ToCString());
	}
}

SSWR::AVIRead::AVIRClipboardViewerForm::AVIRClipboardViewerForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core) : UI::GUIForm(parent, 1024, 768, ui)
{
	this->SetText(CSTR("Clipboard Viewer"));
	this->SetFont(nullptr, 8.25, false);

	this->core = core;
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
	this->lbType = ui->NewListBox(*this, false);
	this->lbType->SetRect(0, 0, 200, 23, false);
	this->lbType->SetDockType(UI::GUIControl::DockType::Left);
	this->lbType->HandleSelectionChange(OnTypeSelChg, this);
	this->hspMain = ui->NewHSplitter(*this, 3, false);
	this->txtMain = ui->NewTextBox(*this, CSTR(""), true);
	this->txtMain->SetDockType(UI::GUIControl::DockType::Fill);
	this->txtMain->SetReadOnly(true);

	NEW_CLASSNN(this->clipboard, UI::Clipboard(this->hwnd));

	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	UIntOS i;
	UIntOS j;
	UInt32 fmt;
	Data::ArrayListNative<UInt32> formats;
	this->clipboard->GetDataFormats(formats);
	i = 0;
	j = formats.GetCount();
	while (i < j)
	{
		fmt = formats.GetItem(i);
		sptr = UI::Clipboard::GetFormatName(fmt, sbuff, 256);
		this->lbType->AddItem(CSTRZP(sbuff, sptr), (void*)(IntOS)fmt);
		i++;
	}

}

SSWR::AVIRead::AVIRClipboardViewerForm::~AVIRClipboardViewerForm()
{
	this->clipboard.Delete();
}

void SSWR::AVIRead::AVIRClipboardViewerForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
