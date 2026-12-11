#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/MyString.h"
#include "UI/GUITreeView.h"
#include "UI/GUIClientControl.h"
#include <gtk/gtk.h>

#define ITEM_TOGGLE_CODE 0x12345678

struct UI::GUITreeView::ClassData
{
	NN<UI::GUITreeView> me;
	GtkTreeStore *treeStore;
	GtkWidget *treeView;
	GtkTreeViewColumn *chkCol;
	GtkTreeRowReference *dragSource;
	gint dragX;
	gint dragY;
	Bool dragging;
};

static Optional<UI::GUITreeView::TreeItem> GUITreeView_ItemAtPath(NN<UI::GUITreeView> tree, GtkTreePath *path)
{
	gint depth = gtk_tree_path_get_depth(path);
	gint *indices = gtk_tree_path_get_indices(path);
	NN<UI::GUITreeView::TreeItem> item;
	if (depth == 0 || !tree->GetRootItem((UIntOS)indices[0]).SetTo(item))
		return nullptr;
	for (gint i = 1; i < depth; i++)
	{
		if (!item->GetChild((UIntOS)indices[i]).SetTo(item))
			return nullptr;
	}
	return item;
}

static void GUITreeView_ClearDrag(UI::GUITreeView::ClassData *data)
{
	if (data->dragSource)
	{
		gtk_tree_row_reference_free(data->dragSource);
		data->dragSource = 0;
	}
	data->dragging = false;
	gtk_tree_view_set_drag_dest_row(GTK_TREE_VIEW(data->treeView), 0, GTK_TREE_VIEW_DROP_BEFORE);
}

static UI::GUITreeView::DropPosition GUITreeView_DropPosition(GtkTreeView *view, GtkTreePath *path, gint y)
{
	GdkRectangle rect;
	gtk_tree_view_get_cell_area(view, path, 0, &rect);
	if (y < rect.y + rect.height / 4)
		return UI::GUITreeView::DropPosition::Before;
	if (y >= rect.y + rect.height - rect.height / 4)
		return UI::GUITreeView::DropPosition::After;
	return UI::GUITreeView::DropPosition::On;
}

static gboolean GUITreeView_DragMotion(GtkWidget *widget, GdkEventMotion *event, gpointer user_data)
{
	UI::GUITreeView::ClassData *data = (UI::GUITreeView::ClassData*)user_data;
	if (!data->dragSource || (event->state & GDK_BUTTON1_MASK) == 0)
		return false;
	if (!data->dragging && gtk_drag_check_threshold(widget, data->dragX, data->dragY, (gint)event->x, (gint)event->y))
		data->dragging = true;
	if (!data->dragging)
		return false;

	GtkTreePath *path = 0;
	GtkTreeView *view = GTK_TREE_VIEW(widget);
	if (gtk_tree_view_get_path_at_pos(view, (gint)event->x, (gint)event->y, &path, 0, 0, 0))
	{
		UI::GUITreeView::DropPosition pos = GUITreeView_DropPosition(view, path, (gint)event->y);
		GtkTreeViewDropPosition gtkPos = GTK_TREE_VIEW_DROP_INTO_OR_BEFORE;
		if (pos == UI::GUITreeView::DropPosition::Before)
			gtkPos = GTK_TREE_VIEW_DROP_BEFORE;
		else if (pos == UI::GUITreeView::DropPosition::After)
			gtkPos = GTK_TREE_VIEW_DROP_AFTER;
		gtk_tree_view_set_drag_dest_row(view, path, gtkPos);
		gtk_tree_path_free(path);
	}
	else
	{
		gtk_tree_view_set_drag_dest_row(view, 0, GTK_TREE_VIEW_DROP_BEFORE);
	}
	return true;
}

