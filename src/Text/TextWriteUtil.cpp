#include "Stdafx.h"
#include "Text/JSText.h"
#include "Text/StringTool.h"
#include "Text/TextWriteUtil.h"

void Text::TextWriteUtil::WriteString(NN<Text::StyledTextWriter> writer, NN<Text::String> s)
{
	NN<Text::String> nns = Text::JSText::ToNewJSText(s->v);
	writer->SetTextColor(Text::StandardColor::Blue);
	writer->Write(nns->ToCString());
	writer->ResetTextColor();
	nns->Release();
}

void Text::TextWriteUtil::WriteArrayRange(NN<Text::StyledTextWriter> writer, NN<Data::ArrayListStringNN> arr, UIntOS startIndex, UIntOS endIndex)
{
	writer->WriteChar('[');
	if (endIndex > arr->GetCount())
	{
		endIndex = arr->GetCount();
	}
	if (startIndex < endIndex)
	{
		WriteString(writer, arr->GetItemNoCheck(startIndex));
		startIndex++;
		while (startIndex < endIndex)
		{
			writer->Write(CSTR(", "));
			WriteString(writer, arr->GetItemNoCheck(startIndex));
			startIndex++;
		}
	}
	writer->WriteChar(']');
}

void Text::TextWriteUtil::WriteArrayUOSRange(NN<Text::StyledTextWriter> writer, NN<Data::ArrayListNative<UIntOS>> arr, UIntOS startIndex, UIntOS endIndex)
{
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	writer->WriteChar('[');
	if (endIndex > arr->GetCount())
	{
		endIndex = arr->GetCount();
	}
	if (startIndex < endIndex)
	{
		sptr = Text::StrUIntOS(sbuff, arr->GetItem(startIndex));
		writer->SetTextColor(Text::StandardColor::Magenta);
		writer->Write(CSTRZP(sbuff, sptr));
		writer->ResetTextColor();
		startIndex++;
		while (startIndex < endIndex)
		{
			writer->Write(CSTR(", "));
			sptr = Text::StrUIntOS(sbuff, arr->GetItem(startIndex));
			writer->SetTextColor(Text::StandardColor::Magenta);
			writer->Write(CSTRZP(sbuff, sptr));
			writer->ResetTextColor();
			startIndex++;
		}
	}
	writer->WriteChar(']');
}

void Text::TextWriteUtil::WriteArray(NN<Text::StyledTextWriter> writer, NN<Data::ArrayListStringNN> arr)
{
	WriteArrayRange(writer, arr, 0, arr->GetCount());
}

void Text::TextWriteUtil::WriteArrayUOS(NN<Text::StyledTextWriter> writer, NN<Data::ArrayListNative<UIntOS>> arr)
{
	WriteArrayUOSRange(writer, arr, 0, arr->GetCount());
}

