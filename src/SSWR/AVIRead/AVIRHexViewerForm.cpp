#include "Stdafx.h"
#include "Data/ByteBuffer.h"
#include "Core/ByteTool_C.h"
#include "IO/StmData/MemoryDataCopy.h"
#include "SSWR/AVIRead/AVIRHexViewerForm.h"
#include "SSWR/AVIRead/AVIRHexViewerGoToForm.h"
#include "Text/CharUtil.h"
#include "Text/MyString.h"
#include "Text/MyStringFloat.h"
#include "Text/MyStringW.h"
#include "UI/GUIFileDialog.h"
#include "UI/GUIFontDialog.h"

typedef enum
{
	MNU_GOTO = 101,
} MenuItems;

void __stdcall SSWR::AVIRead::AVIRHexViewerForm::OnFilesDrop(AnyType userObj, Data::DataArray<NN<Text::String>> files)
{
	NN<SSWR::AVIRead::AVIRHexViewerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRHexViewerForm>();
	Bool dynamicSize = me->chkDynamicSize->IsChecked();
	UIntOS i = 0;
	UIntOS nFiles = files.GetCount();
	while (i < nFiles)
	{
		if (me->LoadFile(files[i]->ToCString(), dynamicSize))
		{
			break;
		}
		i++;
	}
}

void __stdcall SSWR::AVIRead::AVIRHexViewerForm::OnEndianChg(AnyType userObj, Bool newState)
{
	NN<SSWR::AVIRead::AVIRHexViewerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRHexViewerForm>();
	OnOffsetChg(userObj, me->hexView->GetCurrOfst());
}

