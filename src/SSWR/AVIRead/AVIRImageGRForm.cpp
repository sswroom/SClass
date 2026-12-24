#include "Stdafx.h"
#include "IO/Registry.h"
#include "Math/Math_C.h"
#include "SSWR/AVIRead/AVIRImageGRForm.h"
#include "Text/MyString.h"

void __stdcall SSWR::AVIRead::AVIRImageGRForm::OnHOfstChanged(AnyType userObj, UIntOS newPos)
{
	NN<SSWR::AVIRead::AVIRImageGRForm> me = userObj.GetNN<SSWR::AVIRead::AVIRImageGRForm>();
	IntOS hOfst;
	IntOS vOfst;
	IntOS level;
	Int32 status;
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	if (!me->modifying && me->currLayer != INVALID_INDEX && me->grFilter->GetParameter(me->currLayer, hOfst, vOfst, level, status))
	{
		me->grFilter->SetParameter(me->currLayer, (IntOS)newPos - 100, vOfst, level, status);
		me->UpdatePreview();
		sptr = Text::StrIntOS(sbuff, (IntOS)newPos - 100);
		me->txtHOfst->SetText(CSTRZP(sbuff, sptr));
	}
}

void __stdcall SSWR::AVIRead::AVIRImageGRForm::OnVOfstChanged(AnyType userObj, UIntOS newPos)
{
	NN<SSWR::AVIRead::AVIRImageGRForm> me = userObj.GetNN<SSWR::AVIRead::AVIRImageGRForm>();
	IntOS hOfst;
	IntOS vOfst;
	IntOS level;
	Int32 status;
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	if (!me->modifying && me->currLayer != INVALID_INDEX && me->grFilter->GetParameter(me->currLayer, hOfst, vOfst, level, status))
	{
		me->grFilter->SetParameter(me->currLayer, hOfst, (IntOS)newPos - 100, level, status);
		me->UpdatePreview();
		sptr = Text::StrIntOS(sbuff, (IntOS)newPos - 100);
		me->txtVOfst->SetText(CSTRZP(sbuff, sptr));
	}
}

void __stdcall SSWR::AVIRead::AVIRImageGRForm::OnLevelChanged(AnyType userObj, UIntOS newPos)
{
	NN<SSWR::AVIRead::AVIRImageGRForm> me = userObj.GetNN<SSWR::AVIRead::AVIRImageGRForm>();
	IntOS hOfst;
	IntOS vOfst;
	IntOS level;
	Int32 status;
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	if (!me->modifying && me->currLayer != INVALID_INDEX && me->grFilter->GetParameter(me->currLayer, hOfst, vOfst, level, status))
	{
		me->grFilter->SetParameter(me->currLayer, hOfst, vOfst, (IntOS)newPos - 100, status);
		me->UpdatePreview();
		sptr=  Text::StrIntOS(sbuff, (IntOS)newPos - 100);
		me->txtLevel->SetText(CSTRZP(sbuff, sptr));
	}
}

void __stdcall SSWR::AVIRead::AVIRImageGRForm::OnTypeChanged(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRImageGRForm> me = userObj.GetNN<SSWR::AVIRead::AVIRImageGRForm>();
	IntOS hOfst;
	IntOS vOfst;
	IntOS level;
	Int32 status;
	if (!me->modifying && me->currLayer != INVALID_INDEX && me->grFilter->GetParameter(me->currLayer, hOfst, vOfst, level, status))
	{
		status = ((status & ~3) | (Int32)(UInt32)me->cboType->GetSelectedIndex());
		me->grFilter->SetParameter(me->currLayer, hOfst, vOfst, level, status);
		me->UpdatePreview();
	}
}

void __stdcall SSWR::AVIRead::AVIRImageGRForm::OnEnableChanged(AnyType userObj, Bool newVal)
{
	NN<SSWR::AVIRead::AVIRImageGRForm> me = userObj.GetNN<SSWR::AVIRead::AVIRImageGRForm>();
	IntOS hOfst;
	IntOS vOfst;
	IntOS level;
	Int32 status;
	if (!me->modifying && me->currLayer != INVALID_INDEX && me->grFilter->GetParameter(me->currLayer, hOfst, vOfst, level, status))
	{
		if (newVal)
		{
			status = status & ~4;
		}
		else
		{
			status = status | 4;
		}
		me->grFilter->SetParameter(me->currLayer, hOfst, vOfst, level, status);
		me->UpdatePreview();
	}
}

