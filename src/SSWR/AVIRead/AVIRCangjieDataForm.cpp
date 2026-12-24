#include "Stdafx.h"
#include "Data/ByteBuffer.h"
#include "IO/FileStream.h"
#include "SSWR/AVIRead/AVIRCangjieDataForm.h"
#include "Text/MyString.h"
#include "Text/MyStringW.h"
#include "Text/RIMEDictImporter.h"
#include "Text/Unicode.h"
#include "UI/GUICustomDraw.h"
#include "UI/GUIFileDialog.h"
#include "UI/GUIFontDialog.h"
#include "UI/Clipboard.h"

enum
{
	MNU_PREV_PAGE = 100,
	MNU_NEXT_PAGE
};

namespace SSWR
{
	namespace AVIRead
	{
		class AVIRCangjieGrid : public UI::GUICustomDraw
		{
		private:
			NN<AVIRCangjieDataForm> form;
			NN<Text::CangjieData> data;
			NN<Text::String> fontName;
			UInt32 selectedChar;

		public:
			AVIRCangjieGrid(NN<UI::GUICore> ui, NN<AVIRCangjieDataForm> form, NN<Media::DrawEngine> eng, NN<Text::CangjieData> data) : UI::GUICustomDraw(ui, form, eng, nullptr), form(form), data(data), selectedChar(0)
			{
#if defined(WIN32) || defined(_WIN64) || defined(_WIN32)
				this->fontName = Text::String::New(UTF8STRC("Microsoft JhengHei"));
#elif defined(__APPLE__)
				this->fontName = Text::String::New(UTF8STRC("PingFang TC"));
#else
				this->fontName = Text::String::New(UTF8STRC("Noto Sans CJK TC"));
#endif
			}

			virtual ~AVIRCangjieGrid()
			{
				this->fontName->Release();
			}

			NN<Text::String> GetDisplayFont() const
			{
				return this->fontName;
			}

			void SetDisplayFont(NN<Text::String> fontName)
			{
				NN<Text::String> newName = fontName->Clone();
				this->fontName->Release();
				this->fontName = newName;
				this->Redraw();
			}

			void SetSelectedChar(UInt32 charCode)
			{
				this->selectedChar = charCode;
				this->Redraw();
			}

			virtual UI::EventState OnMouseDown(Math::Coord2D<IntOS> pos, MouseButton btn)
			{
				Math::Size2D<UIntOS> size = this->GetSizeP();
				if (btn == MouseButton::Left && pos.x >= 0 && pos.y >= 0 && (UIntOS)pos.x < size.x && (UIntOS)pos.y < size.y && size.x && size.y)
				{
					this->Focus();
					UInt32 col = (UInt32)((UIntOS)pos.x * 16 / size.x);
					UInt32 row = (UInt32)((UIntOS)pos.y * 16 / size.y);
					UInt32 charCode = (this->selectedChar & 0xFFFF00) + row * 16 + col;
					if (charCode != this->selectedChar)
						this->form->SelectChar(charCode);
				}
				return UI::EventState::ContinueEvent;
			}

			virtual void OnMouseDblClick(Math::Coord2D<IntOS> pos, MouseButton btn)
			{
				Math::Size2D<UIntOS> size = this->GetSizeP();
				if (btn == MouseButton::Left && pos.x >= 0 && pos.y >= 0 && (UIntOS)pos.x < size.x && (UIntOS)pos.y < size.y && size.x && size.y)
				{
					UInt32 col = (UInt32)((UIntOS)pos.x * 16 / size.x);
					UInt32 row = (UInt32)((UIntOS)pos.y * 16 / size.y);
					UInt32 charCode = (this->selectedChar & 0xFFFF00) + row * 16 + col;
					this->form->SelectChar(charCode);
					if (charCode >= 0x20 && charCode <= 0x10ffff && !(charCode >= 0x7f && charCode <= 0x9f) && !(charCode >= 0xd800 && charCode <= 0xdfff))
					{
						UTF8Char buff[32];
						UnsafeArray<UTF8Char> end = Text::StrWriteChar(buff, (UTF32Char)charCode);
						*end = 0;
						UI::Clipboard::SetString(this->form->GetHandle(), CSTRZP(buff, end));
					}
				}
			}

