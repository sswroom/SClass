#ifndef _SM_SSWR_AVIREAD_AVIRDBVERIFYGEOMETRYFORM
#define _SM_SSWR_AVIREAD_AVIRDBVERIFYGEOMETRYFORM
#include "DB/DBConn.h"
#include "SSWR/AVIRead/AVIRCore.h"
#include "UI/GUIButton.h"
#include "UI/GUIForm.h"
#include "UI/GUILabel.h"
#include "UI/GUIListView.h"
#include "UI/GUIPanel.h"
#include "UI/GUITextBox.h"

namespace SSWR
{
	namespace AVIRead
	{
		class AVIRDBVerifyGeometryForm : public UI::GUIForm
		{
		private:
			NN<UI::GUIPanel> pnlControl;
			NN<UI::GUIButton> btnVerify;
			NN<UI::GUILabel> lblPercentage;
			NN<UI::GUITextBox> txtPercentage;
			NN<UI::GUITextBox> txtStatus;
			NN<UI::GUIListView> lvProblems;
			NN<SSWR::AVIRead::AVIRCore> core;
			NN<DB::ReadingDB> source;
			Optional<DB::DBConn> db;
			NN<Text::String> schema;

			static void __stdcall OnVerifyClicked(AnyType userObj);
			void Verify();
			void VerifyOtherSQL(NN<DB::DBConn> db, Text::CStringNN percentageText);
			void VerifyFile(Double percentage);
			void ShowDBError(Text::CStringNN context);
		public:
			AVIRDBVerifyGeometryForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<DB::ReadingDB> source, NN<Text::String> schema);
			virtual ~AVIRDBVerifyGeometryForm();

			virtual void OnMonitorChanged();
		};
	}
}
#endif
