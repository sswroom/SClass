#include "Stdafx.h"
#include "DB/CSVFile.h"
#include "IO/FileStream.h"
#include "IO/Path.h"
#include "IO/StmData/FileData.h"
#include "Math/CSys/CoordinateSystemManager.h"
#include "Math/CSys/ProjectedCoordinateSystem.h"
#include "Media/ImageList.h"
#include "SSWR/AVIRead/AVIRCoordConvForm.h"
#include "Text/MyString.h"
#include "Text/MyStringFloat.h"
#include "Text/StringBuilderUTF8.h"
#include "Text/UTF8Writer.h"
#include "UI/Clipboard.h"
#include "UI/GUIFileDialog.h"

void __stdcall SSWR::AVIRead::AVIRCoordConvForm::OnSrcRadChanged(AnyType userObj, Bool newValue)
{
	NN<SSWR::AVIRead::AVIRCoordConvForm> me = userObj.GetNN<SSWR::AVIRead::AVIRCoordConvForm>();
	if (me->inited)
	{
		me->ClearItems(true);
		if (newValue)
		{
			me->FillCoordGeo(me->cboSrc);
		}
		else
		{
			me->FillCoordProj(me->cboSrc);
		}
	}
}

void __stdcall SSWR::AVIRead::AVIRCoordConvForm::OnSrcCboChanged(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRCoordConvForm> me = userObj.GetNN<SSWR::AVIRead::AVIRCoordConvForm>();
	me->ClearItems(true);
}

void __stdcall SSWR::AVIRead::AVIRCoordConvForm::OnDestRadChanged(AnyType userObj, Bool newValue)
{
	NN<SSWR::AVIRead::AVIRCoordConvForm> me = userObj.GetNN<SSWR::AVIRead::AVIRCoordConvForm>();
	if (me->inited)
	{
		if (newValue)
		{
			me->FillCoordGeo(me->cboDest);
		}
		else
		{
			me->FillCoordProj(me->cboDest);
		}
	}
}

void __stdcall SSWR::AVIRead::AVIRCoordConvForm::OnDestCboChanged(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRCoordConvForm> me = userObj.GetNN<SSWR::AVIRead::AVIRCoordConvForm>();
	me->UpdateList();
}

void __stdcall SSWR::AVIRead::AVIRCoordConvForm::OnAddClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRCoordConvForm> me = userObj.GetNN<SSWR::AVIRead::AVIRCoordConvForm>();
	Text::StringBuilderUTF8 sb;
	Double x;
	Double y;
	Double z;
	me->txtEasting->GetText(sb);
	if (!Text::StrToDouble(sb.ToString(), x))
		return;
	sb.ClearStr();
	me->txtNorthing->GetText(sb);
	if (!Text::StrToDouble(sb.ToString(), y))
		return;
	sb.ClearStr();
	me->txtHeight->GetText(sb);
	if (!Text::StrToDouble(sb.ToString(), z))
		return;
	sb.ClearStr();
	me->txtName->GetText(sb);
	if (sb.GetLength() <= 0)
		return;
	me->nameList.Add(Text::String::New(sb.ToCString()));
	me->xList.Add(x);
	me->yList.Add(y);
	me->zList.Add(z);
	me->UpdateList();
}

void __stdcall SSWR::AVIRead::AVIRCoordConvForm::OnClearClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRCoordConvForm> me = userObj.GetNN<SSWR::AVIRead::AVIRCoordConvForm>();
	me->ClearItems(true);
}

void __stdcall SSWR::AVIRead::AVIRCoordConvForm::OnCopyAllClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRCoordConvForm> me = userObj.GetNN<SSWR::AVIRead::AVIRCoordConvForm>();
	UIntOS i = 0;
	UIntOS j = me->lvCoord->GetCount();
	if (j == 0)
	{
		me->txtStatus->SetText(CSTR("No items found"));
	}
	Text::StringBuilderUTF8 sb;
	while (i < j)
	{
		if (i > 0)
		{
			sb.AppendC(UTF8STRC("\r\n"));
		}
		me->lvCoord->GetSubItem(i, 0, sb);
		sb.AppendUTF8Char('\t');
		me->lvCoord->GetSubItem(i, 1, sb);
		sb.AppendUTF8Char('\t');
		me->lvCoord->GetSubItem(i, 2, sb);
		sb.AppendUTF8Char('\t');
		me->lvCoord->GetSubItem(i, 3, sb);
		sb.AppendUTF8Char('\t');
		me->lvCoord->GetSubItem(i, 4, sb);
		sb.AppendUTF8Char('\t');
		me->lvCoord->GetSubItem(i, 5, sb);
		sb.AppendUTF8Char('\t');
		me->lvCoord->GetSubItem(i, 6, sb);
		i++;
	}
	if (UI::Clipboard::SetString(me->GetHandle(), sb.ToCString()))
	{
		me->txtStatus->SetText(CSTR("All items copied"));
	}
	else
	{
		me->txtStatus->SetText(CSTR("Error in copying items"));
	}
}