static gboolean GUITreeView_DragRelease(GtkWidget *widget, GdkEventButton *event, gpointer user_data)
{
	UI::GUITreeView::ClassData *data = (UI::GUITreeView::ClassData*)user_data;
	if (event->button != 1 || !data->dragSource)
		return false;
	Bool dragging = data->dragging;
	GtkTreePath *source = gtk_tree_row_reference_get_path(data->dragSource);
	GtkTreePath *target = 0;
	NN<UI::GUITreeView::TreeItem> dragItem;
	NN<UI::GUITreeView::TreeItem> dropItem;
	Bool valid = dragging && source && gtk_tree_view_get_path_at_pos(GTK_TREE_VIEW(widget), (gint)event->x, (gint)event->y, &target, 0, 0, 0)
		&& GUITreeView_ItemAtPath(data->me, source).SetTo(dragItem) && GUITreeView_ItemAtPath(data->me, target).SetTo(dropItem);
	UI::GUITreeView::DropPosition position = UI::GUITreeView::DropPosition::On;
	if (target)
		position = GUITreeView_DropPosition(GTK_TREE_VIEW(widget), target, (gint)event->y);
	if (source)
		gtk_tree_path_free(source);
	if (target)
		gtk_tree_path_free(target);
	GUITreeView_ClearDrag(data);
	if (valid)
		data->me->EventDragItem(dragItem, dropItem, position);
	return dragging;
}

static gboolean GUITreeView_DragCancelled(GtkWidget *widget, GdkEventGrabBroken *event, gpointer user_data)
{
	GUITreeView_ClearDrag((UI::GUITreeView::ClassData*)user_data);
	return false;
}

void GUITreeView_SelChange(GtkTreeView *tree_view, gpointer user_data)
{
	UI::GUITreeView *me = (UI::GUITreeView*)user_data;
	me->EventSelectionChange();
}

gboolean GUITreeView_ButtonClick(GtkWidget *widget, GdkEventButton *event, gpointer user_data)
{
	UI::GUITreeView::ClassData *data = (UI::GUITreeView::ClassData*)user_data;
	NN<UI::GUITreeView> me = data->me;
	if (event->type == GDK_DOUBLE_BUTTON_PRESS)
	{
		me->EventDoubleClick();
	}
	else if (event->type == GDK_BUTTON_PRESS)
	{
		if (event->button == 1)
		{
			GUITreeView_ClearDrag(data);
			GtkTreePath *path = 0;
			GtkTreeViewColumn *column = 0;
			if (gtk_tree_view_get_path_at_pos(GTK_TREE_VIEW(widget), (gint)event->x, (gint)event->y, &path, &column, 0, 0))
			{
				if (column != data->chkCol)
				{
					data->dragSource = gtk_tree_row_reference_new(GTK_TREE_MODEL(data->treeStore), path);
					data->dragX = (gint)event->x;
					data->dragY = (gint)event->y;
				}
				gtk_tree_path_free(path);
			}
		}
		else if (event->button == 3)
		{
			me->EventRightClicked();
		}
	}
	return false;
}

gboolean GUITreeView_KeyDown(GtkWidget *widget, GdkEventKey *event, gpointer user_data)
{
	UI::GUITreeView *me = (UI::GUITreeView*)user_data;
	if (me->EventKeyDown(me->OSKey2GUIKey(event->keyval), (event->state & GDK_CONTROL_MASK) != 0) == UI::EventState::StopEvent)
		return true;
	return false;
}

void GUITreeView_OnItemToggled(GtkCellRendererToggle* renderer, gchar* path, UI::GUITreeView::ClassData* data)
{
	GtkTreeModel* model;
	GtkTreeIter iter;
	gboolean state;
	model = gtk_tree_view_get_model(GTK_TREE_VIEW(data->treeView));
	if (gtk_tree_model_get_iter_from_string(model, &iter, path))
	{
		gtk_tree_model_get(model, &iter, 0, &state, -1);
		gtk_tree_store_set(GTK_TREE_STORE(model), &iter, 0, !state, -1);
		data->me->OnNotify(ITEM_TOGGLE_CODE, (IntOS)&iter);
	}
}

UI::GUITreeView::TreeItem::TreeItem(AnyType itemObj, NN<Text::String> txt)
{
	this->hTreeItem = 0;
	this->itemObj = itemObj;
	this->parent = nullptr;
	this->txt = txt->Clone();
}

UI::GUITreeView::TreeItem::TreeItem(AnyType itemObj, Text::CStringNN txt)
{
	this->hTreeItem = 0;
	this->itemObj = itemObj;
	this->parent = nullptr;
	this->txt = Text::String::New(txt);
}