void Text::TextWriteUtil::WriteTableData(NN<Text::StyledTextWriter> writer, NN<Data::TableData> data)
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	NN<DB::DBReader> r;
	if (!data->GetTableData().SetTo(r))
	{
		writer->SetTextColor(Text::StandardColor::Red);
		writer->WriteLine(CSTR("Error in reading TableData"));
		writer->ResetTextColor();
		return;
	}
	Math::Size2D<UIntOS> thisSize;
	UIntOS colCnt = r->ColCount();
	UnsafeArray<UIntOS> maxW = MemAllocArr(UIntOS, colCnt);
	UIntOS i;
	NN<Text::String> s;
	i = 0;
	while (i < colCnt)
	{
		if (r->GetName(i, sbuff).SetTo(sptr))
		{
			thisSize = Text::StringTool::GetMonospaceSize(sbuff);
			maxW[i] = thisSize.GetWidth();
		}
		else
		{
			maxW[i] = 6;
		}
		i++;
	}
	while (r->ReadNext())
	{
		i = 0;
		while (i < colCnt)
		{
			if (r->GetNewStr(i).SetTo(s))
			{
				thisSize = Text::StringTool::GetMonospaceSize(s->v);
				s->Release();
			}
			else
			{
				thisSize = {6, 1};
			}
			if (thisSize.GetWidth() > maxW[i])
			{
				maxW[i] = thisSize.GetWidth();
			}
			i++;
		}
	}
	data->CloseReader(r);

	if (!data->GetTableData().SetTo(r))
	{
		writer->SetTextColor(Text::StandardColor::Red);
		writer->WriteLine(CSTR("Error in reading TableData"));
		writer->ResetTextColor();
		MemFreeArr(maxW);
		return;
	}

	Bool hasMoreLine;
	Bool thisMoreLine;
	UIntOS j;
	UnsafeArray<Optional<Text::String>> valArr = MemAllocArr(Optional<Text::String>, colCnt);
	UnsafeArray<Text::PString> sArr = MemAllocArr(Text::PString, colCnt);
	hasMoreLine = false;
	i = 0;
	while (i < colCnt)
	{
		if (i > 0)
			writer->WriteChar('|');
		if (r->GetName(i, sbuff).SetTo(sptr))
		{
			valArr[i] = s = Text::String::NewP(sbuff, sptr);
			writer->SetTextColor(Text::StandardColor::ConsoleDarkGreen);
			sArr[i] = s.Ptr()[0];
			thisMoreLine = WriteColumnLine(writer, sArr[i], maxW[i]);
			writer->ResetTextColor();
			if (thisMoreLine)
				hasMoreLine = true;
			else
			{
				s->Release();
				valArr[i] = nullptr;
			}
		}
		else
		{
			writer->SetTextColor(Text::StandardColor::DarkGray);
			writer->Write(CSTR("(null)"));
			j = 6;
			while (j < maxW[i])
			{
				writer->WriteChar(' ');
				j++;
			}
			writer->ResetTextColor();
			valArr[i] = nullptr;
		}
		i++;
	}
	writer->WriteLine();
	while (hasMoreLine)
	{
		hasMoreLine = false;
		if (i > 0)
			writer->WriteChar('|');
		if (valArr[i].SetTo(s))
		{
			writer->SetTextColor(Text::StandardColor::ConsoleDarkGreen);
			thisMoreLine = WriteColumnLine(writer, sArr[i], maxW[i]);
			writer->ResetTextColor();
			if (thisMoreLine)
				hasMoreLine = true;
			else
			{
				s->Release();
				valArr[i] = nullptr;
			}
		}
		else
		{
			j = 0;
			while (j < maxW[i])
			{
				writer->WriteChar(' ');
				j++;
			}
		}
	}
	i = 0;
	while (i < colCnt)
	{
		if (i > 0)
			writer->WriteChar('+');
		j = 0;
		while (j < maxW[i])
		{
			writer->WriteChar('-');
			j++;
		}
		i++;
	}
	writer->WriteLine();
	while (r->ReadNext())
	{
		hasMoreLine = false;
		i = 0;
		while (i < colCnt)
		{
			if (i > 0)
				writer->WriteChar('|');
			if (r->GetNewStr(i).SetTo(s))
			{
				valArr[i] = s;
				writer->SetTextColor(Text::StandardColor::Yellow);
				sArr[i] = s.Ptr()[0];
				thisMoreLine = WriteColumnLine(writer, sArr[i], maxW[i]);
				writer->ResetTextColor();
				if (thisMoreLine)
					hasMoreLine = true;
				else
				{
					s->Release();
					valArr[i] = nullptr;
				}
			}
			else
			{
				writer->SetTextColor(Text::StandardColor::DarkGray);
				writer->Write(CSTR("(null)"));
				j = 6;
				while (j < maxW[i])
				{
					writer->WriteChar(' ');
					j++;
				}
				writer->ResetTextColor();
				valArr[i] = nullptr;
			}
			i++;
		}
		writer->WriteLine();
		while (hasMoreLine)
		{
			hasMoreLine = false;
			if (i > 0)
				writer->WriteChar('|');
			if (valArr[i].SetTo(s))
			{
				writer->SetTextColor(Text::StandardColor::ConsoleDarkGreen);
				thisMoreLine = WriteColumnLine(writer, sArr[i], maxW[i]);
				writer->ResetTextColor();
				if (thisMoreLine)
					hasMoreLine = true;
				else
				{
					s->Release();
					valArr[i] = nullptr;
				}
			}
			else
			{
				j = 0;
				while (j < maxW[i])
				{
					writer->WriteChar(' ');
					j++;
				}
			}
		}		
	}
	data->CloseReader(r);
	MemFreeArr(valArr);
	MemFreeArr(sArr);
	MemFreeArr(maxW);
}

