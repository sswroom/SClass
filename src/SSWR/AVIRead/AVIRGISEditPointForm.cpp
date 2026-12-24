#include "Stdafx.h"
#include "Math/Math_C.h"
#include "Math/CSys/CoordinateSystemConverter.h"
#include "Math/Geometry/PointZ.h"
#include "SSWR/AVIRead/AVIRGISEditPointForm.h"
#include "Sync/ThreadUtil.h"
#include "Text/MyString.h"
#include "Text/MyStringFloat.h"

UI::EventState __stdcall SSWR::AVIRead::AVIRGISEditPointForm::OnMouseDown(AnyType userObj, Math::Coord2D<IntOS> scnPos)
{
	NN<SSWR::AVIRead::AVIRGISEditPointForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISEditPointForm>();
	if (me->status == 1)
	{
		Math::Coord2DDbl mapXY = me->navi->ScnXY2MapXY(scnPos);
		NN<Math::CSys::CoordinateSystem> lyrCSys = me->lyr->GetCoordinateSystem();
		NN<Math::CSys::CoordinateSystem> envCSys = me->navi->GetCoordinateSystem();
		if (!lyrCSys->Equals(envCSys))
		{
			mapXY = Math::CSys::CoordinateSystem::Convert(envCSys, lyrCSys, mapXY);
		}
		lyrCSys->GetSRID();
		NN<Math::Geometry::Point> pt;
		if (me->lyr->GetLayerType() == Map::DRAW_LAYER_POINT)
		{
			NEW_CLASSNN(pt, Math::Geometry::Point(lyrCSys->GetSRID(), mapXY));
		}
		else if (me->lyr->GetLayerType() == Map::DRAW_LAYER_POINT3D)
		{
			NEW_CLASSNN(pt, Math::Geometry::PointZ(lyrCSys->GetSRID(), mapXY.x, mapXY.y, 0));
		}
		else
		{
			return UI::EventState::ContinueEvent;
		}
		UnsafeArray<UnsafeArrayOpt<const UTF8Char>> strs;
		UIntOS cnt = me->lyr->GetColumnCnt();
		strs = MemAllocArr(UnsafeArrayOpt<const UTF8Char>, cnt);
		UIntOS i;
		i = cnt;
		while (i-- > 0)
		{
			strs[i] = nullptr;
		}
		Text::StringBuilderUTF8 sb;
		UIntOS nameCol = me->lyr->GetNameCol();
		if (nameCol < cnt)
		{
			me->txtName->GetText(sb);
			strs[nameCol] = UnsafeArray<const UTF8Char>(sb.v);
		}
		Int64 id = me->lyr->AddVector2(pt, strs);
		MemFreeArr(strs);
		if (sb.leng == 0)
		{
			sb.Append(CSTR("Object "));
			sb.AppendI64(id);
		}
		me->lbObjects->AddItem(sb.ToCString(), (void*)(IntOS)id);
		me->status = 0;
		me->txtStatus->SetText(CSTR("View"));
		me->navi->RedrawMap();
	}
	else if (me->status == 0)
	{
		me->downPos = scnPos;
	}
	return UI::EventState::ContinueEvent;
}

UI::EventState __stdcall SSWR::AVIRead::AVIRGISEditPointForm::OnMouseUp(AnyType userObj, Math::Coord2D<IntOS> scnPos)
{
	NN<SSWR::AVIRead::AVIRGISEditPointForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISEditPointForm>();
	if (me->status == 0)
	{
		if (me->downPos == scnPos)
		{
			Math::Coord2DDbl pos1 = me->navi->ScnXY2MapXY(Math::Coord2D<IntOS>(scnPos.x - 3, scnPos.y - 3));
			Math::Coord2DDbl pos2 = me->navi->ScnXY2MapXY(Math::Coord2D<IntOS>(scnPos.x + 3, scnPos.y + 3));
			NN<Math::CSys::CoordinateSystem> envCSys = me->navi->GetCoordinateSystem();
			NN<Math::CSys::CoordinateSystem> lyrCSys = me->lyr->GetCoordinateSystem();
			if (!lyrCSys->Equals(envCSys))
			{
				pos1 = Math::CSys::CoordinateSystem::Convert(envCSys, lyrCSys, pos1);
				pos2 = Math::CSys::CoordinateSystem::Convert(envCSys, lyrCSys, pos2);
			}
			Data::ArrayListInt64 ids;
			me->lyr->GetObjectIdsMapXY(ids, 0, Math::RectAreaDbl(pos1, pos2).Reorder(), true);
			if (ids.GetCount() >= 1)
			{
				Int64 id = ids.GetItem(0);
				UIntOS i = 0;
				UIntOS j = me->lbObjects->GetCount();
				while (i < j)
				{
					if (me->lbObjects->GetItem(i).GetIntOS() == id)
					{
						me->lbObjects->SetSelectedIndex(i);
						break;
					}
					i++;
				}
			}
		}
	}
	return UI::EventState::ContinueEvent;
}

