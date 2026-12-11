#ifndef _SM_UI_GUIMAPTREEVIEW
#define _SM_UI_GUIMAPTREEVIEW
#include "AnyType.h"
#include "Data/CallbackStorage.h"
#include "Map/MapEnv.h"
#include "UI/GUITreeView.h"

namespace UI
{
	class GUIMapTreeView : public GUITreeView
	{
	public:
		typedef struct
		{
			Optional<Map::MapEnv::GroupItem> group;
			UIntOS index;
			Map::MapEnv::ItemType itemType;
			Optional<Map::MapEnv::MapItem> item;
		} ItemIndex;

		typedef void (CALLBACKFUNC TreeDragHandler)(AnyType userObj, NN<ItemIndex> dragItem, NN<ItemIndex> dropItem, DropPosition position);

	private:
		NN<Map::MapEnv> env;
		Data::CallbackStorage<TreeDragHandler> dragHdlr;
		Data::CallbackStorage<UI::UIEvent> itemCheckedChgHdlr;

	private:
		void RemoveItems();
		void FreeItem(NN<UI::GUITreeView::TreeItem> item);
		void AddTreeNode(Optional<UI::GUITreeView::TreeItem> item, Optional<Map::MapEnv::GroupItem> group, UIntOS index);
		void UpdateTreeStatus(NN<UI::GUITreeView::TreeItem> item);
		Optional<UI::GUITreeView::TreeItem> FindTreeItem(NN<UI::GUITreeView::TreeItem> item, NN<Map::MapEnv::MapItem> mapItem);
	public:
		GUIMapTreeView(NN<UI::GUICore> ui, NN<UI::GUIClientControl> parent, NN<Map::MapEnv> env);
		virtual ~GUIMapTreeView();

		virtual IntOS EventBeginLabelEdit(NN<TreeItem> item);
		virtual IntOS EventEndLabelEdit(NN<TreeItem> item, UnsafeArray<const UTF8Char> newLabel);
		virtual void EventDragItem(NN<TreeItem> dragItem, NN<TreeItem> dropItem, DropPosition position);
		virtual void EventItemCheckedChg(NN<TreeItem> item, Bool checked);
		virtual UI::EventState EventKeyDown(UI::GUIControl::GUIKey key, Bool ctrlDown);
		virtual Text::CStringNN GetObjectClass() const;

		void SetDragHandler(TreeDragHandler dragHdlr, AnyType dragObj);
		void SetEnv(NN<Map::MapEnv> env);
		void UpdateTree();
		void AddSubGroup(NN<UI::GUITreeView::TreeItem> item);
		void RemoveItem(NN<UI::GUITreeView::TreeItem> item);
		void ExpandColl(NN<ItemIndex> ind);
		void HandleItemCheckedChg(UI::UIEvent hdlr, AnyType userObj);
	};
}
#endif
