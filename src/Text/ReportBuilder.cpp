#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/FastStringMapNN.hpp"
#include "Data/StringUTF8Map.hpp"
#include "IO/Path.h"
#include "Math/Math_C.h"
#include "Media/PaperSize.h"
#include "Text/MyStringFloat.h"
#include "Text/ReportBuilder.h"
#include "Text/StringBuilderUTF8.h"

#include <stdio.h>

Text::CStringNN Text::ReportBuilder::ColumnMergeLeft = CSTR("|-L");
Text::CStringNN Text::ReportBuilder::ColumnMergeUp = CSTR("|-U");

Text::SpreadSheet::AxisType Text::ReportBuilder::FromChartDataType(Data::ChartPlotter::DataType dataType)
{
	switch (dataType)
	{
	case Data::ChartPlotter::DataType::Time:
		return Text::SpreadSheet::AxisType::Date;
	case Data::ChartPlotter::DataType::None:
	case Data::ChartPlotter::DataType::DOUBLE:
	case Data::ChartPlotter::DataType::Integer:
	case Data::ChartPlotter::DataType::UInteger:
		return Text::SpreadSheet::AxisType::Numeric;
	default:
		return Text::SpreadSheet::AxisType::Numeric;
	}
}

Text::ReportBuilder::ReportBuilder(Text::CStringNN name, UIntOS colCount, UnsafeArray<UnsafeArrayOpt<const UTF8Char>> columns)
{
	UnsafeArray<TableCell> cols;
	UIntOS i;
	this->name = Text::String::New(name);
	this->nameHAlign = Text::HAlignment::Unknown;
	this->fontName = Text::String::New(UTF8STRC("Arial"));
	this->colCount = colCount;
	this->colWidthPts = MemAllocArr(Double, this->colCount);
	this->chart = nullptr;
	this->paperHori = false;
	this->tableBorders = false;
	this->colTypes = MemAllocArr(ColType, this->colCount);
	UnsafeArray<const UTF8Char> nns;
	cols = MemAllocArr(TableCell, this->colCount);
	i = 0;
	while (i < this->colCount)
	{
		colWidthPts[i] = 0;
		if (columns[i].SetTo(nns))
		{
			cols[i].val = Text::String::NewNotNullSlow(nns);
		}
		else
		{
			cols[i].val = nullptr;
		}
		cols[i].hAlign = Text::HAlignment::Unknown;
		this->colTypes[i] = CT_STRING;
		i++;
	}
	this->tableContent.Add(cols);
	this->tableRowType.Add(RT_HEADER);
}

Text::ReportBuilder::~ReportBuilder()
{
	NN<ColURLLatLon> url;
	NN<Text::ReportBuilder::ColIcon> icon;
	UnsafeArray<TableCell> cols;
	NN<HeaderInfo> header;
	NN<Data::ArrayListNN<Text::ReportBuilder::ColIcon>> iconList;
	UIntOS i;
	UIntOS j;
	j = this->headers.GetCount();
	while (j-- > 0)
	{
		header = this->headers.GetItemNoCheck(j);
		header->name->Release();
		header->value->Release();
		MemFreeNN(header);
	}
	j = this->preheaders.GetCount();
	while (j-- > 0)
	{
		header = this->preheaders.GetItemNoCheck(j);
		header->name->Release();
		header->value->Release();
		MemFreeNN(header);
	}
	j = this->tableContent.GetCount();
	while (j-- > 0)
	{
		cols = this->tableContent.GetItemNoCheck(j);
		i = this->colCount;
		while (i-- > 0)
		{
			OPTSTR_DEL(cols[i].val);
		}
		MemFreeArr(cols);
	}
	i = this->urlList.GetCount();
	while (i-- > 0)
	{
		url = this->urlList.GetItemNoCheck(i);
		MemFreeNN(url);
	}
	i = this->icons.GetCount();
	while (i-- > 0)
	{
		if (this->icons.GetItem(i).SetTo(iconList))
		{
			j = iconList->GetCount();
			while (j-- > 0)
			{
				icon = iconList->GetItemNoCheck(j);
				OPTSTR_DEL(icon->fileName);
				OPTSTR_DEL(icon->name);
				MemFreeNN(icon);
			}
			iconList.Delete();
		}
	}
	this->chart.Delete();
	MemFreeArr(this->colWidthPts);
	MemFreeArr(this->colTypes);
	this->fontName->Release();
	this->name->Release();
}

void Text::ReportBuilder::SetNameHAlign(Text::HAlignment hAlign)
{
	this->nameHAlign = hAlign;
}

void Text::ReportBuilder::SetTableBorders(Bool borders)
{
	this->tableBorders = borders;
}

void Text::ReportBuilder::SetFontName(NN<Text::String> fontName)
{
	this->fontName->Release();
	this->fontName = fontName->Clone();
}

void Text::ReportBuilder::SetFontName(Text::CStringNN fontName)
{
	if (fontName.leng > 0)
	{
		this->fontName->Release();
		this->fontName = Text::String::New(fontName);
	}
}

void Text::ReportBuilder::SetPaperHori(Bool paperHori)
{
	this->paperHori = paperHori;
}

void Text::ReportBuilder::AddChart(Optional<Data::ChartPlotter> chart)
{
	this->chart.Delete();
	this->chart = chart;
}

void Text::ReportBuilder::AddPreHeader(Text::CStringNN name, Text::CStringNN val)
{
	AddPreHeader(name, 1, val, 1, false, false);
}

void Text::ReportBuilder::AddPreHeader(Text::CStringNN name, UIntOS nameCellCnt, Text::CStringNN val, UIntOS valCellCnt, Bool valUnderline, Bool right)
{
	NN<HeaderInfo> header = MemAllocNN(HeaderInfo);
	header->name = Text::String::New(name);
	header->nameCellCnt = nameCellCnt;
	header->value = Text::String::New(val);
	header->valueCellCnt = valCellCnt;
	header->valueUnderline = valUnderline;
	header->isRight = right;
	this->preheaders.Add(header);
}

void Text::ReportBuilder::AddHeader(Text::CStringNN name, Text::CStringNN val)
{
	AddHeader(name, 1, val, 1, false, false);
}

void Text::ReportBuilder::AddHeader(Text::CStringNN name, UIntOS nameCellCnt, Text::CStringNN val, UIntOS valCellCnt, Bool valUnderline, Bool right)
{
	NN<HeaderInfo> header = MemAllocNN(HeaderInfo);
	header->name = Text::String::New(name);
	header->nameCellCnt = nameCellCnt;
	header->value = Text::String::New(val);
	header->valueCellCnt = valCellCnt;
	header->valueUnderline = valUnderline;
	header->isRight = right;
	this->headers.Add(header);
}