void __stdcall SSWR::AVIRead::AVIRImageGRForm::OnAddLayerClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRImageGRForm> me = userObj.GetNN<SSWR::AVIRead::AVIRImageGRForm>();
	me->grFilter->AddLayer();
	me->UpdateLayers();
}

void __stdcall SSWR::AVIRead::AVIRImageGRForm::OnRemoveLayerClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRImageGRForm> me = userObj.GetNN<SSWR::AVIRead::AVIRImageGRForm>();
	if (me->currLayer != INVALID_INDEX)
	{
		me->grFilter->RemoveLayer(me->currLayer);
		me->UpdateLayers();
	}
}

void __stdcall SSWR::AVIRead::AVIRImageGRForm::OnLayersChanged(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRImageGRForm> me = userObj.GetNN<SSWR::AVIRead::AVIRImageGRForm>();
	me->currLayer = (UIntOS)me->lbLayers->GetSelectedIndex();
	if (me->currLayer != INVALID_INDEX)
	{
		IntOS hOfst;
		IntOS vOfst;
		IntOS level;
		Int32 status;
		UTF8Char sbuff[32];
		UnsafeArray<UTF8Char> sptr;
		if (me->grFilter->GetParameter(me->currLayer, hOfst, vOfst, level, status))
		{
			me->modifying = true;
			sptr = Text::StrIntOS(sbuff, hOfst);
			me->txtHOfst->SetText(CSTRZP(sbuff, sptr));
			me->hsbHOfst->SetPos((UIntOS)(hOfst + 100));
			sptr = Text::StrIntOS(sbuff, vOfst);
			me->txtVOfst->SetText(CSTRZP(sbuff, sptr));
			me->hsbVOfst->SetPos((UIntOS)(vOfst + 100));
			sptr = Text::StrIntOS(sbuff, level);
			me->txtLevel->SetText(CSTRZP(sbuff, sptr));
			me->hsbLevel->SetPos((UIntOS)(level + 100));
			me->cboType->SetSelectedIndex(status & 3);
			me->chkEnable->SetChecked((status & 4) == 0);
			me->modifying = false;
		}
	}
}

void __stdcall SSWR::AVIRead::AVIRImageGRForm::OnOKClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRImageGRForm> me = userObj.GetNN<SSWR::AVIRead::AVIRImageGRForm>();
	if (me->srcImg->info.pf == Media::PF_B8G8R8)
	{
		me->srcImg->ToB8G8R8A8();
		me->destImg->ToB8G8R8A8();
	}
	if (me->srcImg->info.pf == Media::PF_B8G8R8A8)
	{
		me->grFilter->ProcessImage32(me->srcImg->data, me->destImg->data, me->srcImg->info.dispSize.x, me->srcImg->info.dispSize.y, (IntOS)(me->srcImg->info.storeSize.x * (me->srcImg->info.storeBPP >> 3)), (IntOS)(me->destImg->info.storeSize.x * (me->srcImg->info.storeBPP >> 3)));
		me->previewCtrl->SetImage(me->destImg.Ptr(), true);
	}
	else if (me->srcImg->info.pf == Media::PF_LE_B16G16R16A16)
	{
		me->grFilter->ProcessImage64(me->srcImg->data, me->destImg->data, me->srcImg->info.dispSize.x, me->srcImg->info.dispSize.y, (IntOS)(me->srcImg->info.storeSize.x * (me->srcImg->info.storeBPP >> 3)), (IntOS)(me->destImg->info.storeSize.x * (me->srcImg->info.storeBPP >> 3)));
		me->previewCtrl->SetImage(me->destImg.Ptr(), true);
	}
	me->SetDialogResult(UI::GUIForm::DR_OK);
}