void __stdcall SSWR::AVIRead::AVIRCoordConvForm::OnConvFileClicked(AnyType userObj)
{
	NN<SSWR::AVIRead::AVIRCoordConvForm> me = userObj.GetNN<SSWR::AVIRead::AVIRCoordConvForm>();
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> strBuff;
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UTF8Char> sptr2;
	NN<Parser::ParserList> parsers = me->core->GetParserList();
	Optional<Math::CSys::CoordinateSystem> srcCoord;
	Optional<Math::CSys::CoordinateSystem> destCoord;
	NN<Math::CSys::CoordinateSystem> srcCsys;
	NN<Math::CSys::CoordinateSystem> destCsys;
	UIntOS i;

	i = me->cboSrc->GetSelectedIndex();
	if (i == INVALID_INDEX)
	{
		me->ui->ShowMsgOK(CSTR("Please select source coordinate system"), CSTR("Error"), me);
		return;
	}

	i = me->cboDest->GetSelectedIndex();
	if (i == INVALID_INDEX)
	{
		me->ui->ShowMsgOK(CSTR("Please select dest coordinate system"), CSTR("Error"), me);
		return;
	}

	UIntOS xCol = (UIntOS)-1;
	UIntOS yCol = (UIntOS)-1;
	UIntOS colCnt;
	Optional<DB::ReadingDB> db = nullptr;
	NN<DB::ReadingDB> nndb;
	NN<UI::GUIFileDialog> dlg = me->ui->NewFileDialog(L"SSWR", L"AVIRead", L"CoordConvFile", false);
	parsers->PrepareSelector(dlg, IO::ParserType::ReadingDB);
	if (!dlg->ShowDialog(me->GetHandle()))
	{
		return;
	}
	if (dlg->GetFileName()->EndsWithICase(UTF8STRC(".CSV")))
	{
		NN<DB::CSVFile> csv;
		NEW_CLASSNN(csv, DB::CSVFile(dlg->GetFileName(), 0));
		db = csv;
	}
	if (!db.SetTo(nndb))
	{
		IO::StmData::FileData fd(dlg->GetFileName(), false);
		db = Optional<DB::ReadingDB>::ConvertFrom(parsers->ParseFileType(fd, IO::ParserType::ReadingDB));
		if (!db.SetTo(nndb))
		{
			me->ui->ShowMsgOK(CSTR("File is not a database file"), CSTR("Error"), me);
			dlg.Delete();
			return;
		}
	}
	NN<DB::DBReader> reader;
	if (!nndb->QueryTableData(nullptr, CSTR(""), nullptr, 0, 0, nullptr, nullptr).SetTo(reader))
	{
		me->ui->ShowMsgOK(CSTR("Unsupported database format"), CSTR("Error"), me);
		nndb.Delete();
		dlg.Delete();
		return;
	}
	i = reader->ColCount();
	colCnt = i;
	while (i-- > 0)
	{
		if (reader->GetName(i, sbuff).SetTo(sptr))
		{
			if (Text::StrEqualsICaseC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("MAPX")))
			{
				xCol = i;
			}
			else if (Text::StrEqualsICaseC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("MAPY")))
			{
				yCol = i;
			}
		}
	}
	nndb->CloseReader(reader);
	if (xCol == (UIntOS)-1 || yCol == (UIntOS)-1)
	{
		nndb.Delete();
		me->ui->ShowMsgOK(CSTR("XY Database column not found"), CSTR("Error"), me);
		dlg.Delete();
		return;
	}
	dlg.Delete();

	dlg = me->ui->NewFileDialog(L"SSWR", L"AVIRead", L"CoordConvSave", true);
	dlg->AddFilter(CSTR("*.csv"), CSTR("CSV File"));
	if (!dlg->ShowDialog(me->GetHandle()))
	{
		nndb.Delete();
		dlg.Delete();
		return;
	}
	IO::FileStream fs(dlg->GetFileName(), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
	if (fs.IsError())
	{
		nndb.Delete();
		me->ui->ShowMsgOK(CSTR("Error in creating output file"), CSTR("Error"), me);
		dlg.Delete();
		return;
	}
	dlg.Delete();
	Text::StringBuilderUTF8 sb;
	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> sarr;
	sarr = MemAllocArr(UnsafeArrayOpt<const UTF8Char>, colCnt + 2);
	i = 0;
	if (!nndb->QueryTableData(nullptr, CSTR(""), nullptr, 0, 0, nullptr, nullptr).SetTo(reader))
	{
		MemFreeArr(sarr);
		nndb.Delete();
		me->ui->ShowMsgOK(CSTR("Error in reading source file"), CSTR("Error"), me);
		return;
	}

	if (me->radSrcGeo->IsSelected())
	{
		Math::CSys::CoordinateSystemManager::GeoCoordSysType gcst = (Math::CSys::CoordinateSystemManager::GeoCoordSysType)me->cboSrc->GetItem(i).GetIntOS();
		srcCoord = Math::CSys::CoordinateSystemManager::CreateGeogCoordinateSystemDefName(gcst);
	}
	else
	{
		Math::CSys::CoordinateSystemManager::ProjCoordSysType pcst = (Math::CSys::CoordinateSystemManager::ProjCoordSysType)me->cboSrc->GetItem(i).GetIntOS();
		srcCoord = Math::CSys::CoordinateSystemManager::CreateProjCoordinateSystemDefName(pcst);
	}

	if (me->radDestGeo->IsSelected())
	{
		Math::CSys::CoordinateSystemManager::GeoCoordSysType gcst = (Math::CSys::CoordinateSystemManager::GeoCoordSysType)me->cboDest->GetItem(i).GetIntOS();
		destCoord = Math::CSys::CoordinateSystemManager::CreateGeogCoordinateSystemDefName(gcst);
	}
	else
	{
		Math::CSys::CoordinateSystemManager::ProjCoordSysType pcst = (Math::CSys::CoordinateSystemManager::ProjCoordSysType)me->cboDest->GetItem(i).GetIntOS();
		destCoord = Math::CSys::CoordinateSystemManager::CreateProjCoordinateSystemDefName(pcst);
	}

	strBuff = MemAlloc(UTF8Char, 16384);
	Text::UTF8Writer writer(fs);
	sptr = strBuff;
	i = 0;
	while (i < colCnt)
	{
		sarr[i] = UnsafeArray<const UTF8Char>(sptr);
		if (reader->GetName(i, sptr).SetTo(sptr2))
		{
			sptr = sptr2 + 1;
		}
		else
		{
			sarr[i] = (const UTF8Char*)"";
		}
		i++;
	}
	sarr[colCnt] = (const UTF8Char*)"OutX";
	sarr[colCnt + 1] = (const UTF8Char*)"OutY";
	sb.ClearStr();
	sb.AppendCSV(sarr, colCnt + 2);
	writer.WriteLine(sb.ToCString());

	Double inX;
	Double inY;
	Math::Coord2DDbl outPos;
	while (reader->ReadNext())
	{
		sptr = strBuff;
		i = 0;
		while (i < colCnt)
		{
			sarr[i] = UnsafeArray<const UTF8Char>(sptr);
			if (reader->GetStr(i, sptr, 16384 - (UIntOS)(sptr - strBuff)).SetTo(sptr2))
			{
				sptr = sptr2 + 1;
			}
			else
			{
				sarr[i] = (const UTF8Char*)"";
			}
			i++;
		}

		if (srcCoord.SetTo(srcCsys) && destCoord.SetTo(destCsys) && Text::StrToDouble(sarr[xCol].Ptr(), inX) && Text::StrToDouble(sarr[yCol].Ptr(), inY))
		{
			outPos = Math::CSys::CoordinateSystem::Convert(srcCsys, destCsys, Math::Coord2DDbl(inX, inY));
			sarr[colCnt] = UnsafeArray<const UTF8Char>(sptr);
			sptr = Text::StrDouble(sptr, outPos.x) + 1;
			sarr[colCnt + 1] = UnsafeArray<const UTF8Char>(sptr);
			sptr = Text::StrDouble(sptr, outPos.y) + 1;
		}
		else
		{
			sarr[colCnt] = (const UTF8Char*)"";
			sarr[colCnt + 1] = (const UTF8Char*)"";
		}
		sb.ClearStr();
		sb.AppendCSV(sarr, colCnt + 2);
		writer.WriteLine(sb.ToCString());
	}
	nndb->CloseReader(reader);

	MemFreeArr(strBuff);
	MemFreeArr(sarr);
	srcCoord.Delete();
	destCoord.Delete();
	nndb.Delete();
}