			virtual UI::EventState OnKeyDown(UI::GUIControl::GUIKey key)
			{
				if (key == UI::GUIControl::GK_LEFT)
				{
					if (this->selectedChar > 0)
						this->form->SelectChar(this->selectedChar - 1);
				}
				else if (key == UI::GUIControl::GK_RIGHT)
				{
					if (this->selectedChar < 0x10ffff)
						this->form->SelectChar(this->selectedChar + 1);
				}
				else if (key == UI::GUIControl::GK_UP)
				{
					if (this->selectedChar >= 16)
						this->form->SelectChar(this->selectedChar - 16);
				}
				else if (key == UI::GUIControl::GK_DOWN)
				{
					if (this->selectedChar <= 0x10ffef)
						this->form->SelectChar(this->selectedChar + 16);
				}
				else
				{
					return UI::EventState::ContinueEvent;
				}
				return UI::EventState::StopEvent;
			}

			virtual void OnDraw(NN<Media::DrawImage> img)
			{
				Math::Size2D<UIntOS> size = this->GetSizeP();
				Double w = UIntOS2Double(size.x) / 16.0;
				Double h = UIntOS2Double(size.y) / 16.0;
				if (w < 1 || h < 1)
					return;
				Double charSize = w * 0.7 < h * 0.55 ? w * 0.7 : h * 0.55;
				Double codeSize = w * 0.18 < h * 0.2 ? w * 0.18 : h * 0.2;
				NN<Media::DrawPen> border = img->NewPenARGB(0xff808080, 1, nullptr, 0);
				NN<Media::DrawBrush> white = img->NewBrushARGB(0xffffffff);
				NN<Media::DrawBrush> selected = img->NewBrushARGB(0xffcce5ff);
				NN<Media::DrawBrush> black = img->NewBrushARGB(0xff000000);
				NN<Media::DrawFont> charFont = img->NewFontPx(this->fontName->ToCString(), charSize, Media::DrawEngine::DFS_NORMAL, 950);
				NN<Media::DrawFont> codeFont = img->NewFontPx(this->fontName->ToCString(), codeSize, Media::DrawEngine::DFS_NORMAL, 950);
				UInt32 base = this->selectedChar & 0xFFFF00;
				UInt32 i = 0;
				while (i < 256)
				{
					UInt32 codepoint = base + i;
					Double x = (i % 16) * w;
					Double y = (i / 16) * h;
					img->DrawRect(Math::Coord2DDbl(x, y), Math::Size2DDbl(w, h), border, codepoint == this->selectedChar ? selected : white);
					UTF8Char buff[32];
					UnsafeArray<UTF8Char> end;
					if (codepoint >= 0x20 && !(codepoint >= 0x7f && codepoint <= 0x9f) && !(codepoint >= 0xd800 && codepoint <= 0xdfff))
					{
						end = Text::StrWriteChar(buff, (UTF32Char)codepoint);
						*end = 0;
						Math::Size2DDbl textSize = img->GetTextSize(charFont, CSTRZP(buff, end));
						img->DrawString(Math::Coord2DDbl(x + (w - textSize.x) * 0.5, y + (h * 0.75 - textSize.y) * 0.5), CSTRZP(buff, end), charFont, black);
					}
					UInt8 code[5] = {0, 0, 0, 0, 0};
					if (this->data->GetChar(codepoint, code) && code[0])
					{
						end = Text::CangjieData::DisplayCangjie(buff, code);
						Math::Size2DDbl textSize = img->GetTextSize(codeFont, CSTRZP(buff, end));
						img->DrawString(Math::Coord2DDbl(x + (w - textSize.x) * 0.5, y + h - textSize.y - 1), CSTRZP(buff, end), codeFont, black);
					}
					i++;
				}
				img->DelFont(codeFont);
				img->DelFont(charFont);
				img->DelBrush(black);
				img->DelBrush(selected);
				img->DelBrush(white);
				img->DelPen(border);
			}
		};
	}
}