void Text::ReportBuilder::AddTableHeader(UnsafeArray<UnsafeArrayOpt<const UTF8Char>> content)
{
	UnsafeArray<TableCell> cols;
	UnsafeArray<const UTF8Char> nns;
	UIntOS i;
	cols = MemAllocArr(TableCell, this->colCount);
	i = 0;
	while (i < this->colCount)
	{
		if (content[i].SetTo(nns))
		{
			cols[i].val = Text::String::NewNotNullSlow(nns);
		}
		else
		{
			cols[i].val = nullptr;
		}
		cols[i].hAlign = Text::HAlignment::Unknown;
		i++;
	}
	this->tableContent.Add(cols);
	this->tableRowType.Add(RT_HEADER);
}

void Text::ReportBuilder::AddTableContent(UnsafeArray<UnsafeArrayOpt<const UTF8Char>> content)
{
	UnsafeArray<TableCell> cols;
	UIntOS i;
	UnsafeArray<const UTF8Char> nns;
	cols = MemAllocArr(TableCell, this->colCount);
	i = 0;
	while (i < this->colCount)
	{
		if (content[i].SetTo(nns))
		{
			cols[i].val = Text::String::NewNotNullSlow(nns);
		}
		else
		{
			cols[i].val = nullptr;
		}
		cols[i].hAlign = Text::HAlignment::Unknown;
		i++;
	}
	this->tableContent.Add(cols);
	this->tableRowType.Add(RT_CONTENT);
}

void Text::ReportBuilder::AddTableSummary(UnsafeArray<UnsafeArrayOpt<const UTF8Char>> content)
{
	UnsafeArray<TableCell> cols;
	UIntOS i;
	UnsafeArray<const UTF8Char> nns;
	cols = MemAllocArr(TableCell, this->colCount);
	i = 0;
	while (i < this->colCount)
	{
		if (content[i].SetTo(nns))
		{
			cols[i].val = Text::String::NewNotNullSlow(nns);
		}
		else
		{
			cols[i].val = nullptr;
		}
		cols[i].hAlign = Text::HAlignment::Unknown;
		i++;
	}
	this->tableContent.Add(cols);
	this->tableRowType.Add(RT_SUMMARY);
}

void Text::ReportBuilder::AddIcon(UIntOS index, Text::CString fileName, Text::CString name)
{
	UIntOS cnt = this->tableContent.GetCount() - 1;
	NN<Data::ArrayListNN<Text::ReportBuilder::ColIcon>> iconList;
	NN<Text::ReportBuilder::ColIcon> icon;
	while (this->icons.GetCount() < cnt)
	{
		this->icons.Add(nullptr);
	}
	if (!this->icons.GetItem(cnt).SetTo(iconList))
	{
		NEW_CLASSNN(iconList, Data::ArrayListNN<Text::ReportBuilder::ColIcon>());
		this->icons.Add(iconList);
	}
	icon = MemAllocNN(Text::ReportBuilder::ColIcon);
	icon->col = index;
	Text::CStringNN nns;
	NN<Text::String> s;
	if (fileName.SetTo(nns))
	{
		icon->fileName = s = Text::String::New(nns);
		if (IO::Path::PATH_SEPERATOR != '/')
		{
			s->Replace('/', IO::Path::PATH_SEPERATOR);
		}
	}
	else
	{
		icon->fileName = nullptr;
	}
	if (name.SetTo(nns))
	{
		icon->name = Text::String::New(nns);
	}
	else
	{
		icon->name = nullptr;
	}
	iconList->Add(icon);
}

void Text::ReportBuilder::SetColumnWidthPts(UIntOS index, Double width)
{
	if (index >= this->colCount)
		return;
	this->colWidthPts[index] = width;
}

void Text::ReportBuilder::SetColumnType(UIntOS index, ColType colType)
{
	if (index >= this->colCount)
		return;
	this->colTypes[index] = colType;
}

void Text::ReportBuilder::SetColURLLatLon(UIntOS index, Math::Coord2DDbl pos)
{
	NN<ColURLLatLon> url;
	url = MemAllocNN(ColURLLatLon);
	url->col = index;
	url->row = this->tableContent.GetCount();
	url->lat = pos.GetLat();
	url->lon = pos.GetLon();
	this->urlList.Add(url);
}

void Text::ReportBuilder::SetColHAlign(UIntOS index, HAlignment hAlign)
{
	if (index >= this->colCount)
		return;
	UnsafeArray<TableCell> cols = this->tableContent.GetItemNoCheck(this->tableContent.GetCount() - 1);
	cols[index].hAlign = hAlign;
}

Bool Text::ReportBuilder::HasChart()
{
	return this->chart.NotNull();
}

