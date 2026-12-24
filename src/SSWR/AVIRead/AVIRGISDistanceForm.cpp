#include "Stdafx.h"
#include "Math/Geometry/LineString.h"
#include "Math/Unit/Distance.h"
#include "SSWR/AVIRead/AVIRGISDistanceForm.h"
#include "Text/MyString.h"
#include "Text/MyStringFloat.h"

void __stdcall SSWR::AVIRead::AVIRGISDistanceForm::OnTypeSelChg(AnyType userObj, Bool newState)
{
	NN<SSWR::AVIRead::AVIRGISDistanceForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISDistanceForm>();
	me->ptList.Clear();
	me->pathDist = 0;
	me->lastMapPos = Math::Coord2DDbl(0, 0);
}

void __stdcall SSWR::AVIRead::AVIRGISDistanceForm::OnMeasureSelChg(AnyType userObj, Bool newState)
{
//	NN<SSWR::AVIRead::AVIRGISDistanceForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISDistanceForm>();
}

void __stdcall SSWR::AVIRead::AVIRGISDistanceForm::OnDistanceUnitChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRGISDistanceForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISDistanceForm>();
	me->UpdateDistDisp();
}

UI::EventState __stdcall SSWR::AVIRead::AVIRGISDistanceForm::OnMapMouseDown(AnyType userObj, Math::Coord2D<IntOS> scnPos)
{
	NN<SSWR::AVIRead::AVIRGISDistanceForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISDistanceForm>();
	if (me->radActionMeasure->IsSelected())
	{
		Math::Coord2DDbl mapPt = me->navi->ScnXY2MapXY(scnPos);
		if (me->radTypePath->IsSelected())
		{
			me->ptList.Add(mapPt.x);
			me->ptList.Add(mapPt.y);
			if (me->lastMapPos.x != 0 || me->lastMapPos.y != 0)
			{
				me->pathDist += me->csys->CalSurfaceDistance(mapPt, me->lastMapPos, Math::Unit::Distance::DU_METER);
				me->dispDist = me->pathDist;
				me->UpdateDistDisp();
			}
			me->lastMapPos = mapPt;
		}
		else
		{
			if (me->lastMapPos.x != 0 || me->lastMapPos.y != 0)
			{
				Math::Coord2DDbl pts[2];
				pts[0] = mapPt;
				pts[1] = me->lastMapPos;
				Double dist = me->csys->CalSurfaceDistance(mapPt, me->lastMapPos, Math::Unit::Distance::DU_METER);
				me->dispDist = dist;
				me->UpdateDistDisp();
				NN<Math::Geometry::LineString> pl;
				NEW_CLASSNN(pl, Math::Geometry::LineString(me->csys->GetSRID(), pts, 2, nullptr, nullptr));
				me->navi->SetSelectedVector(pl);
				me->lastMapPos = Math::Coord2DDbl(0, 0);
			}
			else
			{
				me->lastMapPos = mapPt;
				me->dispDist = 0;
				me->UpdateDistDisp();
			}
		}
		return UI::EventState::StopEvent;
	}
	return UI::EventState::ContinueEvent;
}

UI::EventState __stdcall SSWR::AVIRead::AVIRGISDistanceForm::OnMapMouseMove(AnyType userObj, Math::Coord2D<IntOS> scnPos)
{
	NN<SSWR::AVIRead::AVIRGISDistanceForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISDistanceForm>();
	if ((me->lastMapPos.x != 0 || me->lastMapPos.y != 0) && me->radActionMeasure->IsSelected())
	{
		Math::Coord2DDbl mapPt = me->navi->ScnXY2MapXY(scnPos);

		Double dist = me->csys->CalSurfaceDistance(mapPt, me->lastMapPos, Math::Unit::Distance::DU_METER);
		me->dispDist = me->pathDist + dist;
		me->UpdateDistDisp();

		if (me->radTypePath->IsSelected())
		{
			NN<Math::Geometry::LineString> pl;
			UnsafeArray<Math::Coord2DDbl> pts;
			UIntOS i;
			UIntOS j;
			NEW_CLASSNN(pl, Math::Geometry::LineString(me->csys->GetSRID(), (me->ptList.GetCount() >> 1) + 1, false, false));
			pts = pl->GetPointList(j);
			i = 0;
			j = me->ptList.GetCount() >> 1;
			while (i < j)
			{
				pts[i].x = me->ptList.GetItem((i << 1));
				pts[i].y = me->ptList.GetItem((i << 1) + 1);
				i++;
			}
			pts[j] = mapPt;
			me->navi->SetSelectedVector(pl);
		}
		else
		{
			NN<Math::Geometry::LineString> pl;
			Math::Coord2DDbl pts[2];
			pts[0] = mapPt;
			pts[1] = me->lastMapPos;
			NEW_CLASSNN(pl, Math::Geometry::LineString(me->csys->GetSRID(), pts, 2, nullptr, nullptr));
			me->navi->SetSelectedVector(pl);
		}
	}
	return UI::EventState::ContinueEvent;
}

