#include "Stdafx.h"
#include "MyMemory.h"
#include "IO/Path.h"
#include "Sync/Interlocked.h"
#include "UI/GUIClientControl.h"
#include "UI/GUIMapTreeView.h"

#define COLOR_GROUP 0xff98fb98
#define COLOR_LAYER 0xffeee8aa
#define COLOR_ROOT 0xffffb6c1

void UI::GUIMapTreeView::RemoveItems()
{
	NN<TreeItem> item;
	if (this->GetRootCount() > 0 && this->GetRootItem(0).SetTo(item))
	{
		FreeItem(item);
		this->ClearItems();
	}
}

void UI::GUIMapTreeView::FreeItem(NN<UI::GUITreeView::TreeItem> item)
{
	NN<ItemIndex> ind = item->GetItemObj().GetNN<ItemIndex>();
	MemFreeNN(ind);
	NN<TreeItem> child;
	UIntOS i = item->GetChildCount();
	while (i-- > 0)
	{
		if (item->GetChild(i).SetTo(child))
			FreeItem(child);
	}
}

void UI::GUIMapTreeView::AddTreeNode(Optional<UI::GUITreeView::TreeItem> treeItem, Optional<Map::MapEnv::GroupItem> group, UIntOS index)
{
	NN<Map::MapEnv::MapItem> item;
	NN<ItemIndex> ind;
	if (this->env->GetItem(group, index).SetTo(item))
	{
		if (item->itemType == Map::MapEnv::IT_LAYER)
		{
			NN<Map::MapEnv::LayerItem> layer = NN<Map::MapEnv::LayerItem>::ConvertFrom(item);
			NN<Text::String> name = layer->layer->GetName();
			UIntOS i = name->LastIndexOf(IO::Path::PATH_SEPERATOR);
			ind = MemAllocNN(ItemIndex);
			ind->group = group;
			ind->index = index;
			ind->itemType = Map::MapEnv::IT_LAYER;
			ind->item = item;
			treeItem = this->InsertItem(treeItem, nullptr, name->ToCString().Substring(i + 1), ind);
			NN<UI::GUITreeView::TreeItem> nntreeItem;
			if (treeItem.SetTo(nntreeItem))
			{
				this->SetChecked(nntreeItem, (layer->flags & Map::MapEnv::SFLG_HIDELAYER) == 0);
			}
		}
		else if (item->itemType == Map::MapEnv::IT_GROUP)
		{
			NN<Map::MapEnv::GroupItem> grp = NN<Map::MapEnv::GroupItem>::ConvertFrom(item);
			UIntOS i;
			UIntOS j = this->env->GetItemCount(grp);
			ind = MemAllocNN(ItemIndex);
			ind->group = group;
			ind->index = index;
			ind->itemType = Map::MapEnv::IT_GROUP;
			ind->item = item;
			NN<TreeItem> nntreeItem;
			if (this->InsertItem(treeItem, nullptr, this->env->GetGroupName(grp), ind).SetTo(nntreeItem))
			{
				i = 0;
				while (i < j)
				{
					AddTreeNode(nntreeItem, grp, i);
					i++;
				}
				if (env->IsGroupCollapsed(grp))
				{
				}
				else
				{
					this->ExpandItem(nntreeItem);
				}
				Bool hasHide = this->env->HasLayerHide(grp);
				this->SetChecked(nntreeItem, !hasHide);
			}
		}
	}
}

void UI::GUIMapTreeView::UpdateTreeStatus(NN<UI::GUITreeView::TreeItem> item)
{
	NN<ItemIndex> ind = item->GetItemObj().GetNN<ItemIndex>();
	if (ind->itemType == Map::MapEnv::IT_GROUP)
	{
		NN<Map::MapEnv::MapItem> mitem;
		if (ind->item.SetTo(mitem))
		{
			env->SetGroupCollapsed(NN<Map::MapEnv::GroupItem>::ConvertFrom(mitem), !this->IsExpanded(item));
		}
	}
	if (ind->itemType != Map::MapEnv::IT_UNKNOWN)
	{
		NN<TreeItem> child;
		UIntOS i = item->GetChildCount();
		while (i-- > 0)
		{
			if (item->GetChild(i).SetTo(child))
				UpdateTreeStatus(child);
		}
	}
}