UI::GUITreeView::TreeItem::~TreeItem()
{
	NN<TreeItem> item;
	UIntOS i;
	i = this->children.GetCount();
	while (i-- > 0)
	{
		item = this->children.GetItemNoCheck(i);
		item.Delete();
	}
	this->txt->Release();
	if (this->hTreeItem.p)
	{
		MemFree(this->hTreeItem.p);
	}
}

void UI::GUITreeView::TreeItem::AddChild(NN<UI::GUITreeView::TreeItem> child)
{
	this->children.Add(child);
	child->SetParent(this);
}
void UI::GUITreeView::TreeItem::SetParent(Optional<UI::GUITreeView::TreeItem> parent)
{
	this->parent = parent;
}

Optional<UI::GUITreeView::TreeItem> UI::GUITreeView::TreeItem::GetParent()
{
	return this->parent;
}

AnyType UI::GUITreeView::TreeItem::GetItemObj()
{
	return this->itemObj;
}

void UI::GUITreeView::TreeItem::SetHItem(AnyType hTreeItem)
{
	this->hTreeItem = hTreeItem;
}

AnyType UI::GUITreeView::TreeItem::GetHItem()
{
	return this->hTreeItem;
}

void UI::GUITreeView::TreeItem::SetText(Text::CStringNN txt)
{
	if (txt.leng == 0)
	{
		return;
	}
	this->txt->Release();
	this->txt = Text::String::New(txt);
}

NN<Text::String> UI::GUITreeView::TreeItem::GetText() const
{
	return this->txt;
}

UIntOS UI::GUITreeView::TreeItem::GetChildCount()
{
	return this->children.GetCount();
}

Optional<UI::GUITreeView::TreeItem> UI::GUITreeView::TreeItem::GetChild(UIntOS index)
{
	return this->children.GetItem(index);
}

void UI::GUITreeView::FreeItems()
{
	this->treeItems.DeleteAll();
}

UI::GUITreeView::GUITreeView(NN<GUICore> ui, NN<UI::GUIClientControl> parent) : UI::GUIControl(ui, parent)
{
	NN<ClassData> data = MemAllocNN(ClassData);
	data->me = *this;
	data->dragSource = 0;
	data->dragging = false;
	this->autoFocus = false;
	this->editing = false;
	this->draging = false;
	data->treeStore = gtk_tree_store_new(2, G_TYPE_BOOLEAN, G_TYPE_STRING);
	data->treeView = gtk_tree_view_new_with_model(GTK_TREE_MODEL(data->treeStore));
	gtk_tree_view_set_headers_visible(GTK_TREE_VIEW(data->treeView), false);

	data->chkCol = gtk_tree_view_column_new();
	gtk_tree_view_append_column(GTK_TREE_VIEW(data->treeView), data->chkCol);

	GtkTreeViewColumn *col = gtk_tree_view_column_new();
//	gtk_tree_view_column_set_title(col, "Temp");
	gtk_tree_view_append_column(GTK_TREE_VIEW(data->treeView), col);

	GtkCellRenderer *renderer = gtk_cell_renderer_text_new();
	gtk_tree_view_column_pack_start(col, renderer, TRUE);
	gtk_tree_view_column_add_attribute(col, renderer, "text", 1);

	this->clsData = data;
	this->hwnd = (ControlHandle*)gtk_scrolled_window_new(0, 0);
	gtk_container_add(GTK_CONTAINER(this->hwnd.OrNull()), data->treeView);
	parent->AddChild(*this);
	g_signal_connect(data->treeView, "cursor-changed", G_CALLBACK(GUITreeView_SelChange), this);
	gtk_widget_add_events(data->treeView, GDK_POINTER_MOTION_MASK | GDK_BUTTON_RELEASE_MASK);
	g_signal_connect(data->treeView, "button-press-event", G_CALLBACK(GUITreeView_ButtonClick), data.Ptr());
	g_signal_connect(data->treeView, "motion-notify-event", G_CALLBACK(GUITreeView_DragMotion), data.Ptr());
	g_signal_connect(data->treeView, "button-release-event", G_CALLBACK(GUITreeView_DragRelease), data.Ptr());
	g_signal_connect(data->treeView, "grab-broken-event", G_CALLBACK(GUITreeView_DragCancelled), data.Ptr());
	g_signal_connect(data->treeView, "key-press-event", G_CALLBACK(GUITreeView_KeyDown), this);
	gtk_widget_show(data->treeView);
	this->Show();
}