void __stdcall SSWR::AVIRead::AVIRCoordConvForm::OnCoordDblClk(AnyType userObj, UIntOS itemIndex)
{
	NN<SSWR::AVIRead::AVIRCoordConvForm> me = userObj.GetNN<SSWR::AVIRead::AVIRCoordConvForm>();
	Text::StringBuilderUTF8 sb;
	Text::StringBuilderUTF8 sb2;
	me->lvCoord->GetSubItem(itemIndex, 0, sb);
	sb2.Append(sb);
	sb.AppendUTF8Char('\t');
	me->lvCoord->GetSubItem(itemIndex, 1, sb);
	sb.AppendUTF8Char('\t');
	me->lvCoord->GetSubItem(itemIndex, 2, sb);
	sb.AppendUTF8Char('\t');
	me->lvCoord->GetSubItem(itemIndex, 3, sb);
	sb.AppendUTF8Char('\t');
	me->lvCoord->GetSubItem(itemIndex, 4, sb);
	sb.AppendUTF8Char('\t');
	me->lvCoord->GetSubItem(itemIndex, 5, sb);
	sb.AppendUTF8Char('\t');
	me->lvCoord->GetSubItem(itemIndex, 6, sb);
	sb2.AppendC(UTF8STRC(" copied"));
	if (UI::Clipboard::SetString(me->GetHandle(), sb.ToCString()))
	{
		me->txtStatus->SetText(sb2.ToCString());
	}
}