void __stdcall SSWR::AVIRead::AVIRHexViewerForm::OnOffsetChg(AnyType userObj, UInt64 ofst)
{
	NN<SSWR::AVIRead::AVIRHexViewerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRHexViewerForm>();
	UInt8 buff[8];
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr;
	UIntOS readSize = me->hexView->GetFileData(ofst, 8, BYTEARR(buff));
	Bool bigEndian = me->radEndianBig->IsSelected();
	if (readSize >= 1)
	{
		sptr = Text::StrInt16(sbuff, (Int8)buff[0]);
		me->txtInt8->SetText(CSTRZP(sbuff, sptr));
		sptr = Text::StrUInt16(sbuff, buff[0]);
		me->txtUInt8->SetText(CSTRZP(sbuff, sptr));
	}
	else
	{
		me->txtInt8->SetText(CSTR("-"));
		me->txtUInt8->SetText(CSTR("-"));
	}
	if (readSize >= 2)
	{
		if (bigEndian)
		{
			sptr = Text::StrInt16(sbuff, ReadMInt16(buff));
			me->txtInt16->SetText(CSTRZP(sbuff, sptr));
			sptr = Text::StrUInt16(sbuff, ReadMUInt16(buff));
			me->txtUInt16->SetText(CSTRZP(sbuff, sptr));
		}
		else
		{
			sptr = Text::StrInt16(sbuff, ReadLInt16(buff));
			me->txtInt16->SetText(CSTRZP(sbuff, sptr));
			sptr = Text::StrUInt16(sbuff, ReadLUInt16(buff));
			me->txtUInt16->SetText(CSTRZP(sbuff, sptr));
		}
	}
	else
	{
		me->txtInt16->SetText(CSTR("-"));
		me->txtUInt16->SetText(CSTR("-"));
	}
	if (readSize >= 4)
	{
		if (bigEndian)
		{
			sptr = Text::StrInt32(sbuff, ReadMInt32(buff));
			me->txtInt32->SetText(CSTRZP(sbuff, sptr));
			sptr = Text::StrUInt32(sbuff, ReadMUInt32(buff));
			me->txtUInt32->SetText(CSTRZP(sbuff, sptr));
			sptr = Text::StrDouble(sbuff, ReadMFloat(buff));
			me->txtFloat32->SetText(CSTRZP(sbuff, sptr));
		}
		else
		{
			sptr = Text::StrInt32(sbuff, ReadLInt32(buff));
			me->txtInt32->SetText(CSTRZP(sbuff, sptr));
			sptr = Text::StrUInt32(sbuff, ReadLUInt32(buff));
			me->txtUInt32->SetText(CSTRZP(sbuff, sptr));
			sptr = Text::StrDouble(sbuff, ReadLFloat(buff));
			me->txtFloat32->SetText(CSTRZP(sbuff, sptr));
		}
	}
	else
	{
		me->txtInt32->SetText(CSTR("-"));
		me->txtUInt32->SetText(CSTR("-"));
		me->txtFloat32->SetText(CSTR("-"));
	}
	if (readSize >= 8)
	{
		if (bigEndian)
		{
			sptr = Text::StrInt64(sbuff, ReadMInt64(buff));
			me->txtInt64->SetText(CSTRZP(sbuff, sptr));
			sptr = Text::StrUInt64(sbuff, ReadMUInt64(buff));
			me->txtUInt64->SetText(CSTRZP(sbuff, sptr));
			sptr = Text::StrDouble(sbuff, ReadMDouble(buff));
			me->txtFloat64->SetText(CSTRZP(sbuff, sptr));
		}
		else
		{
			sptr = Text::StrInt64(sbuff, ReadLInt64(buff));
			me->txtInt64->SetText(CSTRZP(sbuff, sptr));
			sptr = Text::StrUInt64(sbuff, ReadLUInt64(buff));
			me->txtUInt64->SetText(CSTRZP(sbuff, sptr));
			sptr = Text::StrDouble(sbuff, ReadLDouble(buff));
			me->txtFloat64->SetText(CSTRZP(sbuff, sptr));
		}
	}
	else
	{
		me->txtInt64->SetText(CSTR("-"));
		me->txtUInt64->SetText(CSTR("-"));
		me->txtFloat64->SetText(CSTR("-"));
	}
	if (Text::CharUtil::UTF8CharValid(buff))
	{
		UTF32Char c;
		Text::StrReadChar(buff, c);
		sptr = Text::StrHexVal32V(Text::StrConcatC(sbuff, UTF8STRC("0x")), (UInt32)c);
		me->txtUTF8Code->SetText(CSTRZP(sbuff, sptr));
	}
	else
	{
		me->txtUTF8Code->SetText(CSTR("-"));
	}
	sptr = Text::StrHexVal64V(Text::StrConcatC(sbuff, UTF8STRC("0x")), ofst);
	me->txtOffset->SetText(CSTRZP(sbuff, sptr));

	Data::Timestamp maxTime = Data::Timestamp::Now();
	Data::Timestamp minTime = maxTime.AddYear(-10);
	Data::Timestamp ts;
	Bool timeFound = false;
	maxTime = maxTime.AddYear(10);
	if (readSize >= 8)
	{
		Int64 val = bigEndian ? ReadMInt64(buff) : ReadLInt64(buff);
		if (!timeFound)
		{
			ts = Data::Timestamp::FromEpochMS(val, Data::DateTimeUtil::GetLocalTzQhr());
			if (ts >= minTime && ts <= maxTime)
			{
				sptr = ts.ToString(sbuff);
				me->txtDateTime->SetText(CSTRZP(sbuff, sptr));
				me->txtDateTimeFormat->SetText(CSTR("Epoch ms"));
				timeFound = true;
			}
		}
		if (!timeFound)
		{
			ts = Data::Timestamp::FromEpochSec(val, Data::DateTimeUtil::GetLocalTzQhr());
			if (ts >= minTime && ts <= maxTime)
			{
				sptr = ts.ToString(sbuff);
				me->txtDateTime->SetText(CSTRZP(sbuff, sptr));
				me->txtDateTimeFormat->SetText(CSTR("Epoch sec"));
				timeFound = true;
			}
		}
		if (!timeFound)
		{
			ts = Data::Timestamp::FromEpochUS(val, Data::DateTimeUtil::GetLocalTzQhr());
			if (ts >= minTime && ts <= maxTime)
			{
				sptr = ts.ToString(sbuff);
				me->txtDateTime->SetText(CSTRZP(sbuff, sptr));
				me->txtDateTimeFormat->SetText(CSTR("Epoch us"));
				timeFound = true;
			}
		}
		if (!timeFound)
		{
			ts = Data::Timestamp::FromEpochNS(val, Data::DateTimeUtil::GetLocalTzQhr());
			if (ts >= minTime && ts <= maxTime)
			{
				sptr = ts.ToString(sbuff);
				me->txtDateTime->SetText(CSTRZP(sbuff, sptr));
				me->txtDateTimeFormat->SetText(CSTR("Epoch ns"));
				timeFound = true;
			}
		}
		if (!timeFound)
		{
			ts = Data::Timestamp::FromFILETIME(&val, Data::DateTimeUtil::GetLocalTzQhr());
			if (ts >= minTime && ts <= maxTime)
			{
				sptr = ts.ToString(sbuff);
				me->txtDateTime->SetText(CSTRZP(sbuff, sptr));
				me->txtDateTimeFormat->SetText(CSTR("FILETIME"));
				timeFound = true;
			}
		}
		if (!timeFound)
		{
			ts = Data::Timestamp::FromDotNetTicks(val, Data::DateTimeUtil::GetLocalTzQhr());
			if (ts >= minTime && ts <= maxTime)
			{
				sptr = ts.ToString(sbuff);
				me->txtDateTime->SetText(CSTRZP(sbuff, sptr));
				me->txtDateTimeFormat->SetText(CSTR("DotNetTicks"));
				timeFound = true;
			}
		}
	}
	if (!timeFound && readSize >= 4)
	{
		UInt32 val = bigEndian ? ReadMUInt32(buff) : ReadLUInt32(buff);
		ts = Data::Timestamp::FromEpochSec(val, Data::DateTimeUtil::GetLocalTzQhr());
		if (ts >= minTime && ts <= maxTime)
		{
			sptr = ts.ToString(sbuff);
			me->txtDateTime->SetText(CSTRZP(sbuff, sptr));
			me->txtDateTimeFormat->SetText(CSTR("Epoch sec32"));
			timeFound = true;
		}
	}
	if (!timeFound)
	{
		me->txtDateTime->SetText(CSTR("-"));
		me->txtDateTimeFormat->SetText(CSTR("-"));
	}

	Text::StringBuilderUTF8 sb;
	if (me->hexView->GetFrameName(sb))
	{
		me->txtFrameName->SetText(sb.ToCString());
		Data::ArrayListNN<const IO::FileAnalyse::FrameDetail::FieldInfo> fieldList;
		Data::ArrayListNN<const IO::FileAnalyse::FrameDetail::FieldInfo> areaList;
		me->hexView->GetAreaInfos(areaList);
		me->hexView->GetFieldInfos(fieldList);
		NN<const IO::FileAnalyse::FrameDetail::FieldInfo> field;
		if (fieldList.GetCount() == 0)
		{
			me->txtFieldDetail->SetText(CSTR("-"));
		}
		else
		{
			UIntOS i;
			UIntOS j = areaList.GetCount();
			sb.ClearStr();
			if (j > 0)
			{
				sb.AppendC(UTF8STRC("Location: "));
				i = 0;
				while (i < j)
				{
					if (i > 0)
					{
						if (i & 3)
							sb.AppendC(UTF8STRC(" > "));
						else
							sb.AppendC(UTF8STRC(" > \r\n\t"));
					}
					sb.Append(areaList.GetItemNoCheck(i)->name);
					i++;
				}
				sb.AppendC(UTF8STRC("\r\n"));
			}
			i = 0;
			j = fieldList.GetCount();
			while (i < j)
			{
				if (sb.leng > 0)
				{
					sb.AppendC(UTF8STRC("\r\n"));
				}
				field = fieldList.GetItemNoCheck(i);
				sb.Append(field->name);
				sb.AppendUTF8Char('=');
				sb.Append(field->value);
				i++;
			}
			me->txtFieldDetail->SetText(sb.ToCString());
		}
		me->btnDevrivedBuff->SetEnabled(me->hexView->GetDevrivedBuff().NotNull());
	}
	else
	{
		me->txtFrameName->SetText(CSTR("-"));
		me->txtFieldDetail->SetText(CSTR("-"));
		me->btnDevrivedBuff->SetEnabled(false);
	}
}

