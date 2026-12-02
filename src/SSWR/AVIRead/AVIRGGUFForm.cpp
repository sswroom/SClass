#include "Stdafx.h"
#include "SSWR/AVIRead/AVIRGGUFForm.h"
#include "UI/GUITabControl.h"
#include "UI/GUITabPage.h"
#include "UI/GUITextBox.h"

SSWR::AVIRead::AVIRGGUFForm::AVIRGGUFForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<AI::GGUFModel> model) : UI::GUIForm(parent, 1024, 768, ui)
{
	this->core = core;
	this->model = model;
	this->SetFont(nullptr, 8.25, false);
	this->SetDPI(core->GetMonitorHDPI(this->GetHMonitor()), core->GetMonitorDDPI(this->GetHMonitor()));
	Text::StringBuilderUTF8 sb;
	sb.AppendC(UTF8STRC("GGUF Model - "));
	sb.Append(model->GetSourceNameObj());
	this->SetText(sb.ToCString());

	NN<UI::GUITabControl> tabs = ui->NewTabControl(*this);
	tabs->SetDockType(UI::GUIControl::DockType::Fill);
	NN<UI::GUITabPage> page = tabs->AddTabPage(CSTR("Summary"));
	NN<UI::GUITextBox> text = ui->NewTextBox(page, CSTR(""), true);
	text->SetDockType(UI::GUIControl::DockType::Fill);
	text->SetReadOnly(true);
	sb.ClearStr();
	sb.AppendC(UTF8STRC("Version: "))->AppendU32(model->GetVersion());
	sb.AppendC(UTF8STRC("\r\nMetadata entries: "))->AppendU64(model->GetMetadataCount());
	sb.AppendC(UTF8STRC("\r\nTensors: "))->AppendU64(model->GetTensorCount());
	sb.AppendC(UTF8STRC("\r\nTensor data offset: "))->AppendU64(model->GetDataOffset());
	text->SetText(sb.ToCString());
	page = tabs->AddTabPage(CSTR("Metadata"));
	text = ui->NewTextBox(page, model->GetMetadata(), true);
	text->SetDockType(UI::GUIControl::DockType::Fill);
	text->SetReadOnly(true);
	page = tabs->AddTabPage(CSTR("Tensors"));
	text = ui->NewTextBox(page, model->GetTensors(), true);
	text->SetDockType(UI::GUIControl::DockType::Fill);
	text->SetReadOnly(true);
}

SSWR::AVIRead::AVIRGGUFForm::~AVIRGGUFForm()
{
	this->model.Delete();
}

void SSWR::AVIRead::AVIRGGUFForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