void __stdcall SSWR::AVIRead::AVIRCoordConvForm::OnFileDrop(AnyType userObj, Data::DataArray<NN<Text::String>> files)
{
	NN<SSWR::AVIRead::AVIRCoordConvForm> me = userObj.GetNN<SSWR::AVIRead::AVIRCoordConvForm>();
	NN<Parser::ParserList> parsers = me->core->GetParserList();
	Bool listUpdated = false;
	Text::StringBuilderUTF8 sb;
	Double lat;
	Double lon;
	Double altitude;
	Int64 gpsTimeTick;
	UIntOS i = 0;
	UIntOS nFiles = files.GetCount();
	UIntOS j;
	while (i < nFiles)
	{
		IO::StmData::FileData fd(files[i], false);
		NN<Media::ImageList> imgList;
		if (Optional<Media::ImageList>::ConvertFrom(parsers->ParseFileType(fd, IO::ParserType::ImageList)).SetTo(imgList))
		{
			NN<Media::Image> img;
			NN<Media::RasterImage> rimg;
			NN<Media::EXIFData> exif;
			if (imgList->GetImage2(0, 0).SetTo(img) && img->GetImageType() == Media::ImageType::Raster)
			{
				rimg = NN<Media::RasterImage>::ConvertFrom(img);
				if (rimg->exif.SetTo(exif) && exif->GetPhotoLocation(lat, lon, altitude, gpsTimeTick))
				{
					sb.ClearStr();
					sb.Append(imgList->GetSourceNameObj());
					j = sb.LastIndexOf(IO::Path::PATH_SEPERATOR);
					if (j == INVALID_INDEX)
					{
						me->nameList.Add(imgList->GetSourceNameObj()->Clone());
					}
					else
					{
						me->nameList.Add(Text::String::New(sb.ToCString().Substring(j + 1)));
					}
					me->xList.Add(lon);
					me->yList.Add(lat);
					me->zList.Add(altitude);
					listUpdated = true;
				}
			}
			imgList.Delete();
		}
		i++;
	}
	if (listUpdated)
	{
		me->UpdateList();
	}
}