UI::GUITreeView::~GUITreeView()
{
	NN<ClassData> data = this->clsData;
	if (data->dragSource)
		gtk_tree_row_reference_free(data->dragSource);
	FreeItems();
	MemFreeNN(data);
}

void UI::GUITreeView::EventSelectionChange()
{
	UIntOS i = this->selChgHdlrs.GetCount();
	while (i-- > 0)
	{
		this->selChgHdlrs.GetItem(i)(this->selChgObjs.GetItem(i));
	}
}

void UI::GUITreeView::EventDoubleClick()
{
}

void UI::GUITreeView::EventRightClicked()
{
	UIntOS i = this->rightClkHdlrs.GetCount();
	while (i-- > 0)
	{
		this->rightClkHdlrs.GetItem(i)(this->rightClkObjs.GetItem(i));
	}
}

IntOS UI::GUITreeView::EventBeginLabelEdit(NN<UI::GUITreeView::TreeItem> item)
{
	return 0;
}

IntOS UI::GUITreeView::EventEndLabelEdit(NN<UI::GUITreeView::TreeItem> item, UnsafeArray<const UTF8Char> newLabel)
{
	return 0;
}

void UI::GUITreeView::EventDragItem(NN<UI::GUITreeView::TreeItem> dragItem, NN<TreeItem> dropItem, DropPosition position)
{
}

void UI::GUITreeView::EventItemCheckedChg(NN<TreeItem> item, Bool checked)
{
}

UI::EventState UI::GUITreeView::EventKeyDown(UI::GUIControl::GUIKey key, Bool ctrlDown)
{
	return UI::EventState::ContinueEvent;
}

Optional<UI::GUITreeView::TreeItem> UI::GUITreeView::InsertItem(Optional<TreeItem> parent, Optional<TreeItem> insertAfter, NN<Text::String> itemText, AnyType itemObj)
{
	NN<ClassData> data = this->clsData;
	NN<TreeItem> item;
	NN<TreeItem> nnparent;
	GtkTreeIter *parentIter = 0;
	if (parent.SetTo(nnparent))
	{
		parentIter = (GtkTreeIter*)nnparent->GetHItem().p;
	}
	GtkTreeIter *iter = MemAlloc(GtkTreeIter, 1);
	if (insertAfter.SetTo(item))
	{
		GtkTreeIter *siblingIter = (GtkTreeIter*)item->GetHItem().p;
		gtk_tree_store_insert_after(data->treeStore, iter, parentIter, siblingIter);
	}
	else
	{
		gtk_tree_store_append(data->treeStore, iter, parentIter);
	}
	gtk_tree_store_set(data->treeStore, iter, 0, false, 1, itemText->v.Ptr(), -1);
	NEW_CLASSNN(item, TreeItem(itemObj, itemText));
	item->SetHItem(iter);

	if (parent.SetTo(nnparent))
	{
		nnparent->AddChild(item);
	}
	else
	{
		this->treeItems.Add(item);
	}
	return item;
}

Optional<UI::GUITreeView::TreeItem> UI::GUITreeView::InsertItem(Optional<UI::GUITreeView::TreeItem> parent, Optional<TreeItem> insertAfter, Text::CStringNN itemText, AnyType itemObj)
{
	NN<ClassData> data = this->clsData;
	NN<TreeItem> item;
	NN<TreeItem> nnparent;
	GtkTreeIter *parentIter = 0;
	if (parent.SetTo(nnparent))
	{
		parentIter = (GtkTreeIter*)nnparent->GetHItem().p;
	}
	GtkTreeIter *iter = MemAlloc(GtkTreeIter, 1);
	if (insertAfter.SetTo(item))
	{
		GtkTreeIter *siblingIter = (GtkTreeIter*)item->GetHItem().p;
		gtk_tree_store_insert_after(data->treeStore, iter, parentIter, siblingIter);
	}
	else
	{
		gtk_tree_store_append(data->treeStore, iter, parentIter);
	}
	gtk_tree_store_set(data->treeStore, iter, 0, false, 1, itemText.v.Ptr(), -1);
	NEW_CLASSNN(item, TreeItem(itemObj, itemText));
	item->SetHItem(iter);

	if (parent.SetTo(nnparent))
	{
		nnparent->AddChild(item);
	}
	else
	{
		this->treeItems.Add(item);
	}
	return item;
}