void __stdcall SSWR::AVIRead::AVIRImageGRForm::OnCancelClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRImageGRForm> me = userObj.GetNN<SSWR::AVIRead::AVIRImageGRForm>();
	me->SetDialogResult(UI::GUIForm::DR_CANCEL);
}

void SSWR::AVIRead::AVIRImageGRForm::UpdatePreview()
{
	NN<Media::StaticImage> srcPrevImg;
	NN<Media::StaticImage> destPrevImg;
	if (this->srcPrevImg.SetTo(srcPrevImg) && this->destPrevImg.SetTo(destPrevImg))
	{
		if (srcPrevImg->info.pf == Media::PF_B8G8R8A8)
		{
			this->grFilter->ProcessImage32(srcPrevImg->data, destPrevImg->data, srcPrevImg->info.dispSize.x, srcPrevImg->info.dispSize.y, (IntOS)(srcPrevImg->info.storeSize.x * (srcPrevImg->info.storeBPP >> 3)), (IntOS)(destPrevImg->info.storeSize.x * (srcPrevImg->info.storeBPP >> 3)));
		}
		else if (srcPrevImg->info.pf == Media::PF_LE_B16G16R16A16)
		{
			this->grFilter->ProcessImage64(srcPrevImg->data, destPrevImg->data, srcPrevImg->info.dispSize.x, srcPrevImg->info.dispSize.y, (IntOS)(srcPrevImg->info.storeSize.x * (srcPrevImg->info.storeBPP >> 3)), (IntOS)(destPrevImg->info.storeSize.x * (srcPrevImg->info.storeBPP >> 3)));
		}
		this->previewCtrl->SetImage(this->destPrevImg, true);
	}
}

void SSWR::AVIRead::AVIRImageGRForm::UpdateLayers()
{
	UIntOS i;
	UIntOS j;
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	this->lbLayers->ClearItems();
	this->currLayer = INVALID_INDEX;
	i = 0;
	j = this->grFilter->GetLayerCount();
	while (i < j)
	{
		sptr = Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("Layer ")), i + 1);
		this->lbLayers->AddItem(CSTRZP(sbuff, sptr), (void*)i);
		i++;
	}
}