void Text::TextWriteUtil::WriteTableDataPart(NN<Text::StyledTextWriter> writer, NN<Data::TableData> data, UIntOS nTop, UIntOS nBottom)
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	NN<DB::DBReader> r;
	UIntOS rowCnt = 0;
	UIntOS currRow;
	if (!data->GetTableData().SetTo(r))
	{
		writer->SetTextColor(Text::StandardColor::Red);
		writer->WriteLine(CSTR("Error in reading TableData"));
		writer->ResetTextColor();
		return;
	}
	while (r->ReadNext())
	{
		rowCnt++;
	}	
	data->CloseReader(r);
	if (rowCnt <= nTop + nBottom)
	{
		WriteTableData(writer, data);
		return;
	}

	if (!data->GetTableData().SetTo(r))
	{
		writer->SetTextColor(Text::StandardColor::Red);
		writer->WriteLine(CSTR("Error in reading TableData"));
		writer->ResetTextColor();
		return;
	}
	Math::Size2D<UIntOS> thisSize;
	UIntOS colCnt = r->ColCount();
	UnsafeArray<UIntOS> maxW = MemAllocArr(UIntOS, colCnt);
	UIntOS i;
	NN<Text::String> s;
	i = 0;
	while (i < colCnt)
	{
		if (r->GetName(i, sbuff).SetTo(sptr))
		{
			thisSize = Text::StringTool::GetMonospaceSize(sbuff);
			maxW[i] = thisSize.GetWidth();
		}
		else
		{
			maxW[i] = 6;
		}
		i++;
	}
	currRow = 0;
	while (r->ReadNext())
	{
		if (currRow < nTop || currRow >= rowCnt - nBottom)
		{
			i = 0;
			while (i < colCnt)
			{
				if (r->GetNewStr(i).SetTo(s))
				{
					thisSize = Text::StringTool::GetMonospaceSize(s->v);
					s->Release();
				}
				else
				{
					thisSize = {6, 1};
				}
				if (thisSize.GetWidth() > maxW[i])
				{
					maxW[i] = thisSize.GetWidth();
				}
				i++;
			}
		}
		currRow++;
	}
	data->CloseReader(r);

	if (!data->GetTableData().SetTo(r))
	{
		writer->SetTextColor(Text::StandardColor::Red);
		writer->WriteLine(CSTR("Error in reading TableData"));
		writer->ResetTextColor();
		MemFreeArr(maxW);
		return;
	}

	Bool hasMoreLine;
	Bool thisMoreLine;
	UIntOS j;
	UnsafeArray<Optional<Text::String>> valArr = MemAllocArr(Optional<Text::String>, colCnt);
	UnsafeArray<Text::PString> sArr = MemAllocArr(Text::PString, colCnt);
	hasMoreLine = false;
	i = 0;
	while (i < colCnt)
	{
		if (i > 0)
			writer->WriteChar('|');
		if (r->GetName(i, sbuff).SetTo(sptr))
		{
			valArr[i] = s = Text::String::NewP(sbuff, sptr);
			writer->SetTextColor(Text::StandardColor::ConsoleDarkGreen);
			sArr[i] = s.Ptr()[0];
			thisMoreLine = WriteColumnLine(writer, sArr[i], maxW[i]);
			writer->ResetTextColor();
			if (thisMoreLine)
				hasMoreLine = true;
			else
			{
				s->Release();
				valArr[i] = nullptr;
			}
		}
		else
		{
			writer->SetTextColor(Text::StandardColor::DarkGray);
			writer->Write(CSTR("(null)"));
			j = 6;
			while (j < maxW[i])
			{
				writer->WriteChar(' ');
				j++;
			}
			writer->ResetTextColor();
			valArr[i] = nullptr;
		}
		i++;
	}
	writer->WriteLine();
	while (hasMoreLine)
	{
		hasMoreLine = false;
		if (i > 0)
			writer->WriteChar('|');
		if (valArr[i].SetTo(s))
		{
			writer->SetTextColor(Text::StandardColor::ConsoleDarkGreen);
			thisMoreLine = WriteColumnLine(writer, sArr[i], maxW[i]);
			writer->ResetTextColor();
			if (thisMoreLine)
				hasMoreLine = true;
			else
			{
				s->Release();
				valArr[i] = nullptr;
			}
		}
		else
		{
			j = 0;
			while (j < maxW[i])
			{
				writer->WriteChar(' ');
				j++;
			}
		}
	}
	i = 0;
	while (i < colCnt)
	{
		if (i > 0)
			writer->WriteChar('+');
		j = 0;
		while (j < maxW[i])
		{
			writer->WriteChar('-');
			j++;
		}
		i++;
	}
	writer->WriteLine();
	currRow = 0;
	while (r->ReadNext())
	{
		if (currRow < nTop || currRow >= rowCnt - nBottom)
		{
			hasMoreLine = false;
			i = 0;
			while (i < colCnt)
			{
				if (i > 0)
					writer->WriteChar('|');
				if (r->GetNewStr(i).SetTo(s))
				{
					valArr[i] = s;
					writer->SetTextColor(Text::StandardColor::Yellow);
					sArr[i] = s.Ptr()[0];
					thisMoreLine = WriteColumnLine(writer, sArr[i], maxW[i]);
					writer->ResetTextColor();
					if (thisMoreLine)
						hasMoreLine = true;
					else
					{
						s->Release();
						valArr[i] = nullptr;
					}
				}
				else
				{
					writer->SetTextColor(Text::StandardColor::DarkGray);
					writer->Write(CSTR("(null)"));
					j = 6;
					while (j < maxW[i])
					{
						writer->WriteChar(' ');
						j++;
					}
					writer->ResetTextColor();
					valArr[i] = nullptr;
				}
				i++;
			}
			writer->WriteLine();
			while (hasMoreLine)
			{
				hasMoreLine = false;
				if (i > 0)
					writer->WriteChar('|');
				if (valArr[i].SetTo(s))
				{
					writer->SetTextColor(Text::StandardColor::ConsoleDarkGreen);
					thisMoreLine = WriteColumnLine(writer, sArr[i], maxW[i]);
					writer->ResetTextColor();
					if (thisMoreLine)
						hasMoreLine = true;
					else
					{
						s->Release();
						valArr[i] = nullptr;
					}
				}
				else
				{
					j = 0;
					while (j < maxW[i])
					{
						writer->WriteChar(' ');
						j++;
					}
				}
			}
		}
		currRow++;
		if (currRow == nTop || (nTop == 0 && currRow == 1))
		{
			i = 0;
			while (i < colCnt)
			{
				if (i > 0)
					writer->WriteChar(' ');
				if (maxW[i] < 3)
				{
					j = 0;
					while (j < maxW[i])
					{
						writer->WriteChar(' ');
						j++;
					}
				}
				else
				{
					j = (maxW[i] - 3) >> 1;
					while (j-- > 0)
					{
						writer->WriteChar(' ');
					}
					writer->Write(CSTR("..."));
					j = ((maxW[i] - 3) >> 1) + 3;
					while (j < maxW[i])
					{
						writer->WriteChar(' ');
						j++;
					}
				}
				i++;
			}
			writer->WriteLine();
		}
	}
	data->CloseReader(r);
	MemFreeArr(valArr);
	MemFreeArr(sArr);
	MemFreeArr(maxW);
}

Bool Text::TextWriteUtil::WriteColumnLine(NN<Text::StyledTextWriter> writer, NN<Text::PString> column, UIntOS colSize)
{
	Text::PString sarr[2];
	UIntOS n = Text::StrSplitLineP(sarr, 2, column.Ptr()[0]);
	Math::Size2D<UIntOS> size = Text::StringTool::GetMonospaceSize(sarr[0].v);
	writer->Write(sarr[0].ToCString());
	UIntOS i = size.GetWidth();
	while (i < colSize)
	{
		writer->WriteChar(' ');
		i++;
	}
	if (n == 2)
	{
		column->v = sarr[1].v;
		column->leng = sarr[1].leng;
		return true;
	}
	return false;
}
