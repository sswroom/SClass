#include "Stdafx.h"
#include "Math/Math_C.h"
#include "Math/Geometry/LineString.h"
#include "Math/Geometry/Polyline.h"
#include "SSWR/AVIRead/AVIRGISReplayForm.h"
#include "Sync/SimpleThread.h"
#include "Sync/ThreadUtil.h"
#include "Text/MyString.h"
#include "Text/MyStringFloat.h"
#include "Text/StringUtil.h"

typedef enum
{
	MNU_MARK_START = 101,
	MNU_MARK_END,
	MNU_MARK_COPY,
	MNU_MARK_DELETE
} MenuItems;

UInt32 __stdcall SSWR::AVIRead::AVIRGISReplayForm::AddressThread(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRGISReplayForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISReplayForm>();
	UnsafeArray<Math::Coord2DDbl> latLon;
	UIntOS recCnt;
	UIntOS i;
	UnsafeArray<Map::GPSTrack::GPSRecordFull> recs;
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<Optional<Text::String>> names;

	me->threadRunning = true;
	if (me->names.SetTo(names) && me->track->GetTrack(me->currTrackId, recCnt).SetTo(recs))
	{
		latLon = MemAllocAArr(Math::Coord2DDbl, recCnt);
		i = 0;
		while (i < recCnt)
		{
			latLon[i] = recs[i].pos;
			i++;
		}
		i = 0;
		while (!me->threadToStop && i < recCnt)
		{
			if (me->navi->ResolveAddress(sbuff, latLon[i]).SetTo(sptr))
			{
				names[i] = Text::String::New(sbuff, (UIntOS)(sptr - sbuff));
			}
			i++;
		}
		MemFreeAArr(latLon);
	}
	me->threadRunning = false;
	return 0;
}

void __stdcall SSWR::AVIRead::AVIRGISReplayForm::OnCboNameChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRGISReplayForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISReplayForm>();
	me->StopThread();
	me->currTrackId = (UIntOS)me->cboName->GetSelectedIndex();
	me->UpdateRecList();
}

