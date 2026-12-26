#include "Stdafx.h"
#include "Math/CSys/CoordinateSystemManager.h"
#include "Math/CSys/GeographicCoordinateSystem.h"
#include "Math/CSys/ProjectedCoordinateSystem.h"
#include "SSWR/AVIRead/AVIRGISCSysForm.h"

void __stdcall SSWR::AVIRead::AVIRGISCSysForm::OnOKClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRGISCSysForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISCSysForm>();
	if (me->radGeo->IsSelected())
	{
		UIntOS i = me->cboGeo->GetSelectedIndex();
		if (i != INVALID_INDEX)
		{
			Math::CSys::CoordinateSystemManager::GeoCoordSysType gcst = (Math::CSys::CoordinateSystemManager::GeoCoordSysType)me->cboGeo->GetItem(i).GetIntOS();
			me->outCSys = Math::CSys::CoordinateSystemManager::CreateGeogCoordinateSystemDefName(gcst);
			me->SetDialogResult(UI::GUIForm::DR_OK);
		}
	}
	else if (me->radProj->IsSelected())
	{
		UIntOS i = me->cboProj->GetSelectedIndex();
		UnsafeArray<const UTF8Char> projName;
		if (i != INVALID_INDEX && me->cboProj->GetItem(i).GetArrayOpt<const UTF8Char>().SetTo(projName))
		{
			UIntOS len = Text::StrCharCnt(projName);
			me->outCSys = Math::CSys::CoordinateSystemManager::CreateProjCoordinateSystem(Text::CStringZ(projName, len), Text::CStringZ(projName, len));
			if (me->outCSys.NotNull())
			{
				me->SetDialogResult(UI::GUIForm::DR_OK);
			}
		}
	}
}
void __stdcall SSWR::AVIRead::AVIRGISCSysForm::OnCancelClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRGISCSysForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISCSysForm>();
	me->SetDialogResult(UI::GUIForm::DR_CANCEL);
}

void __stdcall SSWR::AVIRead::AVIRGISCSysForm::OnGeoSelChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRGISCSysForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISCSysForm>();
	me->radGeo->Select();
}

void __stdcall SSWR::AVIRead::AVIRGISCSysForm::OnProjSelChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRGISCSysForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISCSysForm>();
	me->radProj->Select();
}