NN<Text::SpreadSheet::Workbook> Text::ReportBuilder::CreateWorkbook()
{
	UIntOS i;
	UIntOS j;
	UInt32 k;
	UIntOS l;
	UIntOS m;
	UIntOS urlAdd;
	NN<Text::SpreadSheet::Workbook> wb;
	NN<Text::SpreadSheet::Worksheet> ws;
	NN<Text::SpreadSheet::Worksheet> dataSheet;
	UnsafeArray<TableCell> cols;
	NN<HeaderInfo> header;
	Text::StringBuilderUTF8 sb;
	NN<Text::String> s;
	NN<ColURLLatLon> url;
	NN<Data::ArrayListNN<Text::ReportBuilder::ColIcon>> iconList;
	NN<Text::ReportBuilder::ColIcon> icon;
	RowType lastRowType;
	RowType currRowType;
	NN<Data::ChartPlotter> chart;
	Text::SpreadSheet::CellStyle *styleSummary = 0;
	Text::SpreadSheet::CellStyle *tableStyle = 0;
	if (!this->chart.SetTo(chart))
	{
		NEW_CLASSNN(wb, Text::SpreadSheet::Workbook());
		wb->AddDefaultStyles();
		ws = wb->AddWorksheet(this->name);

		if (this->tableBorders)
		{
			tableStyle = wb->NewCellStyle(nullptr, Text::HAlignment::Unknown, Text::VAlignment::Unknown, nullptr).Ptr();
			tableStyle->SetBorderLeft(Text::SpreadSheet::CellStyle::BorderStyle(0xff000000, Text::SpreadSheet::BorderType::Thin));
			tableStyle->SetBorderTop(Text::SpreadSheet::CellStyle::BorderStyle(0xff000000, Text::SpreadSheet::BorderType::Thin));
			tableStyle->SetBorderRight(Text::SpreadSheet::CellStyle::BorderStyle(0xff000000, Text::SpreadSheet::BorderType::Thin));
			tableStyle->SetBorderBottom(Text::SpreadSheet::CellStyle::BorderStyle(0xff000000, Text::SpreadSheet::BorderType::Thin));
		}

		Bool lastRight = false;
		k = 0;
		i = 0;
		j = this->preheaders.GetCount();
		while (i < j)
		{
			header = this->preheaders.GetItemNoCheck(i);
			if (header->isRight)
			{
				if (!lastRight && k > 0)
					k--;

				ws->SetCellString(k, this->colCount - header->valueCellCnt, header->value);
				if (header->valueCellCnt > 1)
				{
					ws->MergeCells(k, this->colCount - header->valueCellCnt, 1, (UInt32)header->valueCellCnt);
				}
				ws->SetCellString(k, this->colCount - header->valueCellCnt - header->nameCellCnt, header->name);
				if (header->nameCellCnt > 1)
				{
					ws->MergeCells(k, this->colCount - header->valueCellCnt - header->nameCellCnt, 1, (UInt32)header->nameCellCnt);
				}
				if (header->valueUnderline)
				{
					m = header->valueCellCnt;
					while (m-- > 0)
					{
						ws->SetCellStyleBorderBottom(k, this->colCount - header->valueCellCnt + m, wb, 0xff000000, Text::SpreadSheet::BorderType::Thin);
					}
				}
			}
			else
			{
				ws->SetCellString(k, 0, header->name);
				if (header->nameCellCnt > 1)
				{
					ws->MergeCells(k, 0, 1, (UInt32)header->nameCellCnt);
				}
				ws->SetCellString(k, header->nameCellCnt, header->value);
				if (header->valueCellCnt > 1)
				{
					ws->MergeCells(k, header->nameCellCnt, 1, (UInt32)header->valueCellCnt);
				}
				if (header->valueUnderline)
				{
					m = header->valueCellCnt;
					while (m-- > 0)
					{
						ws->SetCellStyleBorderBottom(k, header->nameCellCnt + m, wb, 0xff000000, Text::SpreadSheet::BorderType::Thin);
					}
				}
			}
			lastRight = header->isRight;

			k++;
			i++;
		}

		if (this->nameHAlign != Text::HAlignment::Unknown && this->nameHAlign != Text::HAlignment::Left)
		{
			ws->MergeCells(k, 0, 1, (UInt32)this->colCount);
		}
		ws->SetCellString(k, 0, this->name);
		ws->SetCellStyleHAlign(k, 0, wb, this->nameHAlign);
		i = 0;
		j = this->colCount;
		while (i < j)
		{
			if (this->colWidthPts[i] != 0)
			{
				ws->SetColWidth(i, this->colWidthPts[i], Math::Unit::Distance::DU_POINT);
			}
			i++;
		}

		lastRight = false;
		i = 0;
		k++;
		j = this->headers.GetCount();
		while (i < j)
		{
			header = this->headers.GetItemNoCheck(i);
			if (header->isRight)
			{
				if (!lastRight && k > 0)
					k--;

				ws->SetCellString(k, this->colCount - header->valueCellCnt, header->value);
				if (header->valueCellCnt > 1)
				{
					ws->MergeCells(k, this->colCount - header->valueCellCnt, 1, (UInt32)header->valueCellCnt);
				}
				ws->SetCellString(k, this->colCount - header->valueCellCnt - header->nameCellCnt, header->name);
				if (header->nameCellCnt > 1)
				{
					ws->MergeCells(k, this->colCount - header->valueCellCnt - header->nameCellCnt, 1, (UInt32)header->nameCellCnt);
				}
				if (header->valueUnderline)
				{
					m = header->valueCellCnt;
					while (m-- > 0)
					{
						ws->SetCellStyleBorderBottom(k, this->colCount - header->valueCellCnt + m, wb, 0xff000000, Text::SpreadSheet::BorderType::Thin);
					}
				}
			}
			else
			{
				ws->SetCellString(k, 0, header->name);
				if (header->nameCellCnt > 1)
				{
					ws->MergeCells(k, 0, 1, (UInt32)header->nameCellCnt);
				}
				ws->SetCellString(k, header->nameCellCnt, header->value);
				if (header->valueCellCnt > 1)
				{
					ws->MergeCells(k, header->nameCellCnt, 1, (UInt32)header->valueCellCnt);
				}
				if (header->valueUnderline)
				{
					m = header->valueCellCnt;
					while (m-- > 0)
					{
						ws->SetCellStyleBorderBottom(k, header->nameCellCnt + m, wb, 0xff000000, Text::SpreadSheet::BorderType::Thin);
					}
				}
			}
			lastRight = header->isRight;

			k++;
			i++;
		}
		urlAdd = k;
		k++;
		lastRowType = RT_UNKNOWN;
		i = 0;
		j = this->tableContent.GetCount();
		while (i < j)
		{
			cols = this->tableContent.GetItemNoCheck(i);
			currRowType = this->tableRowType.GetItem(i);
			if (tableStyle)
			{
				l = 0;
				while (l < this->colCount)
				{
					ws->SetCellStyle(k, l, tableStyle);
					l++;
				}
			}
			else if ((lastRowType == RT_CONTENT && currRowType == RT_SUMMARY) || (lastRowType == RT_HEADER && currRowType != RT_HEADER))
			{
				if (styleSummary == 0)
				{
					styleSummary = wb->NewCellStyle().Ptr();
					styleSummary->SetBorderTop(Text::SpreadSheet::CellStyle::BorderStyle(0xff000000, Text::SpreadSheet::BorderType::Medium));
				}
				l = 0;
				while (l < this->colCount)
				{
					ws->SetCellStyle(k, l, styleSummary);
					l++;
				}
			}
			if (this->icons.GetItem(i).SetTo(iconList))
			{
				UnsafeArray<NN<Text::StringBuilderUTF8>> sbList = MemAllocArr(NN<Text::StringBuilderUTF8>, this->colCount);
				l = 0;
				while (l < this->colCount)
				{
					NEW_CLASSNN(sbList[l], Text::StringBuilderUTF8());
					if (cols[l].val.SetTo(s))
					{
						sbList[l]->Append(s);
					}
					l++;
				}
				m = iconList->GetCount();
				l = 0;
				while (l < m)
				{
					icon = iconList->GetItemNoCheck(l);
					if (sbList[icon->col]->GetLength() > 0)
					{
						sbList[icon->col]->AppendC(UTF8STRC(", "));
					}
					sbList[icon->col]->AppendOpt(icon->name);
					l++;
				}

				l = 0;
				while (l < this->colCount)
				{
					if (sbList[l]->GetLength() > 0)
					{
						ws->SetCellString(k, l, sbList[l]->ToCString());
					}
					sbList[l].Delete();
					l++;
				}
				MemFreeArr(sbList);
			}
			else if (currRowType == RT_HEADER)
			{
				l = 0;
				while (l < this->colCount)
				{
					if (cols[l].val.SetTo(s))
					{
						if (s->Equals(ColumnMergeLeft.v, ColumnMergeLeft.leng))
						{
							ws->SetCellMergeLeft(k, l);
						}
						else if (s->Equals(ColumnMergeUp.v, ColumnMergeUp.leng))
						{
							ws->SetCellMergeUp(k, l);
						}
						else
						{
							ws->SetCellString(k, l, s);
						}
						if (cols[l].hAlign != Text::HAlignment::Unknown)
						{
							ws->SetCellStyleHAlign(k, l, wb, cols[l].hAlign);
						}
					}
					l++;
				}
			}
			else
			{
				l = 0;
				while (l < this->colCount)
				{
					if (cols[l].val.SetTo(s))
					{
						if (this->colTypes[l] == CT_DOUBLE)
						{
							ws->SetCellDouble(k, l, s->ToDoubleOrNAN());
						}
						else if (this->colTypes[l] == CT_INT32)
						{
							ws->SetCellInt32(k, l, s->ToInt32());
						}
						else
						{
							ws->SetCellString(k, l, s);
						}
						if (cols[l].hAlign != Text::HAlignment::Unknown)
						{
							ws->SetCellStyleHAlign(k, l, wb, cols[l].hAlign);
						}
					}
					l++;
				}
			}
			lastRowType = currRowType;
			k++;
			i++;
		}
		i = 0;
		j = this->urlList.GetCount();
		while (i < j)
		{
			url = this->urlList.GetItemNoCheck(i);
			sb.ClearStr();
			sb.AppendC(UTF8STRC("https://www.google.com/maps/place/"));
			sb.AppendDouble(url->lat);
			sb.AppendC(UTF8STRC(","));
			sb.AppendDouble(url->lon);
			sb.AppendC(UTF8STRC("/@"));
			sb.AppendDouble(url->lat);
			sb.AppendC(UTF8STRC(","));
			sb.AppendDouble(url->lon);
			sb.AppendC(UTF8STRC(",19z"));
			ws->SetCellURL(url->row + urlAdd, url->col, sb.ToCString());
			i++;
		}
		return wb;
	}
	else
	{
		NEW_CLASSNN(wb, Text::SpreadSheet::Workbook());
		NN<Text::SpreadSheet::WorkbookFont> font10 = wb->NewFont(CSTR("Arial"), 10, false);
		NN<Text::SpreadSheet::CellStyle> strStyle = wb->NewCellStyle(font10, Text::HAlignment::Left, Text::VAlignment::Center, CSTR("General"));
		ws = wb->AddWorksheet(this->name);
		dataSheet = wb->AddWorksheet(CSTR("ChartData"));

		Bool lastRight;
		lastRight = false;
		k = 0;
		i = 0;
		j = this->preheaders.GetCount();
		while (i < j)
		{
			header = this->preheaders.GetItemNoCheck(i);
			if (header->isRight)
			{
				if (!lastRight && k > 0)
					k--;

				ws->SetCellString(k, this->colCount - header->valueCellCnt, header->value);
				if (header->valueCellCnt > 1)
				{
					ws->MergeCells(k, this->colCount - header->valueCellCnt, 1, (UInt32)header->valueCellCnt);
				}
				ws->SetCellString(k, this->colCount - header->valueCellCnt - header->nameCellCnt, header->name);
				if (header->nameCellCnt > 1)
				{
					ws->MergeCells(k, this->colCount - header->valueCellCnt - header->nameCellCnt, 1, (UInt32)header->nameCellCnt);
				}
				if (header->valueUnderline)
				{
					m = header->valueCellCnt;
					while (m-- > 0)
					{
						ws->SetCellStyleBorderBottom(k, this->colCount - header->valueCellCnt + m, wb, 0xff000000, Text::SpreadSheet::BorderType::Thin);
					}
				}
			}
			else
			{
				ws->SetCellString(k, 0, header->name);
				if (header->nameCellCnt > 1)
				{
					ws->MergeCells(k, 0, 1, (UInt32)header->nameCellCnt);
				}
				ws->SetCellString(k, header->nameCellCnt, header->value);
				if (header->valueCellCnt > 1)
				{
					ws->MergeCells(k, header->nameCellCnt, 1, (UInt32)header->valueCellCnt);
				}
				if (header->valueUnderline)
				{
					m = header->valueCellCnt;
					while (m-- > 0)
					{
						ws->SetCellStyleBorderBottom(k, header->nameCellCnt + m, wb, 0xff000000, Text::SpreadSheet::BorderType::Thin);
					}
				}
			}
			lastRight = header->isRight;

			k++;
			i++;
		}

		ws->SetCellString(k, 0, this->name);
		i = 0;
		j = this->colCount;
		while (i < j)
		{
			if (this->colWidthPts[i] != 0)
			{
				ws->SetColWidth(i, this->colWidthPts[i], Math::Unit::Distance::DU_POINT);
			}
			i++;
		}

		lastRight = false;
		i = 0;
		k++;
		j = this->headers.GetCount();
		while (i < j)
		{
			header = this->headers.GetItemNoCheck(i);
			if (header->isRight)
			{
				if (!lastRight && k > 0)
					k--;

				ws->SetCellString(k, this->colCount - header->valueCellCnt, header->value);
				if (header->valueCellCnt > 1)
				{
					ws->MergeCells(k, this->colCount - header->valueCellCnt, 1, (UInt32)header->valueCellCnt);
				}
				ws->SetCellString(k, this->colCount - header->valueCellCnt - header->nameCellCnt, header->name);
				if (header->nameCellCnt > 1)
				{
					ws->MergeCells(k, this->colCount - header->valueCellCnt - header->nameCellCnt, 1, (UInt32)header->nameCellCnt);
				}
				if (header->valueUnderline)
				{
					m = header->valueCellCnt;
					while (m-- > 0)
					{
						ws->SetCellStyleBorderBottom(k, this->colCount - header->valueCellCnt + m, wb, 0xff000000, Text::SpreadSheet::BorderType::Thin);
					}
				}
			}
			else
			{
				ws->SetCellString(k, 0, header->name);
				if (header->nameCellCnt > 1)
				{
					ws->MergeCells(k, 0, 1, (UInt32)header->nameCellCnt);
				}
				ws->SetCellString(k, header->nameCellCnt, header->value);
				if (header->valueCellCnt > 1)
				{
					ws->MergeCells(k, header->nameCellCnt, 1, (UInt32)header->valueCellCnt);
				}
				if (header->valueUnderline)
				{
					m = header->valueCellCnt;
					while (m-- > 0)
					{
						ws->SetCellStyleBorderBottom(k, header->nameCellCnt + m, wb, 0xff000000, Text::SpreadSheet::BorderType::Thin);
					}
				}
			}
			lastRight = header->isRight;

			k++;
			i++;
		}

		NN<Text::SpreadSheet::OfficeChart> shChart = ws->CreateChart(Math::Unit::Distance::DU_INCH, 0.64, 1.61, 13.10, 5.53, OPTSTR_CSTR(chart->GetTitle()));
		shChart->InitLineChart(Text::String::OrEmpty(chart->GetY1AxisName())->ToCString(), Text::String::OrEmpty(chart->GetXAxisName())->ToCString(), FromChartDataType(chart->GetXAxisType()));
		shChart->SetDisplayBlankAs(Text::SpreadSheet::BlankAs::Gap);
		shChart->AddLegend(Text::SpreadSheet::LegendPos::Bottom);

		NN<Data::ChartPlotter::ChartParam> chartParam;
		if (chart->GetChart(0).SetTo(chartParam))
		{
			Text::SpreadSheet::CellStyle *dateStyle = 0;
			Text::SpreadSheet::CellStyle *intStyle = 0;
			Text::SpreadSheet::CellStyle *dblStyle = wb->NewCellStyle(font10, Text::HAlignment::Left, Text::VAlignment::Center, CSTR("General")).Ptr();

			UIntOS i;
			UIntOS j;
			UIntOS colCount;
			switch (chartParam->xData->GetType())
			{
			case Data::ChartPlotter::DataType::Time:
			{
				if (dateStyle == 0)
				{
					dateStyle = wb->NewCellStyle(font10, Text::HAlignment::Left, Text::VAlignment::Center, chart->GetTimeFormat()->ToCString()).Ptr();
				}
				UnsafeArray<Data::TimeInstant> dates = NN<Data::ChartPlotter::TimeData>::ConvertFrom(chartParam->xData)->GetData();
				colCount = chartParam->xData->GetCount();
				i = 0;
				while (i < colCount)
				{
					dataSheet->SetCellTS(0, i + 1, dateStyle, Data::Timestamp(dates[i], Data::DateTimeUtil::GetLocalTzQhr()));
					i++;
				}
				break;
			}
			case Data::ChartPlotter::DataType::DOUBLE:
			{
				if (dblStyle == 0)
				{
					dblStyle = wb->NewCellStyle(font10, Text::HAlignment::Left, Text::VAlignment::Center, chart->GetDblFormat()->ToCString()).Ptr();
				}
				UnsafeArray<Double> dblValues = NN<Data::ChartPlotter::DoubleData>::ConvertFrom(chartParam->xData)->GetData();
				colCount = chartParam->xData->GetCount();
				i = 0;
				while (i < colCount)
				{
					dataSheet->SetCellDouble(0, i + 1, dblStyle, dblValues[i]);
					i++;
				}
				break;
			}
			case Data::ChartPlotter::DataType::Integer:
			{
				if (intStyle == 0)
				{
					intStyle = wb->NewCellStyle(font10, Text::HAlignment::Left, Text::VAlignment::Center, CSTR("0")).Ptr();
				}
				UnsafeArray<Int32> intValues = NN<Data::ChartPlotter::Int32Data>::ConvertFrom(chartParam->xData)->GetData();
				colCount = chartParam->xData->GetCount();
				i = 0;
				while (i < colCount)
				{
					dataSheet->SetCellInt32(0, i + 1, intStyle, intValues[i]);
					i++;
				}
				break;
			}
			case Data::ChartPlotter::DataType::UInteger:
			{
				if (intStyle == 0)
				{
					intStyle = wb->NewCellStyle(font10, Text::HAlignment::Left, Text::VAlignment::Center, CSTR("0")).Ptr();
				}
				UnsafeArray<UInt32> intValues = NN<Data::ChartPlotter::UInt32Data>::ConvertFrom(chartParam->xData)->GetData();
				colCount = chartParam->xData->GetCount();
				i = 0;
				while (i < colCount)
				{
					dataSheet->SetCellInt64(0, i + 1, intStyle, intValues[i]);
					i++;
				}
				break;
			}
			case Data::ChartPlotter::DataType::None:
				colCount = 0;
				break;
			}
			i = 0;
			j = chart->GetChartCount();
			while (i < j)
			{
				if (chart->GetChart(i).SetTo(chartParam))
				{
					dataSheet->SetCellString(1 + i, 0, strStyle, chartParam->name);
					switch (chartParam->yData->GetType())
					{
					case Data::ChartPlotter::DataType::Time:
					{
						if (dateStyle == 0)
						{
							dateStyle = wb->NewCellStyle(font10, Text::HAlignment::Left, Text::VAlignment::Center, chart->GetTimeFormat()->ToCString()).Ptr();
						}
						UnsafeArray<Data::TimeInstant> dates = NN<Data::ChartPlotter::TimeData>::ConvertFrom(chartParam->yData)->GetData();
						colCount = chartParam->yData->GetCount();
						k = 0;
						while (k < colCount)
						{
							dataSheet->SetCellTS(i + 1, k + 1, dateStyle, Data::Timestamp(dates[k], Data::DateTimeUtil::GetLocalTzQhr()));
							k++;
						}
						break;
					}
					case Data::ChartPlotter::DataType::DOUBLE:
					{
						if (dblStyle == 0)
						{
							dblStyle = wb->NewCellStyle(font10, Text::HAlignment::Left, Text::VAlignment::Center, chart->GetDblFormat()->ToCString()).Ptr();
						}
						UnsafeArray<Double> dblValues = NN<Data::ChartPlotter::DoubleData>::ConvertFrom(chartParam->yData)->GetData();
						colCount = chartParam->yData->GetCount();
						k = 0;
						while (k < colCount)
						{
							dataSheet->SetCellDouble(i + 1, k + 1, dblStyle, dblValues[k]);
							k++;
						}
						break;
					}
					case Data::ChartPlotter::DataType::Integer:
					{
						if (intStyle == 0)
						{
							intStyle = wb->NewCellStyle(font10, Text::HAlignment::Left, Text::VAlignment::Center, CSTR("0")).Ptr();
						}
						UnsafeArray<Int32> intValues = NN<Data::ChartPlotter::Int32Data>::ConvertFrom(chartParam->yData)->GetData();
						colCount = chartParam->yData->GetCount();
						k = 0;
						while (k < colCount)
						{
							dataSheet->SetCellInt32(i + 1, k + 1, intStyle, intValues[k]);
							k++;
						}
						break;
					}
					case Data::ChartPlotter::DataType::UInteger:
					{
						if (intStyle == 0)
						{
							intStyle = wb->NewCellStyle(font10, Text::HAlignment::Left, Text::VAlignment::Center, CSTR("0")).Ptr();
						}
						UnsafeArray<UInt32> intValues = NN<Data::ChartPlotter::UInt32Data>::ConvertFrom(chartParam->yData)->GetData();
						colCount = chartParam->yData->GetCount();
						k = 0;
						while (k < colCount)
						{
							dataSheet->SetCellInt64(i + 1, k + 1, intStyle, intValues[k]);
							k++;
						}
						break;
					}
					case Data::ChartPlotter::DataType::None:
					default:
						colCount = 0;
						break;				
					}
					NN<Text::SpreadSheet::WorkbookDataSource> catSource;
					NEW_CLASSNN(catSource, Text::SpreadSheet::WorkbookDataSource(dataSheet, 0, 0, 1, colCount));
					NN<Text::SpreadSheet::WorkbookDataSource> valSource;
					NEW_CLASSNN(valSource, Text::SpreadSheet::WorkbookDataSource(dataSheet, i + 1, i + 1, 1, colCount));
					shChart->AddSeries(catSource, valSource, chartParam->name, false);
				}
				i++;
			}
		}
		else
		{

		}

		return wb;
	}
}