void __stdcall SSWR::AVIRead::AVIRGISReplayForm::OnLbRecordChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRGISReplayForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISReplayForm>();
	UIntOS i = me->lbRecord->GetSelectedIndex();
	UIntOS recCnt = 0;
	UnsafeArray<Map::GPSTrack::GPSRecordFull> recs;
	UnsafeArray<Optional<Text::String>> names;
	NN<Text::String> s;
	if (i != INVALID_INDEX && me->track->GetTrack(me->currTrackId, recCnt).SetTo(recs))
	{
		UTF8Char sbuff[64];
		UnsafeArray<UTF8Char> sptr;
		Data::DateTime dt;
		dt.SetInstant(recs[i].recTime);
		sptr = dt.ToStringNoZone(sbuff);
		me->txtGPSTime->SetText(CSTRZP(sbuff, sptr));
		sptr = Text::StrDouble(sbuff, recs[i].pos.GetLat());
		me->txtLatitude->SetText(CSTRZP(sbuff, sptr));
		sptr = Text::StrDouble(sbuff, recs[i].pos.GetLon());
		me->txtLongitude->SetText(CSTRZP(sbuff, sptr));
		sptr = Text::StrDoubleFmt(sbuff, recs[i].altitude, "0.##########");
		me->txtAltitude->SetText(CSTRZP(sbuff, sptr));
		sptr = Text::StrDoubleFmt(sbuff, recs[i].speed, "0.##########");
		me->txtSpeedKnot->SetText(CSTRZP(sbuff, sptr));
		sptr = Text::StrDoubleFmt(sbuff, recs[i].speed * 1.852, "0.##########");
		me->txtSpeedKM->SetText(CSTRZP(sbuff, sptr));
		sptr = Text::StrDouble(sbuff, recs[i].heading);
		me->txtHeading->SetText(CSTRZP(sbuff, sptr));
		sptr = Text::StrInt32(sbuff, recs[i].valid);
		me->txtValid->SetText(CSTRZP(sbuff, sptr));
		sptr = Text::StrInt32(sbuff, recs[i].nSateViewGPS);
		me->txtNSateView->SetText(CSTRZP(sbuff, sptr));
		sptr = Text::StrInt32(sbuff, recs[i].nSateUsed);
		me->txtNSateUsed->SetText(CSTRZP(sbuff, sptr));
		if (me->names.SetTo(names))
		{
			if (!names[i].SetTo(s))
			{
				me->txtAddress->SetText(CSTR("Loading..."));
			}
			else
			{
				me->txtAddress->SetText(s->ToCString());
			}
		}
		UIntOS j;
		UIntOS k = me->track->GetExtraCount(me->currTrackId, (UIntOS)i);
		UIntOS l;
		Text::StringBuilderUTF8 sb;
		me->lvExtra->ClearItems();
		j = 0;
		while (j < k)
		{
			sb.ClearStr();
			me->track->GetExtraName(me->currTrackId, (UIntOS)i, j, sb);
			l = me->lvExtra->AddItem(sb.ToCString(), 0);
			sb.ClearStr();
			me->track->GetExtraValueStr(me->currTrackId, (UIntOS)i, j, sb);
			me->lvExtra->SetSubItem(l, 1, sb.ToCString());
			j++;
		}

		if (recs[i].heading == 0)
		{
			if (i <= 0 || (recs[i - 1].pos == recs[i].pos))
			{
				me->navi->ShowMarker(recs[i].pos);
			}
			else
			{
				me->navi->ShowMarkerDir(recs[i].pos, Math_ArcTan2(recs[i - 1].pos.GetLat() - recs[i].pos.GetLat(), recs[i].pos.GetLon() - recs[i - 1].pos.GetLon()) + Math::PI * 0.5, Math::Unit::Angle::AU_RADIAN);
			}
		}
		else
		{
			me->navi->ShowMarkerDir(recs[i].pos, recs[i].heading, Math::Unit::Angle::AU_DEGREE);
		}
		if (!recs[i].pos.IsZero())
		{
			if (!me->navi->InMap(recs[i].pos))
			{
				me->navi->PanToMap(recs[i].pos);
			}
		}
	}
}

UI::EventState __stdcall SSWR::AVIRead::AVIRGISReplayForm::OnMouseLDown(AnyType userObj, Math::Coord2D<IntOS> scnPos)
{
	NN<SSWR::AVIRead::AVIRGISReplayForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISReplayForm>();
	me->mouseDown = true;
	me->mouseDownPos = scnPos;
	return UI::EventState::ContinueEvent;
}

UI::EventState __stdcall SSWR::AVIRead::AVIRGISReplayForm::OnMouseLUp(AnyType userObj, Math::Coord2D<IntOS> scnPos)
{
	NN<SSWR::AVIRead::AVIRGISReplayForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISReplayForm>();
	if (me->mouseDown && me->mouseDownPos == scnPos)
	{
		me->mouseDown = false;
		UIntOS recCnt;
		UnsafeArray<Map::GPSTrack::GPSRecordFull> recs;
		if (me->track->GetTrack(me->currTrackId, recCnt).SetTo(recs))
		{
			Math::Coord2DDbl mapPos = me->navi->ScnXY2MapXY(scnPos);
			Double minDist = 9999999;
			UIntOS minIndex = INVALID_INDEX;
			while (recCnt-- > 0)
			{
				Math::Coord2DDbl diff = recs[recCnt].pos - mapPos;
				Double dist = diff.x * diff.x + diff.y * diff.y;
				if (dist < minDist)
				{
					minDist = dist;
					minIndex = recCnt;
				}
			}
			if (minIndex != INVALID_INDEX)
			{
				me->lbRecord->SetSelectedIndex(minIndex);
			}
		}
		return UI::EventState::ContinueEvent;
	}
	me->mouseDown = false;
	return UI::EventState::ContinueEvent;
}