void SSWR::AVIRead::AVIRCoordConvForm::ClearItems(Bool updateList)
{
	this->nameList.FreeAll();
	this->xList.Clear();
	this->yList.Clear();
	this->zList.Clear();
	if (updateList) this->UpdateList();
}

void SSWR::AVIRead::AVIRCoordConvForm::UpdateList()
{
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	UIntOS i;
	UIntOS j;
	UIntOS k;
	Double x;
	Double y;
	Double z;
	Math::Vector3D destPos;
	Optional<Math::CSys::CoordinateSystem> srcCoord;
	Optional<Math::CSys::CoordinateSystem> destCoord;
	NN<Math::CSys::CoordinateSystem> srcCsys;
	NN<Math::CSys::CoordinateSystem> destCsys;

	i = this->cboSrc->GetSelectedIndex();
	if (i == INVALID_INDEX)
	{
		srcCoord = nullptr;
	}
	else
	{
		if (this->radSrcGeo->IsSelected())
		{
			Math::CSys::CoordinateSystemManager::GeoCoordSysType gcst = (Math::CSys::CoordinateSystemManager::GeoCoordSysType)this->cboSrc->GetItem(i).GetIntOS();
			srcCoord = Math::CSys::CoordinateSystemManager::CreateGeogCoordinateSystemDefName(gcst);
		}
		else
		{
			Math::CSys::CoordinateSystemManager::ProjCoordSysType pcst = (Math::CSys::CoordinateSystemManager::ProjCoordSysType)this->cboSrc->GetItem(i).GetIntOS();
			srcCoord = Math::CSys::CoordinateSystemManager::CreateProjCoordinateSystemDefName(pcst);
		}
		if (srcCoord.IsNull())
		{
			printf("AVIRCoordConvForm: Error in creating source coordinate system\r\n");
		}
	}

	i = this->cboDest->GetSelectedIndex();
	if (i == INVALID_INDEX)
	{
		destCoord = nullptr;
	}
	else
	{
		if (this->radDestGeo->IsSelected())
		{
			Math::CSys::CoordinateSystemManager::GeoCoordSysType gcst = (Math::CSys::CoordinateSystemManager::GeoCoordSysType)this->cboDest->GetItem(i).GetIntOS();
			destCoord = Math::CSys::CoordinateSystemManager::CreateGeogCoordinateSystemDefName(gcst);
		}
		else
		{
			Math::CSys::CoordinateSystemManager::ProjCoordSysType pcst = (Math::CSys::CoordinateSystemManager::ProjCoordSysType)this->cboDest->GetItem(i).GetIntOS();
			destCoord = Math::CSys::CoordinateSystemManager::CreateProjCoordinateSystemDefName(pcst);
		}
		if (destCoord.IsNull())
		{
			printf("AVIRCoordConvForm: Error in creating dest coordinate system\r\n");
		}
	}

	this->lvCoord->ClearItems();
	i = 0;
	j = this->nameList.GetCount();
	while (i < j)
	{
		k = this->lvCoord->AddItem(Text::String::OrEmpty(this->nameList.GetItem(i))->ToCString(), 0);
		x = this->xList.GetItem(i);
		y = this->yList.GetItem(i);
		z = this->zList.GetItem(i);
		sptr = Text::StrDouble(sbuff, x);
		this->lvCoord->SetSubItem(k, 1, CSTRZP(sbuff, sptr));
		sptr = Text::StrDouble(sbuff, y);
		this->lvCoord->SetSubItem(k, 2, CSTRZP(sbuff, sptr));
		sptr = Text::StrDouble(sbuff, z);
		this->lvCoord->SetSubItem(k, 3, CSTRZP(sbuff, sptr));
		if (srcCoord.SetTo(srcCsys) && destCoord.SetTo(destCsys))
		{
			destPos = Math::CSys::CoordinateSystem::Convert3D(srcCsys, destCsys, Math::Vector3D(x, y, z));
			sptr = Text::StrDouble(sbuff, destPos.GetX());
			this->lvCoord->SetSubItem(k, 4, CSTRZP(sbuff, sptr));
			sptr = Text::StrDouble(sbuff, destPos.GetY());
			this->lvCoord->SetSubItem(k, 5, CSTRZP(sbuff, sptr));
			sptr = Text::StrDouble(sbuff, destPos.GetZ());
			this->lvCoord->SetSubItem(k, 6, CSTRZP(sbuff, sptr));
		}
		i++;
	}
	srcCoord.Delete();
	destCoord.Delete();
}

