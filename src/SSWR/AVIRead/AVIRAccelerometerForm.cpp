#include "Stdafx.h"
#include "SSWR/AVIRead/AVIRAccelerometerForm.h"
#include "Text/MyString.h"
#include "Text/MyStringFloat.h"

void __stdcall SSWR::AVIRead::AVIRAccelerometerForm::OnTimerTick(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRAccelerometerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRAccelerometerForm>();
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr;
	Math::Vector3D acc;
	if (me->motion.UpdateStatus())
	{
		acc = me->motion.GetValues();

		sptr = Text::StrDouble(sbuff, acc.xy.x);
		me->txtX->SetText(CSTRZP(sbuff, sptr));
		sptr = Text::StrDouble(sbuff, acc.xy.y);
		me->txtY->SetText(CSTRZP(sbuff, sptr));
		sptr = Text::StrDouble(sbuff, acc.zn.x);
		me->txtZ->SetText(CSTRZP(sbuff, sptr));

		if (me->currMoving != me->motion.IsMoving())
		{
			me->currMoving = !me->currMoving;
			if (me->currMoving)
			{
				me->pnlMoving->SetBGColor(0xffff0000);
			}
			else
			{
				me->pnlMoving->SetBGColor(0xff40ff40);
			}
			me->pnlMoving->Redraw();
		}
	}
	else
	{
		me->txtX->SetText(CSTR("-"));
		me->txtY->SetText(CSTR("-"));
		me->txtZ->SetText(CSTR("-"));
	}
}

SSWR::AVIRead::AVIRAccelerometerForm::AVIRAccelerometerForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<IO::SensorAccelerometer> acc) : UI::GUIForm(parent, 240, 160, ui), motion(acc, true)
{
	this->SetText(CSTR("Accelerometer"));
	this->SetFont(nullptr, 8.25, false);
	this->SetNoResize(true);
	
	this->core = core;
	this->currMoving = false;
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));

	this->lblX = ui->NewLabel(*this, CSTR("X"));
	this->lblX->SetRect(4, 4, 50, 23, false);
	this->txtX = ui->NewTextBox(*this, CSTR(""));
	this->txtX->SetRect(54, 4, 100, 23, false);
	this->txtX->SetReadOnly(true);
	this->lblY = ui->NewLabel(*this, CSTR("Y"));
	this->lblY->SetRect(4, 28, 50, 23, false);
	this->txtY = ui->NewTextBox(*this, CSTR(""));
	this->txtY->SetRect(54, 28, 100, 23, false);
	this->txtY->SetReadOnly(true);
	this->lblZ = ui->NewLabel(*this, CSTR("Z"));
	this->lblZ->SetRect(4, 52, 50, 23, false);
	this->txtZ = ui->NewTextBox(*this, CSTR(""));
	this->txtZ->SetRect(54, 52, 100, 23, false);
	this->txtZ->SetReadOnly(true);
	this->pnlMoving = ui->NewPanel(*this);
	this->pnlMoving->SetRect(0, 0, 100, 48, false);
	this->pnlMoving->SetDockType(UI::GUIControl::DockType::Bottom);
	this->pnlMoving->SetBGColor(0xff40ff40);
	this->AddTimer(500, OnTimerTick, this);
}

SSWR::AVIRead::AVIRAccelerometerForm::~AVIRAccelerometerForm()
{
}

void SSWR::AVIRead::AVIRAccelerometerForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