void __stdcall SSWR::AVIRead::AVIRHexViewerForm::OnFontClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRHexViewerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRHexViewerForm>();
	NN<UI::GUIFontDialog> dlg = me->ui->NewFontDialog(me->fontName, me->fontHeightPt, me->fontIsBold, false);
	NN<Text::String> fontName;
	if (dlg->ShowDialog(me->GetHandle()) && dlg->GetFontName().SetTo(fontName))
	{
		me->SetFont(fontName->ToCString(), dlg->GetFontSizePt(), dlg->IsBold());
		me->hexView->UpdateFont();
	}
	dlg.Delete();
}

void __stdcall SSWR::AVIRead::AVIRHexViewerForm::OnNextUnkClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRHexViewerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRHexViewerForm>();
	if (!me->hexView->GoToNextUnkField())
	{
		me->ui->ShowMsgOK(CSTR("No unknown field found"), CSTR("Hex Viewer"), me);
	}
}

void __stdcall SSWR::AVIRead::AVIRHexViewerForm::OnOpenFileClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRHexViewerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRHexViewerForm>();
	NN<UI::GUIFileDialog> dlg = me->ui->NewFileDialog(L"SSWR", L"AVIRead", L"HexViewerOpen", false);
	dlg->SetAllowMultiSel(false);
	if (dlg->ShowDialog(me->GetHandle()))
	{
		me->LoadFile(dlg->GetFileName()->ToCString(), me->chkDynamicSize->IsChecked());
	}
	dlg.Delete();
}