void __stdcall SSWR::AVIRead::AVIRCangjieDataForm::OnPrevClicked(AnyType userObj)
{
	NN<AVIRCangjieDataForm> me = userObj.GetNN<AVIRCangjieDataForm>();
	if (me->selectedChar >= 0x100)
		me->SelectChar(me->selectedChar - 0x100);
}

void __stdcall SSWR::AVIRead::AVIRCangjieDataForm::OnNextClicked(AnyType userObj)
{
	NN<AVIRCangjieDataForm> me = userObj.GetNN<AVIRCangjieDataForm>();
	if (me->selectedChar < 0x10ff00)
		me->SelectChar(me->selectedChar + 0x100);
}

void __stdcall SSWR::AVIRead::AVIRCangjieDataForm::OnGotoClicked(AnyType userObj)
{
	NN<AVIRCangjieDataForm> me = userObj.GetNN<AVIRCangjieDataForm>();
	Text::StringBuilderUTF8 sb;
	UInt32 code;
	me->txtGoto->GetText(sb);
	if (sb.leng == 0 || sb.leng > 6 || !sb.Hex2UInt32(code) || code > 0x10ffff)
	{
		me->ui->ShowMsgOK(CSTR("Enter a hexadecimal code point from 0 to 10FFFF."), CSTR("Cangjie Data"), me);
		return;
	}
	me->SelectChar(code);
}

void __stdcall SSWR::AVIRead::AVIRCangjieDataForm::OnApplyClicked(AnyType userObj)
{
	NN<AVIRCangjieDataForm> me = userObj.GetNN<AVIRCangjieDataForm>();
	Text::StringBuilderUTF8 sb;
	me->txtCode->GetText(sb);
	UInt8 code[5] = {0, 0, 0, 0, 0};
	if (sb.leng > 5)
	{
		me->ui->ShowMsgOK(CSTR("Enter at most five letters A-Z."), CSTR("Cangjie Data"), me);
		return;
	}
	UIntOS i = 0;
	while (i < sb.leng)
	{
		UTF8Char c = sb.v[i];
		if (c >= 'a' && c <= 'z')
			c = (UTF8Char)(c - 'a' + 'A');
		if (c < 'A' || c > 'Z')
		{
			me->ui->ShowMsgOK(CSTR("Enter at most five letters A-Z."), CSTR("Cangjie Data"), me);
			return;
		}
		code[i++] = c;
	}
	UInt8 oldCode[5] = {0, 0, 0, 0, 0};
	me->data->GetChar(me->selectedChar, oldCode);
	i = 0;
	while (i < 5 && code[i] == oldCode[i])
		i++;
	if (i < 5)
	{
		if (!me->data->SetChar(me->selectedChar, code))
		{
			me->ui->ShowMsgOK(CSTR("Could not update the Cangjie code."), CSTR("Cangjie Data"), me);
			return;
		}
		me->modified = true;
	}
	me->SelectChar(me->selectedChar);
}

void __stdcall SSWR::AVIRead::AVIRCangjieDataForm::OnFontClicked(AnyType userObj)
{
	NN<AVIRCangjieDataForm> me = userObj.GetNN<AVIRCangjieDataForm>();
	NN<UI::GUIFontDialog> dlg = me->ui->NewFontDialog(me->grid->GetDisplayFont(), 12, false, false);
	NN<Text::String> fontName;
	if (dlg->ShowDialog(me->GetHandle()) && dlg->GetFontName().SetTo(fontName))
		me->grid->SetDisplayFont(fontName);
	dlg.Delete();
}

