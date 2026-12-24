#include "Stdafx.h"
#include "Data/Sort/ArtificialQuickSort.h"
#include "IO/StmData/FileData.h"
#include "SSWR/AVIRead/AVIROCRForm.h"

void __stdcall SSWR::AVIRead::AVIROCRForm::OnFileHandler(AnyType userObj, Data::DataArray<NN<Text::String>> files)
{
	NN<SSWR::AVIRead::AVIROCRForm> me = userObj.GetNN<SSWR::AVIRead::AVIROCRForm>();
	NN<Parser::ParserList> parsers = me->core->GetParserList();
	UIntOS i = 0;
	UIntOS nFiles = files.GetCount();
	while (i < nFiles)
	{
		IO::StmData::FileData fd(files[i], false);
		NN<Media::ImageList> imgList;
		if (Optional<Media::ImageList>::ConvertFrom(parsers->ParseFileType(fd, IO::ParserType::ImageList)).SetTo(imgList))
		{
			imgList->ToStaticImage(0);
			NN<Media::StaticImage> img;
			if (Optional<Media::StaticImage>::ConvertFrom(imgList->GetImage2(0, 0)).SetTo(img))
			{
				me->currImg.Delete();
				me->currImg = img;
				imgList->RemoveImage(0, false);
				imgList.Delete();
				me->pbImg->SetImage(img, false);
				me->ocr.SetParsingImage(img);
				me->PerformOCR();
				break;
			}
			imgList.Delete();
		}
		i++;
	}
}

void __stdcall SSWR::AVIRead::AVIROCRForm::OnTextSelChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIROCRForm> me = userObj.GetNN<SSWR::AVIRead::AVIROCRForm>();
	NN<ResultInfo> res;
	if (me->lvText->GetSelectedItem().GetOpt<ResultInfo>().SetTo(res))
	{
		me->pbResult->SetImage(res->resImg);
	}
}

void __stdcall SSWR::AVIRead::AVIROCRForm::OnLangSelChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIROCRForm> me = userObj.GetNN<SSWR::AVIRead::AVIROCRForm>();
	NN<Text::String> lang;
	if (me->cboLang->GetSelectedItem().GetOpt<Text::String>().SetTo(lang))
	{
		me->ocr.ChangeLanguage(lang->ToCString());
		OnCharSetSelChg(me);
	}
}

void __stdcall SSWR::AVIRead::AVIROCRForm::OnCharSetSelChg(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIROCRForm> me = userObj.GetNN<SSWR::AVIRead::AVIROCRForm>();
	me->ocr.SetCharWhiteList(me->cboCharSet->GetSelectedItem().GetArrayOpt<const Char>());
	if (me->currImg.NotNull())
	{
		me->PerformOCR();
	}
}

void __stdcall SSWR::AVIRead::AVIROCRForm::OnOCRResult(AnyType userObj, NN<Text::String> txt, Double confidence, Math::RectArea<IntOS> boundary)
{
	NN<SSWR::AVIRead::AVIROCRForm> me = userObj.GetNN<SSWR::AVIRead::AVIROCRForm>();
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr;
	NN<Media::StaticImage> currImg;
	if (boundary.GetArea() >= 1000 && me->currImg.SetTo(currImg))
	{
		NN<ResultInfo> res = MemAllocNN(ResultInfo);
		res->result = txt->Clone();
		res->confidence = confidence;
		res->area = boundary;
		res->resImg = currImg->CreateSubImage(boundary);
		me->results.Add(res);
		UIntOS i = me->lvText->AddItem(res->result, res.Ptr());
		sptr = Text::StrIntOS(sbuff, boundary.GetArea());
		me->lvText->SetSubItem(i, 1, CSTRZP(sbuff, sptr));
		sptr = Text::StrDouble(sbuff, res->resImg->CalcColorRate());
		me->lvText->SetSubItem(i, 2, CSTRZP(sbuff, sptr));
		sptr = Text::StrDouble(sbuff, confidence);
		me->lvText->SetSubItem(i, 3, CSTRZP(sbuff, sptr));
	}
}

void SSWR::AVIRead::AVIROCRForm::ClearResults()
{
	NN<ResultInfo> res;
	Data::ArrayIterator<NN<ResultInfo>> it = this->results.Iterator();
	while (it.HasNext())
	{
		res = it.Next();
		res->result->Release();
		res->resImg.Delete();
		MemFreeNN(res);
	}
	this->results.Clear();
}