void __stdcall SSWR::AVIRead::AVIRHexViewerForm::OnExtractBeginClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRHexViewerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRHexViewerForm>();
	UTF8Char sbuff[17];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrHexVal64V(sbuff, me->hexView->GetCurrOfst());
	me->txtExtractBegin->SetText(CSTRZP(sbuff, sptr));
}

void __stdcall SSWR::AVIRead::AVIRHexViewerForm::OnExtractEndClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRHexViewerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRHexViewerForm>();
	UTF8Char sbuff[17];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrHexVal64V(sbuff, me->hexView->GetCurrOfst());
	me->txtExtractEnd->SetText(CSTRZP(sbuff, sptr));
}

void __stdcall SSWR::AVIRead::AVIRHexViewerForm::OnExtractClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRHexViewerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRHexViewerForm>();
	UTF8Char sbuff[17];
	UInt64 beginOfst;
	UInt64 endOfst;
	me->txtExtractBegin->GetText(sbuff);
	if (!Text::StrHex2UInt64V(sbuff, beginOfst))
	{
		me->ui->ShowMsgOK(CSTR("Error in parsing begin offset"), CSTR("Hex Viewer"), me);
		return;
	}
	me->txtExtractEnd->GetText(sbuff);
	if (!Text::StrHex2UInt64V(sbuff, endOfst))
	{
		me->ui->ShowMsgOK(CSTR("Error in parsing end offset"), CSTR("Hex Viewer"), me);
		return;
	}
	if (beginOfst >= endOfst)
	{
		me->ui->ShowMsgOK(CSTR("Current Offsets are not valid to extract file"), CSTR("Hex Viewer"), me);
		return;
	}
	endOfst -= beginOfst;
	UIntOS buffSize;
	NN<UI::GUIFileDialog> dlg = me->ui->NewFileDialog(L"SSWR", L"AVIRead", L"HexViewerExtract", true);
	dlg->AddFilter(CSTR("*.dat"), CSTR("Data File"));
	if (dlg->ShowDialog(me->GetHandle()))
	{
		IO::FileStream fs(dlg->GetFileName(), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
		if (endOfst < 1048576)
		{
			Data::ByteBuffer buff((UIntOS)endOfst);
			buffSize = me->hexView->GetFileData(beginOfst, (UIntOS)endOfst, buff);
			fs.Write(buff.WithSize(buffSize));
		}
		else
		{
			Bool hasError = false;
			Data::ByteBuffer buff(1048576);
			while (endOfst >= 1048576)
			{
				buffSize = me->hexView->GetFileData(beginOfst, 1048576, buff);
				fs.Write(buff.WithSize(buffSize));
				beginOfst += 1048576;
				endOfst -= 1048576;
				if (buffSize != 1048576)
				{
					hasError = true;
					break;
				}
			}
			if (!hasError && endOfst > 0)
			{
				buffSize = me->hexView->GetFileData(beginOfst, (UIntOS)endOfst, buff);
				fs.Write(buff.WithSize(buffSize));
				beginOfst += endOfst;
				if (buffSize != endOfst)
				{
					hasError = true;
				}
			}
			if (hasError)
			{
				me->ui->ShowMsgOK(CSTR("Error in reading from source file"), CSTR("Hex Viewer"), me);
			}
		}
	}
	dlg.Delete();
}