UI::GUIMapTreeView::GUIMapTreeView(NN<UI::GUICore> ui, NN<UI::GUIClientControl> parent, NN<Map::MapEnv> env) : UI::GUITreeView(ui, parent)
{
	this->dragHdlr = 0;
	this->itemCheckedChgHdlr = 0;
	this->env = env;
	this->SetHasLines(true);
	this->SetHasButtons(true);
	//this->SetAutoFocus(true);
	this->SetHasCheckBox(true);
	UpdateTree();
}

UI::GUIMapTreeView::~GUIMapTreeView()
{
	RemoveItems();
}

IntOS UI::GUIMapTreeView::EventBeginLabelEdit(NN<TreeItem> item)
{
	NN<ItemIndex> ind = item->GetItemObj().GetNN<ItemIndex>();
	if (ind->item.NotNull() && ind->itemType == Map::MapEnv::IT_GROUP)
		return 0;
	else
		return 1;
}

IntOS UI::GUIMapTreeView::EventEndLabelEdit(NN<TreeItem> item, UnsafeArray<const UTF8Char> newLabel)
{
	NN<ItemIndex> ind = item->GetItemObj().GetNN<ItemIndex>();
	NN<Map::MapEnv::MapItem> mitem;
	if (ind->item.SetTo(mitem) && ind->itemType == Map::MapEnv::IT_GROUP)
	{
		this->env->SetGroupName(NN<Map::MapEnv::GroupItem>::ConvertFrom(mitem), Text::CStringNN::FromPtr(newLabel));
		return 1;
	}
	else
		return 0;
}

void UI::GUIMapTreeView::EventDragItem(NN<TreeItem> dragItem, NN<TreeItem> dropItem, DropPosition position)
{
	NN<ItemIndex> dragInd = dragItem->GetItemObj().GetNN<ItemIndex>();
	if (dragInd->item.IsNull())
		return;

	NN<TreeItem> ancestor = dropItem;
	while (true)
	{
		if (ancestor == dragItem)
			return;
		if (!ancestor->GetParent().SetTo(ancestor))
			break;
	}

	if (this->dragHdlr.func)
	{
		this->dragHdlr.func(this->dragHdlr.userObj, dragInd, dropItem->GetItemObj().GetNN<ItemIndex>(), position);
	}
}


void UI::GUIMapTreeView::EventItemCheckedChg(NN<TreeItem> item, Bool checked)
{
	NN<ItemIndex> ind = item->GetItemObj().GetNN<ItemIndex>();
	Map::MapEnv::LayerItem layer;
	if (this->env->GetLayerProp(layer, ind->group, ind->index))
	{
		if (checked)
		{
			layer.flags = layer.flags & ~Map::MapEnv::SFLG_HIDELAYER;
		}
		else
		{
			layer.flags = layer.flags | Map::MapEnv::SFLG_HIDELAYER;
		}
		this->env->SetLayerProp(layer, ind->group, ind->index);
		if (this->itemCheckedChgHdlr.func)
		{
			this->itemCheckedChgHdlr.func(this->itemCheckedChgHdlr.userObj);
		}
	}
}

Optional<UI::GUITreeView::TreeItem> UI::GUIMapTreeView::FindTreeItem(NN<UI::GUITreeView::TreeItem> item, NN<Map::MapEnv::MapItem> mapItem)
{
	NN<ItemIndex> ind = item->GetItemObj().GetNN<ItemIndex>();
	NN<Map::MapEnv::MapItem> mitem;
	if (ind->item.SetTo(mitem) && mitem.Ptr() == mapItem.Ptr())
		return item;

	NN<TreeItem> child;
	UIntOS i = item->GetChildCount();
	while (i-- > 0)
	{
		if (item->GetChild(i).SetTo(child))
		{
			Optional<TreeItem> found = this->FindTreeItem(child, mapItem);
			if (found.NotNull())
				return found;
		}
	}
	return nullptr;
}