UI::EventState __stdcall SSWR::AVIRead::AVIRGISReplayForm::OnLbRecordRClick(AnyType userObj, Math::Coord2D<IntOS> scnPos, UI::GUIControl::MouseButton btn)
{
	NN<SSWR::AVIRead::AVIRGISReplayForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISReplayForm>();
	me->mnuRecord->ShowMenu(me, scnPos);
	return UI::EventState::ContinueEvent;
}

void SSWR::AVIRead::AVIRGISReplayForm::FreeNames()
{
	UnsafeArray<Optional<Text::String>> names;
	NN<Text::String> s;
	if (this->names.SetTo(names))
	{
		UIntOS i = namesCnt;
		while (i-- > 0)
		{
			if (names[i].SetTo(s))
			{
				s->Release();
			}
		}
		MemFreeArr(names);
		this->names = nullptr;
	}
}

SSWR::AVIRead::AVIRGISReplayForm::AVIRGISReplayForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<Map::GPSTrack> track, NN<AVIRMapNavigator> navi) : UI::GUIForm(parent, 416, 560, ui)
{
	UTF8Char sbuff[16];
	UnsafeArray<UTF8Char> sptr;
	this->core = core;
	this->track = track;
	this->navi = navi;
	this->currTrackId = 0;
	this->names = nullptr;
	this->threadRunning = false;
	this->threadToStop = false;
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
	this->SetText(CSTR("Replay"));
	this->SetFont(nullptr, 8.25, false);

	NN<UI::GUIPanel> pnl;
	NN<UI::GUIPanel> pnl2;
	NN<UI::GUILabel> lbl;
	NN<UI::GUIHSplitter> splitter;

	pnl = ui->NewPanel(*this);
	pnl->SetRect(0, 0, 408, 24, false);
	pnl->SetDockType(UI::GUIControl::DockType::Top);
	lbl = ui->NewLabel(pnl, CSTR("Name"));
	lbl->SetRect(0, 0, 100, 23, false);
	this->cboName = ui->NewComboBox(pnl, false);
	this->cboName->SetRect(104, 0, 121, 20, false);
	this->cboName->HandleSelectionChange(OnCboNameChg, this);
	this->lblDist = ui->NewLabel(pnl, CSTR(""));
	this->lblDist->SetRect(245, 0, 200, 23, false);

	this->lbRecord = ui->NewListBox(*this, false);
	this->lbRecord->SetRect(0, 24, 150, 152, false);
	this->lbRecord->SetDockType(UI::GUIControl::DockType::Left);
	this->lbRecord->HandleSelectionChange(OnLbRecordChg, this);
	this->lbRecord->HandleRightClicked(OnLbRecordRClick, this);
	splitter = ui->NewHSplitter(*this, 3, false);
	pnl2 = ui->NewPanel(*this);
	pnl2->SetDockType(UI::GUIControl::DockType::Fill);
	pnl = ui->NewPanel(pnl2);
	pnl->SetRect(0, 0, 100, 348, false);
	pnl->SetDockType(UI::GUIControl::DockType::Top);

	lbl = ui->NewLabel(pnl, CSTR("Start Mark"));
	lbl->SetRect(0, 0, 100, 23, false);
	this->txtStartMark = ui->NewTextBox(pnl, CSTR(""));
	this->txtStartMark->SetReadOnly(true);
	this->txtStartMark->SetRect(104, 0, 148, 21, false);
	lbl = ui->NewLabel(pnl, CSTR("End Mark"));
	lbl->SetRect(0, 24, 100, 23, false);
	this->txtEndMark = ui->NewTextBox(pnl, CSTR(""));
	this->txtEndMark->SetReadOnly(true);
	this->txtEndMark->SetRect(104, 24, 148, 21, false);
	lbl = ui->NewLabel(pnl, CSTR("GPS Time"));
	lbl->SetRect(0, 80, 100, 23, false);
	this->txtGPSTime = ui->NewTextBox(pnl, CSTR(""));
	this->txtGPSTime->SetReadOnly(true);
	this->txtGPSTime->SetRect(104, 80, 148, 21, false);
	lbl = ui->NewLabel(pnl, CSTR("Latitude"));
	lbl->SetRect(0, 104, 100, 23, false);
	this->txtLatitude = ui->NewTextBox(pnl, CSTR(""));
	this->txtLatitude->SetReadOnly(true);
	this->txtLatitude->SetRect(104, 104, 128, 21, false);
	lbl = ui->NewLabel(pnl, CSTR("Longitude"));
	lbl->SetRect(0, 128, 100, 23, false);
	this->txtLongitude = ui->NewTextBox(pnl, CSTR(""));
	this->txtLongitude->SetReadOnly(true);
	this->txtLongitude->SetRect(104, 128, 128, 21, false);
	lbl = ui->NewLabel(pnl, CSTR("Altitude"));
	lbl->SetRect(0, 152, 100, 23, false);
	this->txtAltitude = ui->NewTextBox(pnl, CSTR(""));
	this->txtAltitude->SetReadOnly(true);
	this->txtAltitude->SetRect(104, 152, 128, 21, false);
	lbl = ui->NewLabel(pnl, CSTR("Speed (knot)"));
	lbl->SetRect(0, 176, 100, 23, false);
	this->txtSpeedKnot = ui->NewTextBox(pnl, CSTR(""));
	this->txtSpeedKnot->SetReadOnly(true);
	this->txtSpeedKnot->SetRect(104, 176, 128, 21, false);
	lbl = ui->NewLabel(pnl, CSTR("Speed (km/h)"));
	lbl->SetRect(0, 200, 100, 23, false);
	this->txtSpeedKM = ui->NewTextBox(pnl, CSTR(""));
	this->txtSpeedKM->SetReadOnly(true);
	this->txtSpeedKM->SetRect(104, 200, 128, 21, false);
	lbl = ui->NewLabel(pnl, CSTR("Heading"));
	lbl->SetRect(0, 224, 100, 23, false);
	this->txtHeading = ui->NewTextBox(pnl, CSTR(""));
	this->txtHeading->SetReadOnly(true);
	this->txtHeading->SetRect(104, 224, 128, 21, false);
	lbl = ui->NewLabel(pnl, CSTR("Valid"));
	lbl->SetRect(0, 248, 100, 23, false);
	this->txtValid = ui->NewTextBox(pnl, CSTR(""));
	this->txtValid->SetReadOnly(true);
	this->txtValid->SetRect(104, 248, 128, 21, false);
	lbl = ui->NewLabel(pnl, CSTR("nSateView"));
	lbl->SetRect(0, 272, 100, 23, false);
	this->txtNSateView = ui->NewTextBox(pnl, CSTR(""));
	this->txtNSateView->SetReadOnly(true);
	this->txtNSateView->SetRect(104, 272, 128, 21, false);
	lbl = ui->NewLabel(pnl, CSTR("nSateUsed"));
	lbl->SetRect(0, 296, 100, 23, false);
	this->txtNSateUsed = ui->NewTextBox(pnl, CSTR(""));
	this->txtNSateUsed->SetReadOnly(true);
	this->txtNSateUsed->SetRect(104, 296, 128, 21, false);
	this->lblAddress = ui->NewLabel(pnl, CSTR("Address"));
	this->lblAddress->SetRect(0, 320, 100, 23, false);
	this->txtAddress = ui->NewTextBox(pnl, CSTR(""));
	this->txtAddress->SetReadOnly(true);
	this->txtAddress->SetRect(104, 320, 256, 21, false);
	this->lblAddress->SetVisible(false);
	this->txtAddress->SetVisible(false);

	this->lvExtra = ui->NewListView(pnl2, UI::ListViewStyle::Table, 2);
	this->lvExtra->SetDockType(UI::GUIControl::DockType::Fill);
	this->lvExtra->SetShowGrid(true);
	this->lvExtra->SetFullRowSelect(true);
	this->lvExtra->AddColumn(CSTR("Name"), 100);
	this->lvExtra->AddColumn(CSTR("Value"), 128);

	NEW_CLASSNN(this->mnuRecord, UI::GUIPopupMenu());
	this->mnuRecord->AddItem(CSTR("Mark &Start"), MNU_MARK_START, UI::GUIMenu::KM_NONE, UI::GUIControl::GK_S);
	this->mnuRecord->AddItem(CSTR("Mark &End"), MNU_MARK_END, UI::GUIMenu::KM_NONE, UI::GUIControl::GK_E);
	this->mnuRecord->AddSeperator();
	this->mnuRecord->AddItem(CSTR("&Copy Marked"), MNU_MARK_COPY, UI::GUIMenu::KM_CONTROL, UI::GUIControl::GK_C);
	this->mnuRecord->AddItem(CSTR("&Delete Marked"), MNU_MARK_DELETE, UI::GUIMenu::KM_NONE, UI::GUIControl::GK_DELETE);

	Data::ArrayListString nameArr;
	this->track->GetTrackNames(nameArr);
	NN<Text::String> s;
	UIntOS i = 0;
	UIntOS j = nameArr.GetCount();
	while (i < j)
	{
		if (!nameArr.GetItem(i).SetTo(s))
		{
			sptr = Text::StrInt32(Text::StrConcatC(sbuff, UTF8STRC("Track")), (Int32)i);
			this->cboName->AddItem(CSTRZP(sbuff, sptr), 0);
		}
		else
		{
			this->cboName->AddItem(s, 0);
		}
		i++;
	}
	if (j > 0)
	{
		this->cboName->SetSelectedIndex(0);
	}
	navi->HandleMapMouseLDown(OnMouseLDown, this);
	navi->HandleMapMouseLUp(OnMouseLUp, this);
}