void __stdcall SSWR::AVIRead::AVIRHexViewerForm::OnDevrivedBuffClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRHexViewerForm> me = userObj.GetNN<SSWR::AVIRead::AVIRHexViewerForm>();
	NN<Data::ByteBuffer> devBuff;
	if (!me->hexView->GetDevrivedBuff().SetTo(devBuff))
	{
		me->ui->ShowMsgOK(CSTR("No devrived buffer available"), CSTR("Hex Viewer"), me);
		return;
	}
	IO::StmData::MemoryDataCopy memData(devBuff->SubArray(0));
	me->core->OpenHex(memData, me->hexView->CreateDevrivedAnaylse());
}

Bool SSWR::AVIRead::AVIRHexViewerForm::LoadFile(Text::CStringNN fileName, Bool dynamicSize)
{
	Bool succ = this->hexView->LoadFile(fileName, dynamicSize);
	if (succ)
	{
		Text::CStringNN name;
		if (this->hexView->GetAnalyzerName().SetTo(name))
		{
			this->txtFileFormat->SetText(name);
		}
		else if (dynamicSize)
		{
			this->txtFileFormat->SetText(CSTR("Unknown (Dynamic Size cannot determine)"));
		}
		else
		{
			this->txtFileFormat->SetText(CSTR("Unknown"));
		}

		Text::StringBuilderUTF8 sb;
		sb.AppendC(UTF8STRC("Hex Viewer - "));
		sb.Append(fileName);
		this->SetText(sb.ToCString());
	}
	return succ;
}