void SSWR::AVIRead::AVIRCoordConvForm::FillCoordGeo(NN<UI::GUIComboBox> cbo)
{
	cbo->ClearItems();
	Math::CSys::CoordinateSystemManager::GeoCoordSysType gcst = Math::CSys::CoordinateSystemManager::GCST_FIRST;
	while (gcst <= Math::CSys::CoordinateSystemManager::GCST_LAST)
	{
		cbo->AddItem(Math::CSys::CoordinateSystemManager::GeoCoordSysTypeGetName(gcst), (void*)(IntOS)gcst);
		gcst = (Math::CSys::CoordinateSystemManager::GeoCoordSysType)(gcst + 1);
	}
}

void SSWR::AVIRead::AVIRCoordConvForm::FillCoordProj(NN<UI::GUIComboBox> cbo)
{
	cbo->ClearItems();
	Math::CSys::CoordinateSystemManager::ProjCoordSysType pcst = Math::CSys::CoordinateSystemManager::PCST_FIRST;
	while (pcst <= Math::CSys::CoordinateSystemManager::PCST_LAST)
	{
		cbo->AddItem(Math::CSys::CoordinateSystemManager::ProjCoordSysTypeGetName(pcst).OrEmpty(), (void*)(IntOS)pcst);
		pcst = (Math::CSys::CoordinateSystemManager::ProjCoordSysType)(pcst + 1);
	}
}