UI::EventState UI::GUIMapTreeView::EventKeyDown(UI::GUIControl::GUIKey key, Bool ctrlDown)
{
	if (!ctrlDown || (key != UI::GUIControl::GK_UP && key != UI::GUIControl::GK_DOWN))
		return UI::EventState::ContinueEvent;

	NN<TreeItem> item;
	if (!this->GetSelectedItem().SetTo(item))
		return UI::EventState::ContinueEvent;

	NN<ItemIndex> ind = item->GetItemObj().GetNN<ItemIndex>();
	if ((ind->itemType != Map::MapEnv::IT_LAYER && ind->itemType != Map::MapEnv::IT_GROUP) || ind->item.IsNull())
		return UI::EventState::ContinueEvent;

	UIntOS itemCount = this->env->GetItemCount(ind->group);
	UIntOS toIndex;
	if (key == UI::GUIControl::GK_UP)
	{
		if (ind->index == 0 || ind->index >= itemCount)
			return UI::EventState::StopEvent;
		toIndex = ind->index - 1;
	}
	else
	{
		if (ind->index >= itemCount || ind->index + 1 >= itemCount)
			return UI::EventState::StopEvent;
		toIndex = ind->index + 2;
	}

	NN<Map::MapEnv::MapItem> mapItem;
	if (!ind->item.SetTo(mapItem))
		return UI::EventState::StopEvent;

	this->env->MoveItem(ind->group, ind->index, ind->group, toIndex);
	this->UpdateTree();
	NN<TreeItem> root;
	NN<TreeItem> movedItem;
	if (this->GetRootItem(0).SetTo(root) && this->FindTreeItem(root, mapItem).SetTo(movedItem))
		this->SetSelectedItem(movedItem);

	if (this->itemCheckedChgHdlr.func)
		this->itemCheckedChgHdlr.func(this->itemCheckedChgHdlr.userObj);
	return UI::EventState::StopEvent;
}

Text::CStringNN UI::GUIMapTreeView::GetObjectClass() const
{
	return CSTR("MapTreeView");
}

void UI::GUIMapTreeView::SetDragHandler(TreeDragHandler dragHdlr, AnyType dragObj)
{
	this->dragHdlr = {dragHdlr, dragObj};
}

void UI::GUIMapTreeView::SetEnv(NN<Map::MapEnv> env)
{
	this->env = env;
	UpdateTree();
}

void UI::GUIMapTreeView::UpdateTree()
{
	UIntOS i;
	UIntOS j;
	NN<ItemIndex> ind;
	NN<TreeItem> item;

	if (this->GetRootCount() > 0 && this->GetRootItem(0).SetTo(item))
	{
		UpdateTreeStatus(item);
	}
	this->RemoveItems();
	ind = MemAllocNN(ItemIndex);
	ind->group = nullptr;
	ind->index = (UIntOS)-1;
	ind->itemType = Map::MapEnv::IT_GROUP;
	ind->item = nullptr;
	if (this->InsertItem(nullptr, nullptr, CSTR("ROOT"), ind).SetTo(item))
	{
		j = this->env->GetItemCount(nullptr);
		i = 0;
		while (i < j)
		{
			this->AddTreeNode(item, nullptr, i);
			i++;
		}
		this->ExpandItem(item);
		Bool hideRoot = this->env->HasLayerHide(nullptr);
		this->SetChecked(item, !hideRoot);
	}
}