SSWR::AVIRead::AVIRHexViewerForm::AVIRHexViewerForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core) : UI::GUIForm(parent, 800, 600, ui)
{
	this->SetText(CSTR("Hex Viewer"));
	this->SetFont(nullptr, 8.25, false);
	
	this->core = core;
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));

	this->tcMain = ui->NewTabControl(*this);
	this->tcMain->SetRect(0, 0, 100, 232, false);
	this->tcMain->SetDockType(UI::GUIControl::DockType::Bottom);
	NEW_CLASSNN(this->hexView, UI::GUIHexFileView(ui, *this, this->core->GetDrawEngine(), nullptr));
	this->hexView->SetDockType(UI::GUIControl::DockType::Fill);
	this->hexView->HandleOffsetChg(OnOffsetChg, this);
	
	this->tpValues = this->tcMain->AddTabPage(CSTR("Values"));
	this->lblEndian = ui->NewLabel(this->tpValues, CSTR("Endian"));
	this->lblEndian->SetRect(4, 4, 100, 23, false);
	this->radEndianLittle = ui->NewRadioButton(this->tpValues, CSTR("Little Endian"), true);
	this->radEndianLittle->SetRect(104, 4, 150, 23, false);
	this->radEndianBig = ui->NewRadioButton(this->tpValues, CSTR("Big Endian"), false);
	this->radEndianBig->SetRect(254, 4, 150, 23, false);
	this->radEndianBig->HandleSelectedChange(OnEndianChg, this);
	this->lblOffset = ui->NewLabel(this->tpValues, CSTR("Offset"));
	this->lblOffset->SetRect(4, 28, 100, 23, false);
	this->txtOffset = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtOffset->SetRect(104, 28, 150, 23, false);
	this->txtOffset->SetReadOnly(true);
	this->lblUTF8Code = ui->NewLabel(this->tpValues, CSTR("UTF-8 Code"));
	this->lblUTF8Code->SetRect(4, 52, 100, 23, false);
	this->txtUTF8Code = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtUTF8Code->SetRect(104, 52, 150, 23, false);
	this->txtUTF8Code->SetReadOnly(true);
	this->lblFloat32 = ui->NewLabel(this->tpValues, CSTR("Float32"));
	this->lblFloat32->SetRect(4, 76, 100, 23, false);
	this->txtFloat32 = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtFloat32->SetRect(104, 76, 150, 23, false);
	this->txtFloat32->SetReadOnly(true);
	this->lblFloat64 = ui->NewLabel(this->tpValues, CSTR("Float64"));
	this->lblFloat64->SetRect(4, 100, 100, 23, false);
	this->txtFloat64 = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtFloat64->SetRect(104, 100, 150, 23, false);
	this->txtFloat64->SetReadOnly(true);
	this->lblInt8 = ui->NewLabel(this->tpValues, CSTR("Int8"));
	this->lblInt8->SetRect(254, 28, 100, 23, false);
	this->txtInt8 = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtInt8->SetRect(354, 28, 150, 23, false);
	this->txtInt8->SetReadOnly(true);
	this->lblInt16 = ui->NewLabel(this->tpValues, CSTR("Int16"));
	this->lblInt16->SetRect(254, 52, 100, 23, false);
	this->txtInt16 = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtInt16->SetRect(354, 52, 150, 23, false);
	this->txtInt16->SetReadOnly(true);
	this->lblInt32 = ui->NewLabel(this->tpValues, CSTR("Int32"));
	this->lblInt32->SetRect(254, 76, 100, 23, false);
	this->txtInt32 = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtInt32->SetRect(354, 76, 150, 23, false);
	this->txtInt32->SetReadOnly(true);
	this->lblInt64 = ui->NewLabel(this->tpValues, CSTR("Int64"));
	this->lblInt64->SetRect(254, 100, 100, 23, false);
	this->txtInt64 = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtInt64->SetRect(354, 100, 150, 23, false);
	this->txtInt64->SetReadOnly(true);
	this->lblUInt8 = ui->NewLabel(this->tpValues, CSTR("UInt8"));
	this->lblUInt8->SetRect(504, 28, 100, 23, false);
	this->txtUInt8 = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtUInt8->SetRect(604, 28, 150, 23, false);
	this->txtUInt8->SetReadOnly(true);
	this->lblUInt16 = ui->NewLabel(this->tpValues, CSTR("UInt16"));
	this->lblUInt16->SetRect(504, 52, 100, 23, false);
	this->txtUInt16 = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtUInt16->SetRect(604, 52, 150, 23, false);
	this->txtUInt16->SetReadOnly(true);
	this->lblUInt32 = ui->NewLabel(this->tpValues, CSTR("UInt32"));
	this->lblUInt32->SetRect(504, 76, 100, 23, false);
	this->txtUInt32 = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtUInt32->SetRect(604, 76, 150, 23, false);
	this->txtUInt32->SetReadOnly(true);
	this->lblUInt64 = ui->NewLabel(this->tpValues, CSTR("UInt64"));
	this->lblUInt64->SetRect(504, 100, 100, 23, false);
	this->txtUInt64 = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtUInt64->SetRect(604, 100, 150, 23, false);
	this->txtUInt64->SetReadOnly(true);
	this->lblDateTime = ui->NewLabel(this->tpValues, CSTR("DateTime"));
	this->lblDateTime->SetRect(4, 124, 100, 23, false);
	this->txtDateTime = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtDateTime->SetRect(104, 124, 200, 23, false);
	this->txtDateTime->SetReadOnly(true);
	this->txtDateTimeFormat = ui->NewTextBox(this->tpValues, CSTR(""));
	this->txtDateTimeFormat->SetRect(304, 124, 150, 23, false);
	this->txtDateTimeFormat->SetReadOnly(true);
	this->btnFont = ui->NewButton(this->tpValues, CSTR("Sel Font"));
	this->btnFont->SetRect(4, 148, 75, 23, false);
	this->btnFont->HandleButtonClick(OnFontClicked, this);
	this->btnNextUnk = ui->NewButton(this->tpValues, CSTR("Next Unknown"));
	this->btnNextUnk->SetRect(84, 148, 75, 23, false);
	this->btnNextUnk->HandleButtonClick(OnNextUnkClicked, this);
	this->chkDynamicSize = ui->NewCheckBox(this->tpValues, CSTR("Dynamic Size"), false);
	this->chkDynamicSize->SetRect(164, 148, 100, 23, false);
	this->btnOpenFile = ui->NewButton(this->tpValues, CSTR("Open"));
	this->btnOpenFile->SetRect(604, 148, 75, 23, false);
	this->btnOpenFile->HandleButtonClick(OnOpenFileClicked, this);

	this->tpAnalyse = this->tcMain->AddTabPage(CSTR("Analyse"));
	this->lblFileFormat = ui->NewLabel(this->tpAnalyse, CSTR("File Format"));
	this->lblFileFormat->SetRect(4, 4, 100, 23, false);
	this->txtFileFormat = ui->NewTextBox(this->tpAnalyse, CSTR(""));
	this->txtFileFormat->SetRect(104, 4, 500, 23, false);
	this->txtFileFormat->SetReadOnly(true);
	this->lblFrameName = ui->NewLabel(this->tpAnalyse, CSTR("Frame Name"));
	this->lblFrameName->SetRect(4, 28, 100, 23, false);
	this->txtFrameName = ui->NewTextBox(this->tpAnalyse, CSTR(""));
	this->txtFrameName->SetRect(104, 28, 500, 23, false);
	this->txtFrameName->SetReadOnly(true);
	this->lblFieldDetail = ui->NewLabel(this->tpAnalyse, CSTR("Field Detail"));
	this->lblFieldDetail->SetRect(4, 52, 100, 23, false);
	this->txtFieldDetail = ui->NewTextBox(this->tpAnalyse, CSTR(""), true);
	this->txtFieldDetail->SetRect(104, 52, 500, 128, false);
	this->txtFieldDetail->SetReadOnly(true);
	this->btnDevrivedBuff = ui->NewButton(this->tpAnalyse, CSTR("Devrived Buff"));
	this->btnDevrivedBuff->SetRect(4, 76, 100, 23, false);
	this->btnDevrivedBuff->SetEnabled(false);
	this->btnDevrivedBuff->HandleButtonClick(OnDevrivedBuffClicked, this);


	this->tpExtract = this->tcMain->AddTabPage(CSTR("Extract"));
	this->lblExtractBegin = ui->NewLabel(this->tpExtract, CSTR("Begin"));
	this->lblExtractBegin->SetRect(4, 4, 100, 23, false);
	this->txtExtractBegin = ui->NewTextBox(this->tpExtract, CSTR("0"));
	this->txtExtractBegin->SetRect(104, 4, 200, 23, false);
	this->txtExtractBegin->SetReadOnly(true);
	this->btnExtractBegin = ui->NewButton(this->tpExtract, CSTR("Set"));
	this->btnExtractBegin->SetRect(304, 4, 75, 23, false);
	this->btnExtractBegin->HandleButtonClick(OnExtractBeginClicked, this);
	this->lblExtractEnd = ui->NewLabel(this->tpExtract, CSTR("End"));
	this->lblExtractEnd->SetRect(4, 28, 100, 23, false);
	this->txtExtractEnd = ui->NewTextBox(this->tpExtract, CSTR("0"));
	this->txtExtractEnd->SetRect(104, 28, 200, 23, false);
	this->txtExtractEnd->SetReadOnly(true);
	this->btnExtractEnd = ui->NewButton(this->tpExtract, CSTR("Set"));
	this->btnExtractEnd->SetRect(304, 28, 75, 23, false);
	this->btnExtractEnd->HandleButtonClick(OnExtractEndClicked, this);
	this->btnExtract = ui->NewButton(this->tpExtract, CSTR("Extract"));
	this->btnExtract->SetRect(104, 52, 75, 23, false);
	this->btnExtract->HandleButtonClick(OnExtractClicked, this);
	
	NEW_CLASSNN(this->mnuMain, UI::GUIMainMenu());
	NN<UI::GUIMenu> mnu = this->mnuMain->AddSubMenu(CSTR("Navigate"));
	mnu->AddItem(CSTR("Go To..."), MNU_GOTO, UI::GUIMenu::KM_CONTROL, UI::GUIControl::GK_G);
	this->SetMenu(this->mnuMain);

	this->HandleDropFiles(OnFilesDrop, this);
}

SSWR::AVIRead::AVIRHexViewerForm::~AVIRHexViewerForm()
{
}

void SSWR::AVIRead::AVIRHexViewerForm::EventMenuClicked(UInt16 cmdId)
{
	switch (cmdId)
	{
	case MNU_GOTO:
	{
		SSWR::AVIRead::AVIRHexViewerGoToForm frm(nullptr, this->ui, this->core, this->hexView->GetCurrOfst(), this->hexView->GetFileSize());
		if (frm.ShowDialog(this))
		{
			this->hexView->GoToOffset(frm.GetOffset());
		}
		break;
	}
	}
}

void SSWR::AVIRead::AVIRHexViewerForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}

void SSWR::AVIRead::AVIRHexViewerForm::SetData(NN<IO::StreamData> fd, Optional<IO::FileAnalyse::FileAnalyser> fileAnalyse)
{
	if (this->hexView->LoadData(fd->GetPartialData(0, fd->GetDataSize()), fileAnalyse))
	{
		Text::CStringNN name;
		if (this->hexView->GetAnalyzerName().SetTo(name))
		{
			this->txtFileFormat->SetText(name);
		}
		else
		{
			this->txtFileFormat->SetText(CSTR("Unknown"));
		}
	}
}
