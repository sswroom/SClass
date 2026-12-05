#ifndef _SM_SSWR_AVIREAD_AVIRCANGJIEDATAFORM
#define _SM_SSWR_AVIREAD_AVIRCANGJIEDATAFORM
#include "SSWR/AVIRead/AVIRCore.h"
#include "Text/CangjieData.h"
#include "UI/GUIButton.h"
#include "UI/GUIForm.h"
#include "UI/GUILabel.h"
#include "UI/GUIPanel.h"
#include "UI/GUITextBox.h"

namespace SSWR
{
	namespace AVIRead
	{
		class AVIRCangjieGrid;

		class AVIRCangjieDataForm : public UI::GUIForm
		{
		private:
			NN<SSWR::AVIRead::AVIRCore> core;
			NN<Text::CangjieData> data;
			NN<AVIRCangjieGrid> grid;
			NN<UI::GUIPanel> pnlRight;
			NN<UI::GUILabel> lblRange;
			NN<UI::GUILabel> lblSelected;
			NN<UI::GUITextBox> txtGoto;
			NN<UI::GUITextBox> txtBlock;
			NN<UI::GUITextBox> txtCode;
			UInt32 selectedChar;
			Bool modified;

			Bool HasPendingEdit();
			static void __stdcall OnPrevClicked(AnyType userObj);
			static void __stdcall OnNextClicked(AnyType userObj);
			static void __stdcall OnGotoClicked(AnyType userObj);
			static void __stdcall OnApplyClicked(AnyType userObj);
			static void __stdcall OnFontClicked(AnyType userObj);
			static void __stdcall OnImportRIMEClicked(AnyType userObj);
			static void __stdcall OnExportClicked(AnyType userObj);
			static Bool __stdcall OnClosing(AnyType userObj, UI::GUIForm::CloseReason reason);
			static void __stdcall FileHandler(AnyType userObj, Data::DataArray<NN<Text::String>> files);

			void ImportRIME(Text::CStringNN fileName);
		public:
			AVIRCangjieDataForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<Text::CangjieData> data);
			virtual ~AVIRCangjieDataForm();
			virtual void OnMonitorChanged();
			virtual void EventMenuClicked(UInt16 cmdId);
			void SelectChar(UInt32 charCode);
		};
	}
}
#endif