void __stdcall SSWR::AVIRead::AVIRGISEditPointForm::OnObjectsDblClk(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRGISEditPointForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISEditPointForm>();
	UIntOS selInd = me->lbObjects->GetSelectedIndex();
	if (selInd != INVALID_INDEX)
	{
		Int64 objId;

#if _OSINT_SIZE == 64
		objId = (Int64)(IntOS)me->lbObjects->GetItem(selInd).p;
#else
		UTF8Char sbuff[32];
		UnsafeArray<UTF8Char> sptr;
		sbuff[0] = 0;
		sptr = me->lbObjects->GetItemText(sbuff, selInd).Or(sbuff);
		objId = Text::StrToInt64(sbuff);
#endif

		NN<Map::GetObjectSess> sess = me->lyr->BeginGetObject();
		NN<Math::Geometry::Vector2D> vec;
		if (me->lyr->GetNewVectorById(sess, objId).SetTo(vec))
		{
			NN<Math::CSys::CoordinateSystem> srcCSys = me->lyr->GetCoordinateSystem();
			NN<Math::CSys::CoordinateSystem> destCSys = me->navi->GetCoordinateSystem();
			if (srcCSys->Equals(destCSys))
			{
				me->navi->PanToMap(vec->GetCenter());
			}
			else
			{
				me->navi->PanToMap(Math::CSys::CoordinateSystem::Convert(srcCSys, destCSys, vec->GetCenter()));
			}
			vec.Delete();
		}
		me->lyr->EndGetObject(sess);
	}
}

void __stdcall SSWR::AVIRead::AVIRGISEditPointForm::OnObjectsSelChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRGISEditPointForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISEditPointForm>();
	if (me->status != 0)
		return;
	UIntOS selInd = me->lbObjects->GetSelectedIndex();
	if (selInd != INVALID_INDEX)
	{
		Int64 objId;

#if _OSINT_SIZE == 64
		objId = (Int64)(IntOS)me->lbObjects->GetItem(selInd).p;
#else
		UTF8Char sbuff[32];
		UnsafeArray<UTF8Char> sptr;
		sbuff[0] = 0;
		sptr = me->lbObjects->GetItemText(sbuff, selInd).Or(sbuff);
		objId = Text::StrToInt64(sbuff);
#endif

		NN<Map::GetObjectSess> sess = me->lyr->BeginGetObject();
		NN<Math::Geometry::Vector2D> vec;
		if (me->lyr->GetNewVectorById(sess, objId).SetTo(vec))
		{
			NN<Math::CSys::CoordinateSystem> srcCSys = me->lyr->GetCoordinateSystem();
			NN<Math::CSys::CoordinateSystem> destCSys = me->navi->GetCoordinateSystem();
			if (!srcCSys->Equals(destCSys))
			{
				Math::CSys::CoordinateSystemConverter conv(srcCSys, destCSys);
				vec->Convert(conv);
			}
			me->navi->SetSelectedVector(vec);
		}
		else
		{
			me->navi->SetSelectedVector(nullptr);
		}
		me->lyr->EndGetObject(sess);
	}
}

void __stdcall SSWR::AVIRead::AVIRGISEditPointForm::OnNewClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRGISEditPointForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISEditPointForm>();
	if (me->status == 0)
	{
		if (me->lyr->GetLayerType() == Map::DRAW_LAYER_POINT3D || me->lyr->GetLayerType() == Map::DRAW_LAYER_POINT)
		{
			me->status = 1;
			me->txtStatus->SetText(CSTR("New"));
		}
	}
}

void __stdcall SSWR::AVIRead::AVIRGISEditPointForm::OnDeleteClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRGISEditPointForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISEditPointForm>();
	UIntOS selInd = me->lbObjects->GetSelectedIndex();
	if (selInd != INVALID_INDEX)
	{
		Int64 objId;

#if _OSINT_SIZE == 64
		objId = (Int64)(IntOS)me->lbObjects->GetItem(selInd).p;
#else
		UTF8Char sbuff[32];
		UnsafeArray<UTF8Char> sptr;
		sbuff[0] = 0;
		sptr = me->lbObjects->GetItemText(sbuff, selInd).Or(sbuff);
		objId = Text::StrToInt64(sbuff);
#endif
		me->lyr->DeleteVector(objId);
		if (me->status == 0)
		{
			me->navi->SetSelectedVector(nullptr);
		}
		me->UpdateList();
		me->navi->RedrawMap();
	}
}