SSWR::AVIRead::AVIRCoordConvForm::AVIRCoordConvForm(Optional<UI::GUIClientControl> parent, NN<UI::GUICore> ui, NN<SSWR::AVIRead::AVIRCore> core) : UI::GUIForm(parent, 1024, 768, ui)
{
	this->SetText(CSTR("Coordinate Converter"));
	this->SetFont(nullptr, 8.25, false);

	this->core = core;
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
	this->inited = false;

	this->pnlSrc = ui->NewPanel(*this);
	this->pnlSrc->SetRect(0, 0, 100, 24, false);
	this->pnlSrc->SetDockType(UI::GUIControl::DockType::Top);
	this->lblSrc = ui->NewLabel(this->pnlSrc, CSTR("Source Type"));
	this->lblSrc->SetRect(0, 0, 100, 23, false);
	this->radSrcGeo = ui->NewRadioButton(this->pnlSrc, CSTR("Geographic"), false);
	this->radSrcGeo->SetRect(100, 0, 100, 23, false);
	this->radSrcGeo->HandleSelectedChange(OnSrcRadChanged, this);
	this->radSrcProj = ui->NewRadioButton(this->pnlSrc, CSTR("Projected"), true);
	this->radSrcProj->SetRect(200, 0, 100, 23, false);
	this->cboSrc = ui->NewComboBox(this->pnlSrc, false);
	this->cboSrc->SetRect(300, 0, 200, 23, false);
	this->cboSrc->HandleSelectionChange(OnSrcCboChanged, this);
	this->pnlDest = ui->NewPanel(*this);
	this->pnlDest->SetRect(0, 0, 100, 24, false);
	this->pnlDest->SetDockType(UI::GUIControl::DockType::Top);
	this->lblDest = ui->NewLabel(this->pnlDest, CSTR("Dest Type"));
	this->lblDest->SetRect(0, 0, 100, 23, false);
	this->radDestGeo = ui->NewRadioButton(this->pnlDest, CSTR("Geographic"), true);
	this->radDestGeo->SetRect(100, 0, 100, 23, false);
	this->radDestGeo->HandleSelectedChange(OnDestRadChanged, this);
	this->radDestProj = ui->NewRadioButton(this->pnlDest, CSTR("Projected"), false);
	this->radDestProj->SetRect(200, 0, 100, 23, false);
	this->cboDest = ui->NewComboBox(this->pnlDest, false);
	this->cboDest->SetRect(300, 0, 200, 23, false);
	this->cboDest->HandleSelectionChange(OnDestCboChanged, this);
	this->btnConvFile = ui->NewButton(this->pnlDest, CSTR("Conv File"));
	this->btnConvFile->SetRect(500, 0, 75, 23, false);
	this->btnConvFile->HandleButtonClick(OnConvFileClicked, this);
	this->pnlCoord = ui->NewPanel(*this);
	this->pnlCoord->SetRect(0, 0, 100, 24, false);
	this->pnlCoord->SetDockType(UI::GUIControl::DockType::Top);
	this->lblName = ui->NewLabel(this->pnlCoord, CSTR("Name"));
	this->lblName->SetRect(0, 0, 100, 23, false);
	this->txtName = ui->NewTextBox(this->pnlCoord, CSTR(""));
	this->txtName->SetRect(100, 0, 100, 23, false);
	this->lblEasting = ui->NewLabel(this->pnlCoord, CSTR("Easting"));
	this->lblEasting->SetRect(200, 0, 75, 23, false);
	this->txtEasting = ui->NewTextBox(this->pnlCoord, CSTR(""));
	this->txtEasting->SetRect(275, 0, 100, 23, false);
	this->lblNorthing = ui->NewLabel(this->pnlCoord, CSTR("Northing"));
	this->lblNorthing->SetRect(375, 0, 75, 23, false);
	this->txtNorthing = ui->NewTextBox(this->pnlCoord, CSTR(""));
	this->txtNorthing->SetRect(450, 0, 100, 23, false);
	this->lblHeight = ui->NewLabel(this->pnlCoord, CSTR("Height"));
	this->lblHeight->SetRect(550, 0, 75, 23, false);
	this->txtHeight = ui->NewTextBox(this->pnlCoord, CSTR(""));
	this->txtHeight->SetRect(625, 0, 75, 23, false);
	this->btnAdd = ui->NewButton(this->pnlCoord, CSTR("Add"));
	this->btnAdd->SetRect(700, 0, 75, 23, false);
	this->btnAdd->HandleButtonClick(OnAddClicked, this);
	this->btnClear = ui->NewButton(this->pnlCoord, CSTR("Clear"));
	this->btnClear->SetRect(780, 0, 75, 23, false);
	this->btnClear->HandleButtonClick(OnClearClicked, this);
	this->btnCopyAll = ui->NewButton(this->pnlCoord, CSTR("Copy All"));
	this->btnCopyAll->SetRect(860, 0, 75, 23, false);
	this->btnCopyAll->HandleButtonClick(OnCopyAllClicked, this);
	this->txtStatus = ui->NewTextBox(*this, CSTR(""));
	this->txtStatus->SetRect(0, 0, 100, 23, false);
	this->txtStatus->SetReadOnly(true);
	this->txtStatus->SetDockType(UI::GUIControl::DockType::Bottom);
	this->lvCoord = ui->NewListView(*this, UI::ListViewStyle::Table, 7);
	this->lvCoord->SetDockType(UI::GUIControl::DockType::Fill);
	this->lvCoord->AddColumn(CSTR("Name"), 100);
	this->lvCoord->AddColumn(CSTR("Easting"), 100);
	this->lvCoord->AddColumn(CSTR("Northing"), 100);
	this->lvCoord->AddColumn(CSTR("Height"), 100);
	this->lvCoord->AddColumn(CSTR("DestX"), 100);
	this->lvCoord->AddColumn(CSTR("DestY"), 100);
	this->lvCoord->AddColumn(CSTR("DestZ"), 100);
	this->lvCoord->SetShowGrid(true);
	this->lvCoord->SetFullRowSelect(true);
	this->lvCoord->HandleDblClk(OnCoordDblClk, this);
	this->HandleDropFiles(OnFileDrop, this);

	this->inited = true;
	this->FillCoordProj(this->cboSrc);
	this->FillCoordGeo(this->cboDest);
}

SSWR::AVIRead::AVIRCoordConvForm::~AVIRCoordConvForm()
{
	this->ClearItems(false);
}

void SSWR::AVIRead::AVIRCoordConvForm::OnMonitorChanged()
{
	this->SetDPI(this->core->GetMonitorHDPI(this->GetHMonitor()), this->core->GetMonitorDDPI(this->GetHMonitor()));
}