AnyType UI::GUITreeView::RemoveItem(NN<TreeItem> item)
{
	NN<ClassData> data = this->clsData;
	UIntOS i = this->treeItems.IndexOf(item);
	if (i != INVALID_INDEX)
	{
		AnyType obj = item->GetItemObj();
		gtk_tree_store_remove(data->treeStore, (GtkTreeIter*)item->GetHItem().p);
		this->treeItems.RemoveAt(i);
		item.Delete();
		return obj;
	}
	else
	{
		return 0;
	}
}

void UI::GUITreeView::ClearItems()
{
	NN<ClassData> data = this->clsData;
	gtk_tree_store_clear(data->treeStore);
	FreeItems();
}

UIntOS UI::GUITreeView::GetRootCount()
{
	return this->treeItems.GetCount();
}

Optional<UI::GUITreeView::TreeItem> UI::GUITreeView::GetRootItem(UIntOS index)
{
	return this->treeItems.GetItem(index);
}

void UI::GUITreeView::ExpandItem(NN<TreeItem> item)
{
	NN<ClassData> data = this->clsData;
	GtkTreePath *path = gtk_tree_model_get_path((GtkTreeModel*)data->treeStore, (GtkTreeIter*)item->GetHItem().p);
	gtk_tree_view_expand_row((GtkTreeView*)data->treeView, path, false);
	gtk_tree_path_free(path);
}

Bool UI::GUITreeView::IsExpanded(NN<TreeItem> item)
{
	NN<ClassData> data = this->clsData;
	GtkTreePath *path = gtk_tree_model_get_path((GtkTreeModel*)data->treeStore, (GtkTreeIter*)item->GetHItem().p);
	Bool ret = gtk_tree_view_row_expanded((GtkTreeView*)data->treeView, path);
	gtk_tree_path_free(path);
	return ret;
}

Bool UI::GUITreeView::IsChecked(NN<TreeItem> item)
{
	NN<ClassData> data = this->clsData;
	gboolean checked;
	gtk_tree_model_get((GtkTreeModel*)data->treeStore, (GtkTreeIter*)item->GetHItem().p, 0, &checked, -1);
	return checked;
}

void UI::GUITreeView::SetChecked(NN<TreeItem> item, Bool checked)
{
	NN<ClassData> data = this->clsData;
	gtk_tree_store_set(data->treeStore, (GtkTreeIter*)item->GetHItem().p, 0, checked, -1);
}

void UI::GUITreeView::SetSelectedItem(NN<TreeItem> item)
{
	NN<ClassData> data = this->clsData;
	GtkTreeIter *iter = (GtkTreeIter*)item->GetHItem().p;
	GtkTreeSelection *selection = gtk_tree_view_get_selection((GtkTreeView*)data->treeView);
	gtk_tree_selection_select_iter(selection, iter);
	GtkTreePath *path = gtk_tree_model_get_path((GtkTreeModel*)data->treeStore, iter);
	gtk_tree_view_scroll_to_cell((GtkTreeView*)data->treeView, path, 0, false, 0, 0);
	gtk_tree_path_free(path);
}

void UI::GUITreeView::SetHasLines(Bool hasLines)
{
	NN<ClassData> data = this->clsData;
	gtk_tree_view_set_enable_tree_lines((GtkTreeView*)data->treeView, hasLines);
}

void UI::GUITreeView::SetHasCheckBox(Bool hasCheckBox)
{
	NN<ClassData> data = this->clsData;
	if (hasCheckBox)
	{
		GtkCellRenderer *renderer = gtk_cell_renderer_toggle_new();
		gtk_tree_view_column_pack_start(data->chkCol, renderer, false);
		gtk_tree_view_column_add_attribute(data->chkCol, renderer, "active", 0);
		g_signal_connect(renderer, "toggled", G_CALLBACK(GUITreeView_OnItemToggled), data.Ptr());
	}
	else
	{
		gtk_tree_view_column_clear(data->chkCol);
	}
}

void UI::GUITreeView::SetHasButtons(Bool hasButtons)
{
}

void UI::GUITreeView::SetAutoFocus(Bool autoFocus)
{
}