void SSWR::AVIRead::AVIRGISDistanceForm::UpdateDistDisp()
{
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrDouble(sbuff, Math::Unit::Distance::Convert(Math::Unit::Distance::DU_METER, (Math::Unit::Distance::DistanceUnit)this->cboDistanceUnit->GetSelectedItem().GetIntOS(), this->dispDist));
	this->txtDistance->SetText(CSTRZP(sbuff, sptr));
}

SSWR::AVIRead::AVIRGISDistanceForm::AVIRGISDistanceForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<AVIRMapNavigator> navi) : UI::GUIForm(parent, 320, 360, ui)
{
	this->core = core;
	this->navi = navi;
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
	this->SetText(CSTR("Distance Tool"));
	this->SetFont(nullptr, 8.25, false);
	this->SetNoResize(true);
	this->SetAlwaysOnTop(true);
	this->pathDist = 0;
	this->dispDist = 0;
	this->lastMapPos = {0, 0};
	this->csys = this->navi->GetCoordinateSystem()->Clone();

	this->lblType = ui->NewLabel(*this, CSTR("Type"));
	this->lblType->SetRect(4, 4, 100, 23, false);
	this->pnlType = ui->NewPanel(*this);
	this->pnlType->SetRect(104, 4, 200, 24, false);
	this->radTypeLine = ui->NewRadioButton(this->pnlType, CSTR("Line"), true);
	this->radTypeLine->SetRect(0, 0, 100, 23, false);
	this->radTypePath = ui->NewRadioButton(this->pnlType, CSTR("Path"), false);
	this->radTypePath->SetRect(100, 0, 100, 23, false);
	this->radTypePath->HandleSelectedChange(OnTypeSelChg, this);
	this->lblAction = ui->NewLabel(*this, CSTR("Action"));
	this->lblAction->SetRect(4, 28, 100, 23, false);
	this->pnlAction = ui->NewPanel(*this);
	this->pnlAction->SetRect(104, 28, 200, 24, false);
	this->radActionPause = ui->NewRadioButton(this->pnlAction, CSTR("Pause"), false);
	this->radActionPause->SetRect(0, 0, 100, 23, false);
	this->radActionMeasure = ui->NewRadioButton(this->pnlAction, CSTR("Measure"), true);
	this->radActionMeasure->SetRect(100, 0, 100, 23, false);
	this->radActionMeasure->HandleSelectedChange(OnMeasureSelChg, this);
	this->lblDistance = ui->NewLabel(*this, CSTR("Distance"));
	this->lblDistance->SetRect(4, 52, 100, 23, false);
	this->txtDistance = ui->NewTextBox(*this, CSTR(""));
	this->txtDistance->SetRect(104, 52, 140, 23, false);
	this->txtDistance->SetReadOnly(true);
	this->cboDistanceUnit = ui->NewComboBox(*this, false);
	this->cboDistanceUnit->SetRect(244, 52, 60, 23, false);
	this->cboDistanceUnit->HandleSelectionChange(OnDistanceUnitChg, this);
	
	UIntOS i;
	Math::Unit::Distance::DistanceUnit du = Math::Unit::Distance::DU_FIRST;
	while (du <= Math::Unit::Distance::DU_LAST)
	{
		i = this->cboDistanceUnit->AddItem(Math::Unit::Distance::GetUnitShortName(du), (void*)(IntOS)du);
		if (du == Math::Unit::Distance::DU_METER)
		{
			this->cboDistanceUnit->SetSelectedIndex(i);
		}
		du = (Math::Unit::Distance::DistanceUnit)(du + 1);
	}
	this->navi->HandleMapMouseLDown(OnMapMouseDown, this);
	this->navi->HandleMapMouseMove(OnMapMouseMove, this);
}

SSWR::AVIRead::AVIRGISDistanceForm::~AVIRGISDistanceForm()
{
	this->csys.Delete();
	this->navi->UnhandleMapMouse(this);
}

void SSWR::AVIRead::AVIRGISDistanceForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