void SSWR::AVIRead::AVIROCRForm::PerformOCR()
{
	this->lvText->ClearItems();
	this->ClearResults();
	this->ocr.ParseAllInImage();

}

SSWR::AVIRead::AVIROCRForm::AVIROCRForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core) : UI::GUIForm(parent, 1024, 768, ui), ocr(Media::OCREngine::Language::English)
{
	this->SetFont(nullptr, 8.25, false);
	this->SetText(CSTR("OCR"));

	UIntOS i;
	UIntOS j;
	NN<Text::String> lang;
	this->core = core;
	this->currImg = nullptr;
	this->colorSess = this->core->GetColorManager()->CreateSess(this->GetHMonitor());
	this->ocr.HandleOCRResult(OnOCRResult, this);
	this->ocr.GetAvailableLanguages(this->langs);
	Data::Sort::ArtificialQuickSort::Sort<NN<Text::String>>(this->langs, this->langs);
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));

	this->pnlResult = ui->NewPanel(*this);
	this->pnlResult->SetRect(0, 0, 250, 100, false);
	this->pnlResult->SetDockType(UI::GUIControl::DockType::Right);
	this->cboLang = ui->NewComboBox(this->pnlResult, false);
	this->cboLang->SetRect(0, 0, 100, 23, false);
	this->cboLang->SetDockType(UI::GUIControl::DockType::Top);
	this->cboLang->HandleSelectionChange(OnLangSelChg, this);
	this->cboCharSet = ui->NewComboBox(this->pnlResult, false);
	this->cboCharSet->SetRect(0, 0, 100, 23, false);
	this->cboCharSet->SetDockType(UI::GUIControl::DockType::Top);
	this->cboCharSet->HandleSelectionChange(OnCharSetSelChg, this);
	this->cboCharSet->AddItem(CSTR("All chars"), 0);
	this->cboCharSet->AddItem(CSTR("License Chars"), (void*)"0123456789ABCDEFGHIJKLMNPQRSTUVWXYZ");
	this->cboCharSet->AddItem(CSTR("Alpha-numeric"), (void*)"0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz");
	this->cboCharSet->SetSelectedIndex(0);
	this->pbResult = ui->NewPictureBoxSimple(this->pnlResult, this->core->GetDrawEngine(), false);
	this->pbResult->SetRect(0, 0, 100, 80, false);
	this->pbResult->SetDockType(UI::GUIControl::DockType::Top);
	this->lvText = ui->NewListView(this->pnlResult, UI::ListViewStyle::Table, 4);
	this->lvText->SetRect(0, 0, 250, 100, false);
	this->lvText->SetDockType(UI::GUIControl::DockType::Fill);
	this->lvText->AddColumn(CSTR("Result"), 100);
	this->lvText->AddColumn(CSTR("Area"), 50);
	this->lvText->AddColumn(CSTR("Color Rate"), 50);
	this->lvText->AddColumn(CSTR("Confidence"), 50);
	this->lvText->HandleSelChg(OnTextSelChg, this);
	this->hspText = ui->NewHSplitter(*this, 3, true);
	this->pbImg = ui->NewPictureBoxDD(*this, this->colorSess, true, false);
	this->pbImg->SetDockType(UI::GUIControl::DockType::Fill);

	UIntOS k = 0;
	i = 0;
	j = this->langs.GetCount();
	while (i < j)
	{
		lang = this->langs.GetItemNoCheck(i);
		this->cboLang->AddItem(lang, lang);
		if (lang->Equals(CSTR("eng")))
		{
			k = i;
		}
		i++;
	}
	if (j > 0)
	{
		this->cboLang->SetSelectedIndex(k);
	}

	this->HandleDropFiles(OnFileHandler, this);
}

SSWR::AVIRead::AVIROCRForm::~AVIROCRForm()
{
	this->ClearResults();
	this->currImg.Delete();
	this->core->GetDrawEngine()->EndColorSess(this->colorSess);
	this->core->GetColorManager()->DeleteSess(this->colorSess);
	this->langs.FreeAll();
}

void SSWR::AVIRead::AVIROCRForm::OnMonitorChanged()
{
	this->pbImg->ChangeMonitor(this->GetHMonitor());
	this->colorSess->ChangeMonitor(this->GetHMonitor());
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