NN<Media::ImageList> Text::ReportBuilder::CreateVDoc(Int32 id, NN<Media::DrawEngine> deng)
{
	NN<Media::ImageList> doc;
	NN<Media::VectorGraph> g;
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	Media::PaperSize paperSize(Media::PaperSize::PT_A4);
	Double borderPx = Math::Unit::Distance::Convert(Math::Unit::Distance::DU_MILLIMETER, Math::Unit::Distance::DU_PIXEL, 10.0);;
	Double fontHeightPx = Math::Unit::Distance::Convert(Math::Unit::Distance::DU_MILLIMETER, Math::Unit::Distance::DU_PIXEL, 3.0);
	Double fontHeightPt = Math::Unit::Distance::Convert(Math::Unit::Distance::DU_MILLIMETER, Math::Unit::Distance::DU_POINT, 3.0);
	NN<Media::DrawFont> f;
	NN<Media::DrawBrush> b;
	NN<Media::DrawPen> p;
	Double headerW1;
	Double headerW2;
	Double headerW3;
	Double headerW4;
	Math::Size2DDbl sz;
	Double currY;
	Double nextY;
	UnsafeArray<TableCell> cols;
	NN<HeaderInfo> header;
	Bool lastRight;
	UIntOS i;
	UIntOS j;
	UIntOS k;
	UIntOS l;
	UIntOS m;
	UIntOS n;
	UnsafeArray<Double> colMinWidth;
	UnsafeArray<Double> colTotalWidth;
	UnsafeArray<Double> colPos;
	UnsafeArray<Double> colSize;
	UnsafeArray<Double> colCurrX;
	Int32 pageId = 0;
	RowType lastRowType;
	RowType currRowType;
	NN<Text::String> s;

	colMinWidth = MemAllocArr(Double, this->colCount);
	colTotalWidth = MemAllocArr(Double, this->colCount);
	colPos = MemAllocArr(Double, this->colCount);
	colSize = MemAllocArr(Double, this->colCount);
	colCurrX = MemAllocArr(Double, this->colCount);

	NN<Data::ArrayListNN<Text::ReportBuilder::ColIcon>> iconList;
	Data::FastStringMapNN<IconStatus> iconStatus;
	NN<IconStatus> iconSt;
	NN<Text::ReportBuilder::ColIcon> icon;
	NN<Media::DrawImage> dimg;

	lastRowType = RT_UNKNOWN;
	sptr = Text::StrInt32(sbuff, id);
	NEW_CLASSNN(doc, Media::ImageList(CSTRZP(sbuff, sptr)));
	doc->SetValueStr(Media::ImageList::ValueType::DocumentName, CSTRZP(sbuff, sptr));
	if (this->paperHori)
	{
		g = doc->AddGraph(0, deng, paperSize.GetHeightMM(), paperSize.GetWidthMM(), Math::Unit::Distance::DU_MILLIMETER);
	}
	else
	{
		g = doc->AddGraph(0, deng, paperSize.GetWidthMM(), paperSize.GetHeightMM(), Math::Unit::Distance::DU_MILLIMETER);
	}
	f = g->NewFontPt(this->fontName->ToCString(), fontHeightPt, Media::DrawEngine::DFS_NORMAL, 0);
	headerW1 = 0;
	headerW2 = 0;
	headerW3 = 0;
	headerW4 = 0;
	i = this->headers.GetCount();
	while (i-- > 0)
	{
		header = this->headers.GetItemNoCheck(i);
		if (header->isRight)
		{
			sz = g->GetTextSize(f, header->name->ToCString());
			if (sz.x > headerW3)
				headerW3 = sz.x;
			sz = g->GetTextSize(f, header->value->ToCString());
			if (sz.x > headerW4)
				headerW4 = sz.x;
		}
		else
		{
			sz = g->GetTextSize(f, header->name->ToCString());
			if (sz.x > headerW1)
				headerW1 = sz.x;
			sz = g->GetTextSize(f, header->value->ToCString());
			if (sz.x > headerW2)
				headerW2 = sz.x;
		}
	}
	i = this->preheaders.GetCount();
	while (i-- > 0)
	{
		header = this->preheaders.GetItemNoCheck(i);
		if (header->isRight)
		{
			sz = g->GetTextSize(f, header->name->ToCString());
			if (sz.x > headerW3)
				headerW3 = sz.x;
			sz = g->GetTextSize(f, header->value->ToCString());
			if (sz.x > headerW4)
				headerW4 = sz.x;
		}
		else
		{
			sz = g->GetTextSize(f, header->name->ToCString());
			if (sz.x > headerW1)
				headerW1 = sz.x;
			sz = g->GetTextSize(f, header->value->ToCString());
			if (sz.x > headerW2)
				headerW2 = sz.x;
		}
	}

	i = this->colCount;
	while (i-- > 0)
	{
		colMinWidth[i] = 0;
		colTotalWidth[i] = 0;
		colPos[i] = 0;
		colSize[i] = 0;
	}

	i = this->tableContent.GetCount();
	while (i-- > 0)
	{
		cols = this->tableContent.GetItemNoCheck(i);
		j = this->colCount;
		while (j-- > 0)
		{
			colCurrX[j] = 0;
			if (cols[j].val.SetTo(s))
			{
				sz = g->GetTextSize(f, s->ToCString());
				colCurrX[j] = sz.x;
			}
		}

		if (this->icons.GetItem(i).SetTo(iconList))
		{
			j = iconList->GetCount();
			while (j-- > 0)
			{
				icon = iconList->GetItemNoCheck(j);
				if (icon->fileName.SetTo(s))
				{
					if (!iconStatus.GetNN(s).SetTo(iconSt))
					{
						iconSt = MemAllocNN(IconStatus);
						iconSt->dimg = deng->LoadImage(s->ToCString());
						iconStatus.PutNN(s, iconSt);
					}

					if (iconSt->dimg.SetTo(dimg))
					{
						colCurrX[icon->col] += fontHeightPt / UIntOS2Double(dimg->GetHeight()) * UIntOS2Double(dimg->GetWidth());
					}
				}
			}
		}

		j = this->colCount;
		while (j-- > 0)
		{
			if (colTotalWidth[j] < colCurrX[j])
				colTotalWidth[j] = colCurrX[j];
		}
	}

	Double endY;
	Double totalColWidth;
	Double drawWidth;
	totalColWidth = 0;
	if (this->paperHori)
	{
		endY = g->GetHeight() - borderPx - fontHeightPx;
		drawWidth = g->GetWidth() - borderPx * 2.0;
	}
	else
	{
		endY = g->GetHeight() - borderPx - fontHeightPx;
		drawWidth = g->GetWidth() - borderPx * 2.0;
	}

	i = this->colCount;
	while (i-- > 0)
	{
		totalColWidth += colTotalWidth[i];
	}
	i = this->colCount;
	while (i-- > 0)
	{
		///////////////////////////
		colSize[i] = colTotalWidth[i] * drawWidth / totalColWidth;
	}

	colPos[0] = borderPx;
	i = 1;
	j = this->colCount;
	while (i < j)
	{
		colPos[i] = colPos[i - 1] + colSize[i - 1];
		i++;
	}
	g->DelFont(f);

	k = 0;
	l = this->tableContent.GetCount();
	while (k < l)
	{
		if (this->tableRowType.GetItem(k) != RT_HEADER)
			break;
		k++;
	}
	while (true)
	{
		f = g->NewFontPt(this->fontName->ToCString(), fontHeightPt, Media::DrawEngine::DFS_NORMAL, 0);
		b = g->NewBrushARGB(0xff000000);
		p = g->NewPenARGB(0xff000000, 0.2, nullptr, 0);

		lastRight = false;
		currY = borderPx;
		i = 0;
		j = this->preheaders.GetCount();
		while (i < j)
		{
			header = this->preheaders.GetItemNoCheck(i);
			if (header->isRight)
			{
				if (!lastRight && i > 0)
					currY -= fontHeightPx * 1.5;
				g->DrawString(Math::Coord2DDbl(borderPx + drawWidth - headerW4 - headerW3 - 0.5, currY), header->name, f, b);
				g->DrawString(Math::Coord2DDbl(borderPx + drawWidth - headerW4, currY), header->value, f, b);
				if (header->valueUnderline)
				{
					g->DrawLine(borderPx + drawWidth - headerW4, currY + fontHeightPx, borderPx + drawWidth, currY + fontHeightPx, p);
				}
			}
			else
			{
				g->DrawString(Math::Coord2DDbl(borderPx, currY), header->name, f, b);
				g->DrawString(Math::Coord2DDbl(borderPx + headerW1 + 0.5, currY), header->value, f, b);
				if (header->valueUnderline)
				{
					g->DrawLine(borderPx + headerW1 + 0.5, currY + fontHeightPx, borderPx + headerW1 + 0.5 + headerW2, currY + fontHeightPx, p);
				}
			}
			lastRight = header->isRight;

			currY += fontHeightPx * 1.5;
			i++;
		}

		g->DrawStringHAlign(Math::Coord2DDbl(borderPx, currY), borderPx + drawWidth, this->name->ToCString(), f, b, this->nameHAlign);
		currY += fontHeightPx * 2;
		lastRight = false;
		i = 0;
		j = this->headers.GetCount();
		while (i < j)
		{
			header = this->headers.GetItemNoCheck(i);
			if (header->isRight)
			{
				if (!lastRight && i > 0)
					currY -= fontHeightPx * 1.5;
				g->DrawString(Math::Coord2DDbl(borderPx + drawWidth - headerW4 - headerW3 - 0.5, currY), header->name, f, b);
				g->DrawString(Math::Coord2DDbl(borderPx + drawWidth - headerW4, currY), header->value, f, b);
				if (header->valueUnderline)
				{
					g->DrawLine(borderPx + drawWidth - headerW4, currY + fontHeightPx, borderPx + drawWidth, currY + fontHeightPx, p);
				}
			}
			else
			{
				g->DrawString(Math::Coord2DDbl(borderPx, currY), header->name, f, b);
				g->DrawString(Math::Coord2DDbl(borderPx + headerW1 + 0.5, currY), header->value, f, b);
				if (header->valueUnderline)
				{
					g->DrawLine(borderPx + headerW1 + 0.5, currY + fontHeightPx, borderPx + headerW1 + 0.5 + headerW2, currY + fontHeightPx, p);
				}
			}
			lastRight = header->isRight;

			currY += fontHeightPx * 1.5;
			i++;
		}
		currY += fontHeightPx * 2;

		if (l == 1 && this->chart.NotNull())
		{

		}
		else
		{
			Double nextX;
			m = 0;
			while (m < l)
			{
				if (this->tableRowType.GetItem(m) != RT_HEADER)
					break;
				nextY = currY + fontHeightPx * 1.5;
				cols = this->tableContent.GetItemNoCheck(m);
				if (this->tableBorders)
				{
					g->DrawLine(borderPx + drawWidth, currY, borderPx + drawWidth, nextY, p);
				}
				j = this->colCount;
				i = j;
				while (i-- > 0)
				{
					if (cols[i].val.SetTo(s) && s->Equals(this->ColumnMergeUp.v, this->ColumnMergeUp.leng))
					{
						if (this->tableBorders)
						{
							UnsafeArray<TableCell> cols2;
							n = m - 1;
							while (true)
							{
								cols2 = this->tableContent.GetItemNoCheck(n);
								if (cols2[i].val.SetTo(s) && s->Equals(this->ColumnMergeUp.v, this->ColumnMergeUp.leng))
									n--;
								else
									break;
							}
							if (!cols2[i].val.SetTo(s) || !s->Equals(this->ColumnMergeLeft.v, this->ColumnMergeLeft.leng))
							{
								g->DrawLine(colPos[i], currY, colPos[i], nextY, p);
							}
						}
					}
					else
					{
						if (i + 1 < j)
						{
							nextX = colPos[i + 1];
						}
						else
						{
							nextX = borderPx + drawWidth;
						}
						if (cols[i].val.SetTo(s) && s->Equals(this->ColumnMergeLeft.v, this->ColumnMergeLeft.leng))
						{
							while (i-- > 0)
							{
								if (!cols[i].val.SetTo(s) || !s->Equals(this->ColumnMergeLeft.v, this->ColumnMergeLeft.leng))
								{
									break;
								}
							}
						}
						if (this->tableBorders)
						{
							g->DrawLine(colPos[i], currY, nextX, currY, p);
							g->DrawLine(colPos[i], currY, colPos[i], nextY, p);
						}
						g->DrawStringHAlign(Math::Coord2DDbl(colPos[i], currY), nextX, Text::String::OrEmpty(cols[i].val)->ToCString(), f, b, cols[i].hAlign);
					}
				}
				m++;
				currY = nextY;
			}
			if (!this->tableBorders)
			{
				currY += 0.2;
				g->DrawLine(borderPx, currY, borderPx + drawWidth, currY, p);
			}
			if (currY > endY)
			{
				k = l;
			}
			while (k < l)
			{
				cols = this->tableContent.GetItemNoCheck(k);
				nextY = currY + fontHeightPx * 1.5;
				currRowType = this->tableRowType.GetItem(k);
				if (this->tableBorders)
				{
					g->DrawLine(borderPx + drawWidth, currY, borderPx + drawWidth, nextY, p);
				}
				else if (lastRowType == RT_CONTENT && currRowType == RT_SUMMARY)
				{
					g->DrawLine(borderPx, currY, borderPx + drawWidth, currY, p);
				}

				j = this->colCount;
				i = j;
				while (i-- > 0)
				{
					if (cols[i].val.SetTo(s))
					{
						if (s->Equals(this->ColumnMergeUp.v, this->ColumnMergeUp.leng))
						{
							if (this->tableBorders)
							{
								UnsafeArray<TableCell> cols2;
								n = m - 1;
								while (true)
								{
									cols2 = this->tableContent.GetItemNoCheck(n);
									if (cols2[i].val.SetTo(s) && s->Equals(this->ColumnMergeUp.v, this->ColumnMergeUp.leng))
										n--;
									else
										break;
								}
								if (!cols2[i].val.SetTo(s) || !s->Equals(this->ColumnMergeLeft.v, this->ColumnMergeLeft.leng))
								{
									g->DrawLine(colPos[i], currY, colPos[i], nextY, p);
								}
							}
						}
						else
						{
							if (i + 1 < j)
							{
								nextX = colPos[i + 1];
							}
							else
							{
								nextX = borderPx + drawWidth;
							}
							if (cols[i].val.SetTo(s) && s->Equals(this->ColumnMergeLeft.v, this->ColumnMergeLeft.leng))
							{
								while (i-- > 0)
								{
									if (!cols[i].val.SetTo(s) || !s->Equals(this->ColumnMergeLeft.v, this->ColumnMergeLeft.leng))
									{
										break;
									}
								}
							}
							if (this->tableBorders)
							{
								g->DrawLine(colPos[i], currY, nextX, currY, p);
								g->DrawLine(colPos[i], currY, colPos[i], nextY, p);
							}
							g->DrawStringHAlign(Math::Coord2DDbl(colPos[i], currY), nextX, Text::String::OrEmpty(cols[i].val)->ToCString(), f, b, cols[i].hAlign);
						}
					}
				}

				if (this->icons.GetItem(k).SetTo(iconList))
				{
					i = 0;
					j = this->colCount;
					while (i < j)
					{
						if (cols[i].val.SetTo(s))
						{
							sz = g->GetTextSize(f, s->ToCString());
							colCurrX[i] = colPos[i] + sz.x;
						}
						else
						{
							colCurrX[i] = colPos[i];
						}
						i++;
					}

					i = 0;
					j = iconList->GetCount();
					while (i < j)
					{
						icon = iconList->GetItemNoCheck(i);
						if (icon->fileName.SetTo(s))
						{
							NN<Media::DrawImage> dimg;
							if (iconStatus.GetNN(s).SetTo(iconSt) && iconSt->dimg.SetTo(dimg))
							{
								Double w = fontHeightPx * UIntOS2Double(dimg->GetWidth()) / UIntOS2Double(dimg->GetHeight());
								Double dpi = UIntOS2Double(dimg->GetHeight()) / Math::Unit::Distance::Convert(Math::Unit::Distance::DU_PIXEL, Math::Unit::Distance::DU_INCH, fontHeightPx);
								dimg->SetHDPI(dpi);
								dimg->SetVDPI(dpi);
								g->DrawImagePt(dimg, Math::Coord2DDbl(colCurrX[icon->col], currY));
								colCurrX[icon->col] += w;
							}
						}
						i++;
					}
				}

				currY = nextY;
				lastRowType = currRowType;
				k++;

				if (currY >= endY)
				{
					break;
				}
			}
			if (this->tableBorders)
			{
				g->DrawLine(borderPx, currY, borderPx + drawWidth, currY, p);
			}
			pageId++;
			sptr = Text::StrInt32(sbuff, pageId);
			sz = g->GetTextSize(f, CSTRZP(sbuff, sptr));
			g->DrawString(Math::Coord2DDbl(borderPx + (drawWidth - sz.x) * 0.5, Math::Unit::Distance::Convert(Math::Unit::Distance::DU_MILLIMETER, Math::Unit::Distance::DU_PIXEL, paperSize.GetHeightMM()) - borderPx), CSTRZP(sbuff, sptr), f, b);
		}

		g->DelFont(f);
		g->DelBrush(b);
		g->DelPen(p);

		Double paperWidthMM;
		Double paperHeightMM;
		if (this->paperHori)
		{
			paperWidthMM = paperSize.GetHeightMM();
			paperHeightMM = paperSize.GetWidthMM();
		}
		else
		{
			paperWidthMM = paperSize.GetWidthMM();
			paperHeightMM = paperSize.GetHeightMM();
		}
		if (k >= l)
		{
			NN<Data::ChartPlotter> chart;
			if (this->chart.SetTo(chart))
			{
				chart->Plot(g, borderPx, currY, drawWidth, Math::Unit::Distance::Convert(Math::Unit::Distance::DU_MILLIMETER, Math::Unit::Distance::DU_PIXEL, paperHeightMM) - borderPx - currY);
			}
			break;
		}
		g = doc->AddGraph(0, deng, paperWidthMM, paperHeightMM, Math::Unit::Distance::DU_MILLIMETER);
		lastRowType = RT_UNKNOWN;
	}
	MemFreeArr(colMinWidth);
	MemFreeArr(colTotalWidth);
	MemFreeArr(colPos);
	MemFreeArr(colSize);
	MemFreeArr(colCurrX);

	NN<Media::DrawImage> img;
	i = iconStatus.GetCount();
	while (i-- > 0)
	{
		iconSt = iconStatus.GetItemNoCheck(i);
		if (iconSt->dimg.SetTo(img))
		{
			deng->DeleteImage(img);
		}
		MemFreeNN(iconSt);
	}
	return doc;
}