void __stdcall SSWR::AVIRead::AVIRCangjieDataForm::OnImportRIMEClicked(AnyType userObj)
{
	NN<AVIRCangjieDataForm> me = userObj.GetNN<AVIRCangjieDataForm>();
	NN<UI::GUIFileDialog> dlg = me->ui->NewFileDialog(L"SSWR", L"AVIRead", L"CangjieImportRIME", false);
	dlg->AddFilter(CSTR("*.yaml"), CSTR("RIME dictionary (*.yaml)"));
	dlg->AddFilter(CSTR("*.*"), CSTR("All files"));
	dlg->SetAllowMultiSel(false);
	if (dlg->ShowDialog(me->GetHandle()))
	{
		me->ImportRIME(dlg->GetFileName()->ToCString());
	}
	dlg.Delete();
}

void __stdcall SSWR::AVIRead::AVIRCangjieDataForm::OnExportClicked(AnyType userObj)
{
	NN<AVIRCangjieDataForm> me = userObj.GetNN<AVIRCangjieDataForm>();
	if (me->HasPendingEdit() && !me->ui->ShowMsgYesNo(CSTR("The current code has not been applied and will not be exported. Continue?"), CSTR("Cangjie Data"), me))
		return;
	if (me->data->GetUsedCharCount() == 0)
	{
		me->ui->ShowMsgOK(CSTR("There are no Cangjie codes to export. Apply or import a code first."), CSTR("Cangjie Data"), me);
		return;
	}
	me->core->SaveData(me, me->data, L"CangjieExport");
}

Bool __stdcall SSWR::AVIRead::AVIRCangjieDataForm::OnClosing(AnyType userObj, UI::GUIForm::CloseReason reason)
{
	NN<AVIRCangjieDataForm> me = userObj.GetNN<AVIRCangjieDataForm>();
	return (me->modified || me->HasPendingEdit()) && !me->ui->ShowMsgYesNo(CSTR("Changes may not have been exported, or the current edit may not be applied. Close anyway?"), CSTR("Cangjie Data"), me);
}

void __stdcall SSWR::AVIRead::AVIRCangjieDataForm::FileHandler(AnyType userObj, Data::DataArray<NN<Text::String>> files)
{
	NN<AVIRCangjieDataForm> me = userObj.GetNN<AVIRCangjieDataForm>();
	UIntOS i = 0;
	while (i < files.GetCount())
	{
		NN<Text::String> file = files[i];
		if (file->EndsWith(CSTR(".dict.yaml")))
		{
			me->ImportRIME(file->ToCString());
		}
		else
		{
			me->ui->ShowMsgOK(CSTR("Unsupported file type."), CSTR("Cangjie Data"), me);
		}
		i++;
	}
}

void SSWR::AVIRead::AVIRCangjieDataForm::ImportRIME(Text::CStringNN fileName)
{
	if (this->HasPendingEdit() && !this->ui->ShowMsgYesNo(CSTR("Discard the code that has not been applied before importing?"), CSTR("Cangjie Data"), this))
	{
		return;
	}
	IO::FileStream fs(fileName, IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Sequential);
	UInt64 fileSize = fs.GetLength();
	if (fs.IsError() || fileSize == 0 || (UInt64)(UIntOS)fileSize != fileSize)
	{
		this->ui->ShowMsgOK(CSTR("Could not read the RIME dictionary."), CSTR("Cangjie Data"), this);
	}
	else
	{
		Data::ByteBuffer buff((UIntOS)fileSize);
		UIntOS readSize = 0;
		while (readSize < buff.GetSize())
		{
			UIntOS n = fs.Read(buff.SubArray(readSize));
			if (n == 0) break;
			readSize += n;
		}
		if (readSize != buff.GetSize() || fs.IsError())
		{
			this->ui->ShowMsgOK(CSTR("Could not read the complete RIME dictionary."), CSTR("Cangjie Data"), this);
		}
		else
		{
			UIntOS imported;
			UIntOS skipped;
			if (!Text::RIMEDictImporter::MergeCangjie(this->data, buff.AsByteArray(), imported, skipped))
			{
				this->ui->ShowMsgOK(CSTR("Invalid or unsupported RIME dictionary, or no usable entries found."), CSTR("Cangjie Data"), this);
			}
			else
			{
				this->modified = true;
				this->SelectChar(this->selectedChar);
				Text::StringBuilderUTF8 sb;
				sb.Append(CSTR("Imported "))->AppendUIntOS(imported)->Append(CSTR(" entries. Skipped "))->AppendUIntOS(skipped)->Append(CSTR(" unsupported entries."));
				this->ui->ShowMsgOK(sb.ToCString(), CSTR("Cangjie Data"), this);
			}
		}
	}
}