Optional<UI::GUITreeView::TreeItem> GUITreeView_SearchItemChild(NN<UI::GUITreeView::ClassData> data, GtkTreePath *selPath, NN<UI::GUITreeView::TreeItem> item)
{
	UIntOS i = item->GetChildCount();
	GtkTreePath *itemPath;
	NN<UI::GUITreeView::TreeItem> child;
	while (i-- > 0)
	{
		if (item->GetChild(i).SetTo(child))
		{
			itemPath = gtk_tree_model_get_path((GtkTreeModel*)data->treeStore, (GtkTreeIter*)child->GetHItem().p);
			if (gtk_tree_path_compare(selPath, itemPath) == 0)
			{
				gtk_tree_path_free(itemPath);
				return child;
			}
			if (GUITreeView_SearchItemChild(data, selPath, child).SetTo(child))
			{
				gtk_tree_path_free(itemPath);
				return child;
			}
			gtk_tree_path_free(itemPath);
		}
	}
	return nullptr;
}

Optional<UI::GUITreeView::TreeItem> GUITreeView_SearchItem(NN<UI::GUITreeView::ClassData> data, GtkTreePath *selPath, NN<Data::ArrayListNN<UI::GUITreeView::TreeItem>> items)
{
	GtkTreePath *itemPath;
	UIntOS i = 0;
	UIntOS j = items->GetCount();
	NN<UI::GUITreeView::TreeItem> item;
	while (i < j)
	{
		item = items->GetItemNoCheck(i);
		itemPath = gtk_tree_model_get_path((GtkTreeModel*)data->treeStore, (GtkTreeIter*)item->GetHItem().p);
		if (gtk_tree_path_compare(selPath, itemPath) == 0)
		{
			gtk_tree_path_free(itemPath);
			return item;
		}
		if (GUITreeView_SearchItemChild(data, selPath, item).SetTo(item))
		{
			gtk_tree_path_free(itemPath);
			return item;
		}
		gtk_tree_path_free(itemPath);
	}
	return nullptr;
}

Optional<UI::GUITreeView::TreeItem> UI::GUITreeView::GetSelectedItem()
{
	NN<ClassData> data = this->clsData;
	GtkTreeSelection *sel = gtk_tree_view_get_selection((GtkTreeView*)data->treeView);
	GtkTreeIter iter;
	if (gtk_tree_selection_get_selected(sel, 0, &iter))
	{
		GtkTreePath *selPath = gtk_tree_model_get_path(GTK_TREE_MODEL(data->treeStore), &iter);
		Optional<TreeItem> item = GUITreeView_SearchItem(data, selPath, this->treeItems);
		gtk_tree_path_free(selPath);
		return item;
	}
	else
	{
		return nullptr;
	}
}

Optional<UI::GUITreeView::TreeItem> UI::GUITreeView::GetHighlightItem()
{
	return this->GetSelectedItem();
}

void UI::GUITreeView::BeginEdit(NN<TreeItem> item)
{
}

Text::CStringNN UI::GUITreeView::GetObjectClass() const
{
	return CSTR("TreeView");
}

IntOS UI::GUITreeView::OnNotify(UInt32 code, IntOS lParam)
{
	if (code == ITEM_TOGGLE_CODE)
	{
		if (this->treeItems.GetCount() == 0)
			return 0;
		GtkTreeIter *iter = (GtkTreeIter*)lParam;
		GtkTreePath *selPath = gtk_tree_model_get_path(GTK_TREE_MODEL(this->clsData->treeStore), iter);
		Optional<TreeItem> item = GUITreeView_SearchItem(this->clsData, selPath, this->treeItems);
		gtk_tree_path_free(selPath);
		NN<TreeItem> nnitem;
		if (item.SetTo(nnitem))
		{
			this->EventItemCheckedChg(nnitem, this->IsChecked(nnitem));
		}
	}
	return 0;
}

void UI::GUITreeView::HandleSelectionChange(UI::UIEvent hdlr, AnyType userObj)
{
	this->selChgHdlrs.Add(hdlr);
	this->selChgObjs.Add(userObj);
}

void UI::GUITreeView::HandleRightClick(UI::UIEvent hdlr, AnyType userObj)
{
	this->rightClkHdlrs.Add(hdlr);
	this->rightClkObjs.Add(userObj);
}