SSWR::AVIRead::AVIRGISReplayForm::~AVIRGISReplayForm()
{
	this->navi->UnhandleMapMouse(this);
	this->StopThread();
	this->mnuRecord.Delete();
	FreeNames();
}

void SSWR::AVIRead::AVIRGISReplayForm::EventMenuClicked(UInt16 cmdId)
{
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr;
	switch (cmdId)
	{
	case MNU_MARK_START:
		{
			this->startMark = (UIntOS)this->lbRecord->GetSelectedIndex();
			sbuff[0] = 0;
			sptr = this->lbRecord->GetItemText(sbuff, this->startMark).Or(sbuff);
			this->txtStartMark->SetText(CSTRZP(sbuff, sptr));
		}
		break;
	case MNU_MARK_END:
		{
			this->endMark = (UIntOS)this->lbRecord->GetSelectedIndex();
			sbuff[0] = 0;
			sptr = this->lbRecord->GetItemText(sbuff, this->endMark).Or(sbuff);
			this->txtEndMark->SetText(CSTRZP(sbuff, sptr));
		}
		break;
	case MNU_MARK_COPY:
		{
			UIntOS recCnt;
			UnsafeArray<Map::GPSTrack::GPSRecordFull> recs;
			if (this->startMark > this->endMark || !track->GetTrack(this->currTrackId, recCnt).SetTo(recs))
			{
				return;
			}
			UIntOS i;
			NN<Map::GPSTrack> newTrack;
			NEW_CLASSNN(newTrack, Map::GPSTrack(this->track->GetSourceNameObj(), this->track->GetHasAltitude(), this->track->GetCodePage(), this->track->GetName().Ptr()));
			NN<Text::String> trackName;
			if (track->GetTrackName(this->currTrackId).SetTo(trackName))
				newTrack->SetTrackName(trackName->ToCString());
			i = this->startMark;
			while (i <= this->endMark)
			{
				newTrack->AddRecord(recs[i]);
				i++;
			}
			this->navi->AddLayer(newTrack);
		}
		break;
	case MNU_MARK_DELETE:
		{
			if (this->startMark > this->endMark)
			{
				return;
			}
			if (this->track->RemoveRecordRange(this->currTrackId, this->startMark, this->endMark))
			{
				this->StopThread();
				this->UpdateRecList();
				this->navi->RedrawMap();
			}
		}
		break;
	}
}

