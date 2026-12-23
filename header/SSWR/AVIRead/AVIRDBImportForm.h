#ifndef _SM_SSWR_AVIREAD_AVIRDBIMPORTFORM
#define _SM_SSWR_AVIREAD_AVIRDBIMPORTFORM
#include "DB/DBTool.h"
#include "SSWR/AVIRead/AVIRCore.h"
#include "UI/GUIButton.h"
#include "UI/GUICheckBox.h"
#include "UI/GUICheckedListBox.h"
#include "UI/GUIForm.h"
#include "UI/GUILabel.h"
#include "UI/GUIListView.h"
#include "UI/GUIPanel.h"
#include "UI/GUITextBox.h"

namespace SSWR
{
	namespace AVIRead
	{
		class AVIRDBImportForm : public UI::GUIForm
		{
		private:
			struct SourceTables
			{
				Data::ArrayListStringNN names;
				Data::ArrayListNative<Bool> checked;

				~SourceTables();
			};

			NN<UI::GUIPanel> pnlControl;
			NN<UI::GUILabel> lblSchema;
			NN<UI::GUITextBox> txtSchema;
			NN<UI::GUILabel> lblSQLGroup;
			NN<UI::GUITextBox> txtSQLGroup;
			NN<UI::GUICheckBox> chkSkipGDB;
			NN<UI::GUIButton> btnImport;
			NN<UI::GUITextBox> txtStatus;
			NN<UI::GUIListView> lvSource;
			NN<UI::GUIButton> btnCheckAll;
			NN<UI::GUIButton> btnUncheckAll;
			NN<UI::GUICheckedListBox> lbTables;
			NN<UI::GUIListView> lvResult;
			NN<SSWR::AVIRead::AVIRCore> core;
			NN<DB::DBTool> db;
			Data::ArrayListStringNN sourceFiles;
			Data::ArrayListStringNN sourceSchemas;
			Data::ArrayListNative<UIntOS> sourceRows;
			Data::ArrayListNN<SourceTables> sourceTables;
			Data::ArrayListStringNN resultSchemas;
			Data::ArrayListStringNN resultTables;
			Bool updatingSchema;
			UIntOS tableSourceIndex;

			static void __stdcall OnDropFiles(AnyType userObj, Data::DataArray<NN<Text::String>> files);
			static void __stdcall OnImportClicked(AnyType userObj);
			static void __stdcall OnSourceSelChanged(AnyType userObj);
			static void __stdcall OnSchemaChanged(AnyType userObj);
			static void __stdcall OnCheckAllClicked(AnyType userObj);
			static void __stdcall OnUncheckAllClicked(AnyType userObj);
			static Bool ExtractSchemaNameFromPath(Text::CStringNN path, NN<Text::StringBuilderUTF8> sb);
			static void DetectTargetSchema(Text::CStringNN sourcePath, NN<DB::ReadingDB> srcDB, NN<Text::StringBuilderUTF8> sb);
			Optional<DB::ReadingDB> OpenSource(NN<Text::String> filePath);
			void SaveTableSelection();
			void SetAllTablesChecked(Bool checked);
			void SelectFiles(Data::DataArray<NN<Text::String>> files);
			void ImportFiles();
			Bool EnsureSchema(Text::CString targetSchema, NN<Text::StringBuilderUTF8> errMsg);
			void ImportDatabase(Text::CStringNN sourcePath, NN<DB::ReadingDB> srcDB, NN<SourceTables> tables, Text::CString targetSchema, UIntOS sqlGroup, Bool skipGDB, OutParam<UIntOS> totalInserted, OutParam<UIntOS> totalFailed);
			IntOS FlushInsertBatch(NN<Text::StringBuilderUTF8> sbInsert, UIntOS insertCnt, InOutParam<UIntOS> insertedCnt, InOutParam<UIntOS> failedCnt, NN<Text::StringBuilderUTF8> firstErr);
			void AddResultRow(Text::CStringNN source, Text::CString targetSchema, Text::CStringNN table, Text::CStringNN action, UIntOS inserted, UIntOS failed, Text::CStringNN message);
		public:
			AVIRDBImportForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<DB::DBTool> db);
			virtual ~AVIRDBImportForm();

			virtual void OnMonitorChanged();
		};
	}
}
#endif