SSWR::AVIRead::AVIRGISCSysForm::AVIRGISCSysForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, Math::RectAreaDbl bounds, Optional<Math::CSys::CoordinateSystem> csys) : UI::GUIForm(parent, 640, 480, ui)
{
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;

	this->SetText(CSTR("Coordinate System"));
	this->SetFont(nullptr, 8.25, false);

	this->core = core;
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
	this->oriCSys = csys;
	this->outCSys = nullptr;

	this->pnlBounds = ui->NewPanel(*this);
	this->pnlBounds->SetRect(0, 0, 100, 51, false);
	this->pnlBounds->SetDockType(UI::GUIControl::DockType::Top);
	this->lblBounds = ui->NewLabel(this->pnlBounds, CSTR("Bounds"));
	this->lblBounds->SetRect(4, 4, 100, 23, false);
	this->lblMin = ui->NewLabel(this->pnlBounds, CSTR("Min"));
	this->lblMin->SetRect(104, 4, 100, 23, false);
	sptr = Text::StrDouble(sbuff, bounds.min.x);
	this->txtMinX = ui->NewTextBox(this->pnlBounds, CSTRZP(sbuff, sptr));
	this->txtMinX->SetRect(204, 4, 100, 23, false);
	this->txtMinX->SetReadOnly(true);
	sptr = Text::StrDouble(sbuff, bounds.min.y);
	this->txtMinY = ui->NewTextBox(this->pnlBounds, CSTRZP(sbuff, sptr));
	this->txtMinY->SetRect(304, 4, 100, 23, false);
	this->txtMinY->SetReadOnly(true);
	this->lblMax = ui->NewLabel(this->pnlBounds, CSTR("Max"));
	this->lblMax->SetRect(104, 28, 100, 23, false);
	sptr = Text::StrDouble(sbuff, bounds.max.x);
	this->txtMaxX = ui->NewTextBox(this->pnlBounds, CSTRZP(sbuff, sptr));
	this->txtMaxX->SetRect(204, 28, 100, 23, false);
	this->txtMaxX->SetReadOnly(true);
	sptr = Text::StrDouble(sbuff, bounds.max.y);
	this->txtMaxY = ui->NewTextBox(this->pnlBounds, CSTRZP(sbuff, sptr));
	this->txtMaxY->SetRect(304, 28, 100, 23, false);
	this->txtMaxY->SetReadOnly(true);
	this->txtCurrCSys = ui->NewTextBox(*this, CSTR(""), true);
	this->txtCurrCSys->SetRect(0, 0, 100, 240, false);
	this->txtCurrCSys->SetDockType(UI::GUIControl::DockType::Top);
	this->txtCurrCSys->SetReadOnly(true);
	this->pnlSel = ui->NewPanel(*this);
	this->pnlSel->SetRect(0, 0, 300, 23, false);
	this->pnlSel->SetDockType(UI::GUIControl::DockType::Left);
	this->radGeo = ui->NewRadioButton(this->pnlSel, CSTR("Geographic CS"), true);
	this->radGeo->SetRect(0, 4, 100, 23, false);
	this->cboGeo = ui->NewComboBox(this->pnlSel, false);
	this->cboGeo->SetRect(100, 4, 200, 23, false);
	this->cboGeo->HandleSelectionChange(OnGeoSelChg, this);
	this->radProj = ui->NewRadioButton(this->pnlSel, CSTR("Projected CS"), false);
	this->radProj->SetRect(0, 28, 100, 23, false);
	this->cboProj = ui->NewComboBox(this->pnlSel, false);
	this->cboProj->SetRect(100, 28, 200, 23, false);
	this->cboProj->HandleSelectionChange(OnProjSelChg, this);
	this->btnOK = ui->NewButton(this->pnlSel, CSTR("OK"));
	this->btnOK->SetRect(70, 52, 75, 23, false);
	this->btnOK->HandleButtonClick(OnOKClicked, this);
	this->btnCancel = ui->NewButton(this->pnlSel, CSTR("Cancel"));
	this->btnCancel->SetRect(150, 52, 75, 23, false);
	this->btnCancel->HandleButtonClick(OnCancelClicked, this);
	this->pnlInfo = ui->NewPanel(*this);
	this->pnlInfo->SetDockType(UI::GUIControl::DockType::Fill);

	this->SetDefaultButton(this->btnOK);
	this->SetCancelButton(this->btnCancel);
	UIntOS i;
	UIntOS j;
	Data::ArrayListNative<Math::CSys::CoordinateSystemManager::GeoCoordSysType> gcsysList;
	Data::ArrayListArr<const UTF8Char> pcsysList;
	Math::CSys::CoordinateSystemManager::GetGeogCoordinateSystems(gcsysList);
	Math::CSys::CoordinateSystemManager::GetProjCoordinateSystemNames(pcsysList);

	Text::StringBuilderUTF8 sb;
	i = 0;
	j = gcsysList.GetCount();
	while (i < j)
	{
		this->cboGeo->AddItem(Math::CSys::CoordinateSystemManager::GeoCoordSysTypeGetName(gcsysList.GetItem(i)), (void*)(IntOS)gcsysList.GetItem(i));
		i++;
	}
	if (j > 0)
	{
		this->cboGeo->SetSelectedIndex(0);
	}
	i = 0;
	j = pcsysList.GetCount();
	while (i < j)
	{
		UnsafeArray<const UTF8Char> name = pcsysList.GetItemNoCheck(i);
		this->cboProj->AddItem({name, Text::StrCharCnt(name)}, (void*)pcsysList.GetItem(i).Ptr());
		i++;
	}
	if (j > 0)
	{
		this->cboProj->SetSelectedIndex(0);
	}

	sb.ClearStr();
	sb.AppendC(UTF8STRC("Current Coordinate System:\r\n"));
	NN<Math::CSys::CoordinateSystem> oriCSys;
	if (!this->oriCSys.SetTo(oriCSys))
	{
		sb.AppendC(UTF8STRC("Unknown"));
	}
	else
	{
		oriCSys->ToString(sb);
	}
	this->txtCurrCSys->SetText(sb.ToCString());
}

SSWR::AVIRead::AVIRGISCSysForm::~AVIRGISCSysForm()
{
}

void SSWR::AVIRead::AVIRGISCSysForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}

Optional<Math::CSys::CoordinateSystem> SSWR::AVIRead::AVIRGISCSysForm::GetCSys()
{
	return this->outCSys;
}