void SSWR::AVIRead::AVIRGISReplayForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}

void SSWR::AVIRead::AVIRGISReplayForm::UpdateRecList()
{
	this->StopThread();
	UIntOS i;

	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	Data::DateTime dt;
	UnsafeArray<Optional<Text::String>> names;
	UIntOS recCnt = 0;
	UnsafeArray<Map::GPSTrack::GPSRecordFull> recs;
	if (this->track->GetTrack(this->currTrackId, recCnt).SetTo(recs))
	{
		UIntOS minIndex = INVALID_INDEX;
		Double minDist = 9999999;
		Math::Coord2DDbl mapPos = this->navi->GetMapCenter();
		Double dist = 0;
		NN<Math::CSys::CoordinateSystem> coord = this->track->GetCoordinateSystem();
		NN<Math::Geometry::LineString> pl;
		NN<Map::GetObjectSess> sess = this->track->BeginGetObject();
		if (Optional<Math::Geometry::LineString>::ConvertFrom(this->track->GetNewVectorById(sess, (Int64)this->currTrackId)).SetTo(pl))
		{
			NN<Math::Geometry::Polyline> pl2 = pl->CreatePolyline();
			dist = coord->CalDistance(pl2, pl->HasZ(), Math::Unit::Distance::DU_METER);
			pl2.Delete();
			pl.Delete();
		}
		this->track->EndGetObject(sess);
		sptr = Text::StrConcatC(Text::StrDoubleFmt(Text::StrConcatC(sbuff, UTF8STRC("Distance: ")), dist, "0.0"), UTF8STRC(" m"));
		this->lblDist->SetText(CSTRZP(sbuff, sptr));

		i = 0;
		this->lbRecord->ClearItems();
		while (i < recCnt)
		{
			dt.SetInstant(recs[i].recTime);
			sptr = dt.ToStringNoZone(sbuff);
			this->lbRecord->AddItem(CSTRZP(sbuff, sptr), 0);
			if (this->navi->InMap(recs[i].pos))
			{
				Math::Coord2DDbl diff = recs[i].pos - mapPos;
				Double d = diff.x * diff.x + diff.y * diff.y;
				if (d < minDist)
				{
					minDist = d;
					minIndex = i;
				}
			}
			i++;
		}
		this->startMark = 0;
		this->endMark = recCnt - 1;
		if (recCnt > 0)
		{
			if (minIndex != INVALID_INDEX)
			{
				this->lbRecord->SetSelectedIndex(minIndex);
			}
			else
			{
				this->lbRecord->SetSelectedIndex(0);
			}

			sbuff[0] = 0;
			sptr = this->lbRecord->GetItemText(sbuff, this->startMark).Or(sbuff);
			this->txtStartMark->SetText(CSTRZP(sbuff, sptr));
			sbuff[0] = 0;
			sptr = this->lbRecord->GetItemText(sbuff, this->endMark).Or(sbuff);
			this->txtEndMark->SetText(CSTRZP(sbuff, sptr));

			if (this->navi->HasKMap())
			{
				this->lblAddress->SetVisible(true);
				this->txtAddress->SetVisible(true);
				FreeNames();
				this->names = names = MemAllocArr(Optional<Text::String>, this->namesCnt = recCnt);
				while (recCnt-- > 0)
				{
					names[recCnt] = nullptr;
				}
				this->threadToStop = false;
				this->threadRunning = false;
				Sync::ThreadUtil::Create(AddressThread, this);
			}
		}
	}
	else
	{
		this->lbRecord->ClearItems();
	}
}

void SSWR::AVIRead::AVIRGISReplayForm::StopThread()
{
	this->threadToStop = true;
	if (this->threadRunning)
	{
		Sync::SimpleThread::Sleep(10);
	}
}