void UI::GUIMapTreeView::AddSubGroup(NN<UI::GUITreeView::TreeItem> item)
{
	NN<UI::GUITreeView::TreeItem> n;
	NN<UI::GUIMapTreeView::ItemIndex> ind;
	ind = item->GetItemObj().GetNN<ItemIndex>();
	if (ind->itemType == Map::MapEnv::IT_GROUP)
	{
		NN<Map::MapEnv::GroupItem> grp = this->env->AddGroup(Optional<Map::MapEnv::GroupItem>::ConvertFrom(ind->item), CSTR("Group"));
		ind = MemAllocNN(ItemIndex);
		ind->itemType = Map::MapEnv::IT_GROUP;
		ind->group = Optional<Map::MapEnv::GroupItem>::ConvertFrom(item->GetItemObj().GetNN<ItemIndex>()->item);
		ind->item = grp;
		ind->index = this->env->GetItemCount(Optional<Map::MapEnv::GroupItem>::ConvertFrom(item->GetItemObj().GetNN<ItemIndex>()->item)) - 1;
		if (this->InsertItem(item, nullptr, CSTR("Group"), ind).SetTo(n))
		{
			this->ExpandItem(n);
			this->BeginEdit(n);
		}
	}
	else if (ind->itemType == Map::MapEnv::IT_LAYER)
	{
		NN<Map::MapEnv::GroupItem> grp = this->env->AddGroup(item->GetItemObj().GetNN<ItemIndex>()->group, CSTR("Group"));
		ind = MemAllocNN(ItemIndex);
		ind->itemType = Map::MapEnv::IT_GROUP;
		ind->group = item->GetItemObj().GetNN<ItemIndex>()->group;
		ind->item = grp;
		if (ind->group.IsNull())
		{
			ind->index = this->env->GetItemCount(nullptr) - 1;
			if (this->InsertItem(nullptr, nullptr, CSTR("Group"), ind).SetTo(n))
			{
				this->ExpandItem(n);
				this->BeginEdit(n);
			}
		}
		else
		{
			ind->index = this->env->GetItemCount(item->GetItemObj().GetNN<ItemIndex>()->group) - 1;
			if (this->InsertItem(item->GetParent(), nullptr, CSTR("Group"), ind).SetTo(n))
			{
				this->ExpandItem(n);
				this->BeginEdit(n);
			}
		}
	}
}

void UI::GUIMapTreeView::RemoveItem(NN<UI::GUITreeView::TreeItem> item)
{
	NN<ItemIndex> ind = item->GetItemObj().GetNN<ItemIndex>();
	item->GetChild(ind->index);
	this->env->RemoveItem(ind->group, ind->index);
	ind->itemType = Map::MapEnv::IT_UNKNOWN;
	this->UpdateTree();
}

void UI::GUIMapTreeView::ExpandColl(NN<UI::GUIMapTreeView::ItemIndex> ind)
{
	NN<Map::MapEnv::LayerItem> lyr;
	if (ind->itemType == Map::MapEnv::IT_LAYER && Optional<Map::MapEnv::LayerItem>::ConvertFrom(ind->item).SetTo(lyr))
	{
		if (lyr->layer->GetObjectClass() == Map::MapDrawLayer::OC_MAP_LAYER_COLL)
		{
			NN<Map::MapLayerCollection> lyrColl = NN<Map::MapLayerCollection>::ConvertFrom(lyr);
			NN<Map::MapEnv::GroupItem> grp;
			NN<Map::MapDrawLayer> layer;
			UIntOS i = this->env->GetItemCount(ind->group);
			grp = this->env->AddGroup(ind->group, lyrColl->GetName());
			Sync::RWMutexUsage mutUsage;
			Data::ArrayIterator<NN<Map::MapDrawLayer>> it = lyrColl->Iterator(mutUsage);
			while (it.HasNext())
			{
				layer = it.Next();
				this->env->AddLayer(grp, layer, true);
			}
			mutUsage.EndUse();
			lyrColl->Clear();
			this->env->RemoveItem(ind->group, ind->index);
			this->env->MoveItem(ind->group, i - 1, ind->group, ind->index);
			this->UpdateTree();
		}
	}
}

void UI::GUIMapTreeView::HandleItemCheckedChg(UI::UIEvent hdlr, AnyType userObj)
{
	this->itemCheckedChgHdlr.func = hdlr;
	this->itemCheckedChgHdlr.userObj = userObj;
}