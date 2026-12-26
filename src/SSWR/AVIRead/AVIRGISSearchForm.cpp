#include "Stdafx.h"
#include "Math/CSys/CoordinateSystemConverter.h"
#include "SSWR/AVIRead/AVIRGISSearchForm.h"
#include "Text/MyString.h"
#include "Text/StringBuilderUTF8.h"

void __stdcall SSWR::AVIRead::AVIRGISSearchForm::OnTextChg(AnyType userObj)
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	NN<SSWR::AVIRead::AVIRGISSearchForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISSearchForm>();
	sptr = me->txtSearchStr->GetText(sbuff).Or(sptr);

	me->layer->ReleaseSearchStr(me->dispList);
	me->layer->SearchString(me->dispList, me->searching, me->nameArr, CSTRP(sbuff, sptr), 100, me->strIndex);

	me->UpdateResults();
}

void __stdcall SSWR::AVIRead::AVIRGISSearchForm::OnResultSelChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRGISSearchForm> me = userObj.GetNN<SSWR::AVIRead::AVIRGISSearchForm>();
	NN<Text::String> s;
	UIntOS i = me->lbResults->GetSelectedIndex();
	if (i != INVALID_INDEX && me->lbResults->GetItemTextNew(i).SetTo(s))
	{
		Math::Coord2DDbl center;
		NN<Map::GetObjectSess> sess = me->layer->BeginGetObject();
		NN<Math::Geometry::Vector2D> vec;
		if (me->layer->GetVectorByStr(me->searching, me->nameArr, sess, s->ToCString(), me->strIndex).SetTo(vec))
		{
			NN<Math::CSys::CoordinateSystem> csys1 = me->navi->GetCoordinateSystem();
			NN<Math::CSys::CoordinateSystem> csys2 = me->layer->GetCoordinateSystem();
			if (!csys1->Equals(csys2))
			{
				Math::CSys::CoordinateSystemConverter converter(csys2, csys1);
				vec->Convert(converter);
			}

			center = vec->GetCenter();
			me->navi->SetSelectedVector(vec);
			me->navi->PanToMap(center);
		}
		me->layer->EndGetObject(sess);
		s->Release();
	}
}

void SSWR::AVIRead::AVIRGISSearchForm::UpdateResults()
{
	UIntOS i;
	UIntOS j = this->dispList.GetCount();
	Text::StringBuilderUTF8 sb;
	if (j > 100)
	{
		j = 100;
	}
	this->lbResults->ClearItems();
	i = 0;
	while (i < j)
	{
		sb.ClearStr();
		sb.AppendOpt(this->dispList.GetItem(i));
		if (this->flags & Map::MapEnv::SFLG_TRIM)
		{
			sb.Trim();
		}
		if (this->flags & Map::MapEnv::SFLG_CAPITAL)
		{
			sb.ToCapital();
		}
		this->lbResults->AddItem(sb.ToCString(), 0);

		i++;
	}
}

SSWR::AVIRead::AVIRGISSearchForm::AVIRGISSearchForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<AVIRMapNavigator> navi, NN<Map::MapDrawLayer> layer, NN<Text::SearchIndexer> searching, UIntOS strIndex, Int32 flags) : UI::GUIForm(parent, 320, 360, ui)
{
	this->core = core;
	this->navi = navi;
	this->layer = layer;
	this->searching = searching;
	this->strIndex = strIndex;
	this->flags = flags;
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
	this->SetText(CSTR("GIS Search"));
	this->SetFont(nullptr, 8.25, false);

	this->txtSearchStr = ui->NewTextBox(*this, CSTR(""));
	this->txtSearchStr->SetRect(0, 0, 100, 21, false);
	this->txtSearchStr->SetDockType(UI::GUIControl::DockType::Top);
	this->txtSearchStr->HandleTextChanged(OnTextChg, this);
	this->lbResults = ui->NewListBox(*this, false);
	this->lbResults->SetDockType(UI::GUIControl::DockType::Fill);
	this->lbResults->HandleSelectionChange(OnResultSelChg, this);

	Optional<Map::NameArray> nameArr;
	this->layer->GetAllObjectIds(this->objIds, nameArr);
	this->nameArr = nameArr;
	this->UpdateResults();
}

SSWR::AVIRead::AVIRGISSearchForm::~AVIRGISSearchForm()
{
	this->searching.Delete();
	this->layer->ReleaseNameArr(this->nameArr);
}

void SSWR::AVIRead::AVIRGISSearchForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