SSWR::AVIRead::AVIRImageGRForm::AVIRImageGRForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<Media::StaticImage> srcImg, NN<Media::StaticImage> destImg, NN<UI::GUIPictureBoxDD> previewCtrl) : UI::GUIForm(parent, 640, 480, ui)
{
	this->SetFont(nullptr, 8.25, false);
	this->SetText(CSTR("GR Filter"));

	this->core = core;
	this->currLayer = INVALID_INDEX;
	this->srcImg = srcImg;
	this->destImg = destImg;
	this->previewCtrl = previewCtrl;
	NEW_CLASSNN(this->grFilter, Media::GRFilter());
	this->srcPrevImg = this->previewCtrl->CreatePreviewImage(this->srcImg);
	NN<Media::StaticImage> img;
	if (this->srcPrevImg.SetTo(img))
	{
		this->destPrevImg = img->CreateStaticImage();
	}
	else
	{
		this->destPrevImg = nullptr;
	}
	this->modifying = false;
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));

	this->pnlLayers = ui->NewPanel(*this);
	this->pnlLayers->SetRect(0, 0, 200, 23, false);
	this->pnlLayers->SetDockType(UI::GUIControl::DockType::Left);
	this->btnAddLayer = ui->NewButton(this->pnlLayers, CSTR("New Layer"));
	this->btnAddLayer->SetRect(0, 0, 100, 23, false);
	this->btnAddLayer->SetDockType(UI::GUIControl::DockType::Bottom);
	this->btnAddLayer->HandleButtonClick(OnAddLayerClicked, this);
	this->lbLayers = ui->NewListBox(this->pnlLayers, false);
	this->lbLayers->SetDockType(UI::GUIControl::DockType::Fill);
	this->lbLayers->HandleSelectionChange(OnLayersChanged, this);
	this->hspLayers = ui->NewHSplitter(*this, 3, false);
	this->pnlSetting = ui->NewPanel(*this);
	this->pnlSetting->SetDockType(UI::GUIControl::DockType::Fill);
	this->btnRemoveLayer = ui->NewButton(this->pnlSetting, CSTR("Remove Layer"));
	this->btnRemoveLayer->SetRect(4, 4, 75, 23, false);
	this->btnRemoveLayer->HandleButtonClick(OnRemoveLayerClicked, this);
	this->lblHOfst = ui->NewLabel(this->pnlSetting, CSTR("H Offset"));
	this->lblHOfst->SetRect(4, 28, 100, 23, false);
	this->hsbHOfst = ui->NewHScrollBar(this->pnlSetting, 16);
	this->hsbHOfst->SetRect(104, 28, 300, 23, false);
	this->hsbHOfst->InitScrollBar(0, 210, 100, 10);
	this->hsbHOfst->HandlePosChanged(OnHOfstChanged, this);
	this->txtHOfst = ui->NewTextBox(this->pnlSetting, CSTR("0"));
	this->txtHOfst->SetRect(404, 28, 100, 23, false);
	this->txtHOfst->SetReadOnly(true);
	this->lblVOfst = ui->NewLabel(this->pnlSetting, CSTR("V Offset"));
	this->lblVOfst->SetRect(4, 52, 100, 23, false);
	this->hsbVOfst = ui->NewHScrollBar(this->pnlSetting, 16);
	this->hsbVOfst->SetRect(104, 52, 300, 23, false);
	this->hsbVOfst->InitScrollBar(0, 210, 100, 10);
	this->hsbVOfst->HandlePosChanged(OnVOfstChanged, this);
	this->txtVOfst = ui->NewTextBox(this->pnlSetting, CSTR("0"));
	this->txtVOfst->SetRect(404, 52, 100, 23, false);
	this->txtVOfst->SetReadOnly(true);
	this->lblLevel = ui->NewLabel(this->pnlSetting, CSTR("Level"));
	this->lblLevel->SetRect(4, 76, 100, 23, false);
	this->hsbLevel = ui->NewHScrollBar(this->pnlSetting, 16);
	this->hsbLevel->SetRect(104, 76, 300, 23, false);
	this->hsbLevel->InitScrollBar(0, 210, 100, 10);
	this->hsbLevel->HandlePosChanged(OnLevelChanged, this);
	this->txtLevel = ui->NewTextBox(this->pnlSetting, CSTR("0"));
	this->txtLevel->SetRect(404, 76, 100, 23, false);
	this->txtLevel->SetReadOnly(true);
	this->lblType = ui->NewLabel(this->pnlSetting, CSTR("Type"));
	this->lblType->SetRect(4, 100, 100, 23, false);
	this->cboType = ui->NewComboBox(this->pnlSetting, false);
	this->cboType->SetRect(104, 100, 150, 23, false);
	this->cboType->AddItem(CSTR("H GR"), 0);
	this->cboType->AddItem(CSTR("V GR"), 0);
	this->cboType->AddItem(CSTR("HV GR"), 0);
	this->cboType->HandleSelectionChange(OnTypeChanged, this);
	this->chkEnable = ui->NewCheckBox(this->pnlSetting, CSTR("Enabled"), true);
	this->chkEnable->SetRect(104, 124, 200, 23, false);
	this->chkEnable->HandleCheckedChange(OnEnableChanged, this);

	this->btnCancel = ui->NewButton(this->pnlSetting, CSTR("Cancel"));
	this->btnCancel->SetRect(104, 156, 75, 23, false);
	this->btnCancel->HandleButtonClick(OnCancelClicked, this);
	this->btnOK = ui->NewButton(this->pnlSetting, CSTR("OK"));
	this->btnOK->SetRect(184, 156, 75, 23, false);
	this->btnOK->HandleButtonClick(OnOKClicked, this);
	this->SetDefaultButton(this->btnOK);
	this->SetCancelButton(this->btnCancel);
}

SSWR::AVIRead::AVIRImageGRForm::~AVIRImageGRForm()
{
	this->grFilter.Delete();
	this->srcPrevImg.Delete();
	this->destPrevImg.Delete();
}

void SSWR::AVIRead::AVIRImageGRForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