SSWR::AVIRead::AVIRCangjieDataForm::AVIRCangjieDataForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core, NN<Text::CangjieData> data) : UI::GUIForm(parent, 1024, 768, ui)
{
	this->core = core;
	this->data = data;
	this->selectedChar = 0;
	this->modified = false;
	this->SetFont(nullptr, 8.25, false);
	this->SetDPI(core->GetMonitorHDPI(this->GetHMonitor()), core->GetMonitorDDPI(this->GetHMonitor()));
	Text::StringBuilderUTF8 title;
	title.Append(CSTR("Cangjie Data - "))->Append(data->GetSourceNameObj());
	this->SetText(title.ToCString());

	NN<UI::GUIMainMenu> menu;
	NEW_CLASSNN(menu, UI::GUIMainMenu());
	NN<UI::GUIMenu> navigate = menu->AddSubMenu(CSTR("&Navigate"));
	navigate->AddItem(CSTR("&Previous page"), MNU_PREV_PAGE, UI::GUIMenu::KM_NONE, UI::GUIControl::GK_PAGEUP);
	navigate->AddItem(CSTR("&Next page"), MNU_NEXT_PAGE, UI::GUIMenu::KM_NONE, UI::GUIControl::GK_PAGEDOWN);
	this->SetMenu(menu);

	this->pnlRight = ui->NewPanel(*this);
	this->pnlRight->SetRect(0, 0, 260, 100, false);
	this->pnlRight->SetDockType(UI::GUIControl::DockType::Right);
	this->lblRange = ui->NewLabel(this->pnlRight, CSTR(""));
	this->lblRange->SetRect(8, 8, 240, 23, false);
	NN<UI::GUIButton> btn = ui->NewButton(this->pnlRight, CSTR("Previous page"));
	btn->SetRect(8, 36, 112, 23, false);
	btn->HandleButtonClick(OnPrevClicked, this);
	btn = ui->NewButton(this->pnlRight, CSTR("Next page"));
	btn->SetRect(128, 36, 112, 23, false);
	btn->HandleButtonClick(OnNextClicked, this);
	NN<UI::GUILabel> lbl = ui->NewLabel(this->pnlRight, CSTR("Go to Unicode (hex)"));
	lbl->SetRect(8, 72, 240, 23, false);
	this->txtGoto = ui->NewTextBox(this->pnlRight, CSTR(""));
	this->txtGoto->SetRect(8, 96, 150, 23, false);
	btn = ui->NewButton(this->pnlRight, CSTR("Go"));
	btn->SetRect(166, 96, 74, 23, false);
	btn->HandleButtonClick(OnGotoClicked, this);
	this->lblSelected = ui->NewLabel(this->pnlRight, CSTR(""));
	this->lblSelected->SetRect(8, 136, 240, 23, false);
	lbl = ui->NewLabel(this->pnlRight, CSTR("Unicode block"));
	lbl->SetRect(8, 164, 240, 23, false);
	this->txtBlock = ui->NewTextBox(this->pnlRight, CSTR(""), true);
	this->txtBlock->SetRect(8, 188, 232, 44, false);
	this->txtBlock->SetReadOnly(true);
	this->txtBlock->SetWordWrap(true);
	lbl = ui->NewLabel(this->pnlRight, CSTR("Cangjie code (A-Z, up to 5)"));
	lbl->SetRect(8, 240, 240, 23, false);
	this->txtCode = ui->NewTextBox(this->pnlRight, CSTR(""));
	this->txtCode->SetRect(8, 264, 150, 23, false);
	btn = ui->NewButton(this->pnlRight, CSTR("Apply"));
	btn->SetRect(166, 264, 74, 23, false);
	btn->HandleButtonClick(OnApplyClicked, this);
	lbl = ui->NewLabel(this->pnlRight, CSTR("Apply before changing selection."));
	lbl->SetRect(8, 296, 240, 23, false);
	btn = ui->NewButton(this->pnlRight, CSTR("Export..."));
	btn->SetRect(8, 336, 150, 23, false);
	btn->HandleButtonClick(OnExportClicked, this);
	btn = ui->NewButton(this->pnlRight, CSTR("Choose CJK font..."));
	btn->SetRect(8, 368, 150, 23, false);
	btn->HandleButtonClick(OnFontClicked, this);
	lbl = ui->NewLabel(this->pnlRight, CSTR("Click the grid to use arrow keys."));
	lbl->SetRect(8, 400, 240, 23, false);
	btn = ui->NewButton(this->pnlRight, CSTR("Import RIME..."));
	btn->SetRect(8, 436, 150, 23, false);
	btn->HandleButtonClick(OnImportRIMEClicked, this);

	NEW_CLASSNN(this->grid, AVIRCangjieGrid(ui, *this, core->GetDrawEngine(), data));
	this->grid->SetDockType(UI::GUIControl::DockType::Fill);
	this->SelectChar(0);
	this->SetClosingHandler(OnClosing, this);
	this->SetFormState(UI::GUIForm::FS_MAXIMIZED);
	this->grid->Focus();

	this->HandleDropFiles(FileHandler, this);
}