void SSWR::AVIRead::AVIRGISEditPointForm::UpdateList()
{
	this->lbObjects->ClearItems();
	UIntOS nameCol = this->lyr->GetNameCol();
	Int64 objId;
	Data::ArrayListInt64 objIds;
	Optional<Map::NameArray> nameArr;
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	UIntOS cnt = this->lyr->GetColumnCnt();
	UIntOS i;
	UIntOS j;
	this->lyr->GetAllObjectIds(objIds, nameArr);
	if (cnt > nameCol)
	{
		Text::StringBuilderUTF8 sb;
		i = 0;
		j = objIds.GetCount();
		while (i < j)
		{
			objId = objIds.GetItem(i);
			sb.ClearStr();
			this->lyr->GetString(sb, nameArr, objId, nameCol);
			this->lbObjects->AddItem(sb.ToCString(), (void*)(IntOS)objId);
			i++;
		}
	}
	else
	{
		i = 0;
		j = objIds.GetCount();
		while (i < j)
		{
			objId = objIds.GetItem(i);
			sptr = Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("Object ")), i);
			this->lbObjects->AddItem(CSTRZP(sbuff, sptr), (void*)(IntOS)objId);
			i++;
		}
	}
	this->lyr->ReleaseNameArr(nameArr);
}

SSWR::AVIRead::AVIRGISEditPointForm::AVIRGISEditPointForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<Map::VectorLayer> lyr, NN<AVIRMapNavigator> navi) : UI::GUIForm(parent, 416, 408, ui)
{
	Text::StringBuilderUTF8 sb;
	this->core = core;
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
	this->lyr = lyr;
	this->navi = navi;
	this->status = 0;
	this->downPos = Math::Coord2D<IntOS>(0, 0);
	sb.AppendC(UTF8STRC("Edit Point - "));
	sb.Append(lyr->GetSourceNameObj());
	this->SetText(sb.ToCString());
	this->SetFont(nullptr, 8.25, false);

	this->lbObjects = ui->NewListBox(*this, false);
	this->lbObjects->SetRect(0, 0, 150, 23, false);
	this->lbObjects->SetDockType(UI::GUIControl::DockType::Left);
	this->lbObjects->HandleSelectionChange(OnObjectsSelChg, this);
	this->lbObjects->HandleDoubleClicked(OnObjectsDblClk, this);
	this->hspObjects = ui->NewHSplitter(*this, 3, false);
	this->pnlObjects = ui->NewPanel(*this);
	this->pnlObjects->SetDockType(UI::GUIControl::DockType::Fill);
	this->lblStatus = ui->NewLabel(this->pnlObjects, CSTR("Status"));
	this->lblStatus->SetRect(4, 4, 100, 23, false);
	this->txtStatus = ui->NewTextBox(this->pnlObjects, CSTR("View"));
	this->txtStatus->SetReadOnly(true);
	this->txtStatus->SetRect(104, 4, 150, 23, false);
	this->lblName = ui->NewLabel(this->pnlObjects, CSTR("Name"));
	this->lblName->SetRect(4, 28, 100, 23, false);
	this->txtName = ui->NewTextBox(this->pnlObjects, CSTR(""));
	this->txtName->SetRect(104, 28, 150, 23, false);
	this->btnNew = ui->NewButton(this->pnlObjects, CSTR("New"));
	this->btnNew->SetRect(4, 52, 75, 23, false);
	this->btnNew->HandleButtonClick(OnNewClicked, this);
	this->btnDelete = ui->NewButton(this->pnlObjects, CSTR("Delete"));
	this->btnDelete->SetRect(84, 52, 75, 23, false);
	this->btnDelete->HandleButtonClick(OnDeleteClicked, this);

	this->navi->HandleMapMouseLDown(OnMouseDown, this);
	this->navi->HandleMapMouseLUp(OnMouseUp, this);
	this->UpdateList();
}

SSWR::AVIRead::AVIRGISEditPointForm::~AVIRGISEditPointForm()
{
	this->navi->UnhandleMapMouse(this);
}

void SSWR::AVIRead::AVIRGISEditPointForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