SSWR::AVIRead::AVIRCangjieDataForm::~AVIRCangjieDataForm()
{
	this->data.Delete();
}

Bool SSWR::AVIRead::AVIRCangjieDataForm::HasPendingEdit()
{
	UInt8 code[6] = {0, 0, 0, 0, 0, 0};
	this->data->GetChar(this->selectedChar, code);
	Text::StringBuilderUTF8 sb;
	this->txtCode->GetText(sb);
	UIntOS len = Text::StrCharCnt(code);
	if (sb.leng != len)
		return true;
	UIntOS i = 0;
	while (i < len)
	{
		if (sb.v[i] != code[i])
			return true;
		i++;
	}
	return false;
}

void SSWR::AVIRead::AVIRCangjieDataForm::SelectChar(UInt32 charCode)
{
	if (charCode != this->selectedChar && this->HasPendingEdit() && !this->ui->ShowMsgYesNo(CSTR("Discard the code that has not been applied?"), CSTR("Cangjie Data"), *this))
		return;
	this->selectedChar = charCode;
	Text::StringBuilderUTF8 sb;
	sb.Append(CSTR("Page: U+"))->AppendHex24(charCode & 0xffff00)->Append(CSTR(" - U+"))->AppendHex24((charCode & 0xffff00) + 255);
	this->lblRange->SetText(sb.ToCString());
	sb.ClearStr();
	sb.Append(CSTR("Selected: U+"))->AppendHex24(charCode);
	this->lblSelected->SetText(sb.ToCString());
	NN<Text::Unicode::Block> block;
	if (Text::Unicode::GetBlock(charCode).SetTo(block))
		this->txtBlock->SetText(Text::CStringNN(block->name, block->nameLen));
	else
		this->txtBlock->SetText(CSTR("No Unicode block"));
	sb.ClearStr();
	sb.AppendHex24(charCode);
	this->txtGoto->SetText(sb.ToCString());
	UInt8 code[6] = {0, 0, 0, 0, 0, 0};
	this->data->GetChar(charCode, code);
	this->txtCode->SetText(Text::CStringNN(code, Text::StrCharCnt(code)));
	this->grid->SetSelectedChar(charCode);
}

void SSWR::AVIRead::AVIRCangjieDataForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}

void SSWR::AVIRead::AVIRCangjieDataForm::EventMenuClicked(UInt16 cmdId)
{
	switch (cmdId)
	{
	case MNU_PREV_PAGE:
		OnPrevClicked(this);
		break;
	case MNU_NEXT_PAGE:
		OnNextClicked(this);
		break;
	}
}
