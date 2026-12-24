#include "Stdafx.h"
#include "Data/ByteBuffer.h"
#include "Math/Math_C.h"
#include "Text/CharUtil.h"
#include "Text/MyString.h"
#include "Text/MyStringW.h"
#include "UI/GUIHexFileView.h"

UI::GUIHexFileView::GUIHexFileView(NN<UI::GUICore> ui, NN<UI::GUIClientControl> parent, NN<Media::DrawEngine> deng, Optional<Media::ColorSess> colorSess) : UI::GUITextView(ui, parent, deng, colorSess)
{
	this->fs = nullptr;
	this->fd = nullptr;
	this->analyse = nullptr;
	this->frame = nullptr;
	this->fileSize = 0;
	this->currOfst = 0;
	if ((this->txtColor & 0x808080) == 0x808080)
	{
		this->frameColor = 0xff808060;
		this->fieldColor = 0xff652b2b;
	}
	else
	{
		this->frameColor = 0xffdedf9a;
		this->fieldColor = 0xffdf9abd;
	}
	this->SetScrollHRange(0, 0);
}

UI::GUIHexFileView::~GUIHexFileView()
{
	this->fs.Delete();
	this->fd.Delete();
	this->analyse.Delete();
	this->frame.Delete();
}

void UI::GUIHexFileView::EventLineUp()
{
	if (this->currOfst >= 16)
	{
		this->GoToOffset(this->currOfst - 16);
	}
}

void UI::GUIHexFileView::EventLineDown()
{
	if (this->currOfst + 16 < this->fileSize)
	{
		this->GoToOffset(this->currOfst + 16);
	}
	else
	{
		this->EventEnd();
	}
}

void UI::GUIHexFileView::EventPageUp()
{
	if (this->currOfst >= this->pageLineCnt * 16)
	{
		this->GoToOffset(this->currOfst - (this->pageLineCnt * 16));
	}
	else
	{
		this->GoToOffset(this->currOfst & 15);
	}
}

void UI::GUIHexFileView::EventPageDown()
{
	if (this->currOfst + this->pageLineCnt * 16 < this->fileSize)
	{
		this->GoToOffset(this->currOfst + (this->pageLineCnt * 16));
	}
	else
	{
		this->EventEnd();
	}
}

void UI::GUIHexFileView::EventLeft()
{
	if (this->currOfst > 0)
	{
		this->GoToOffset(this->currOfst - 1);
	}
}

void UI::GUIHexFileView::EventRight()
{
	if (this->currOfst < this->fileSize - 1)
	{
		this->GoToOffset(this->currOfst + 1);
	}
}

void UI::GUIHexFileView::EventHome()
{
	this->GoToOffset(0);
}

void UI::GUIHexFileView::EventEnd()
{
	if (this->fileSize > 0)
	{
		this->GoToOffset(this->fileSize - 1);
	}
}

void UI::GUIHexFileView::EventLineBegin()
{
	UInt64 currOfst = this->currOfst >> 4;
	currOfst = (currOfst << 4);
	this->GoToOffset(currOfst);
}

void UI::GUIHexFileView::EventLineEnd()
{
	if (this->fileSize > 0)
	{
		UInt64 currOfst = this->currOfst >> 4;
		currOfst = (currOfst << 4) + 15;
		if (currOfst >= this->fileSize)
		{
			currOfst = this->fileSize - 1;
		}
		this->GoToOffset(currOfst);
	}
}

void UI::GUIHexFileView::EventCopy()
{

}

void UI::GUIHexFileView::EventMouseDown(IntOS scnX, IntOS scnY, MouseButton btn)
{
	if (btn == MouseButton::Left)
	{
		UInt64 ofst;
		this->GetTextPos(IntOS2Double(scnX), IntOS2Double(scnY), &ofst);
		this->GoToOffset(ofst);
	}
}

void UI::GUIHexFileView::EventMouseUp(IntOS scnX, IntOS scnY, MouseButton btn)
{

}

void UI::GUIHexFileView::EventMouseMove(IntOS scnX, IntOS scnY)
{

}

void UI::GUIHexFileView::EventTimerTick()
{
	NN<IO::FileStream> fs;
	if (this->fs.SetTo(fs))
	{
		UInt64 fileLen = fs->GetLength();
		if (fileLen != this->fileSize)
		{
			this->fileSize = fileLen;
			this->SetScrollVRange(0, (UIntOS)(this->fileSize >> 4));
			this->Redraw();
		}
	}
}

void UI::GUIHexFileView::DrawImage(NN<Media::DrawImage> dimg)
{
	NN<Media::DrawBrush> b = dimg->NewBrushARGB(this->bgColor);
	dimg->DrawRect(Math::Coord2DDbl(0, 0), dimg->GetSize(), nullptr, b);
	dimg->DelBrush(b);
	IntOS vPos = this->GetScrollVPos();
	if (this->fileSize > 0)
	{
		UTF8Char sbuff[17];
		UTF8Char sbuff2[2];
		UnsafeArray<UTF8Char> sptr;
		UInt64 currOfst = ((UInt64)(UIntOS)vPos) * 16;
		Optional<Media::DrawFont> f = this->CreateDrawFont(dimg);
		NN<Media::DrawFont> fnt;
		NN<Media::DrawBrush> lineNumBrush = dimg->NewBrushARGB(this->lineNumColor);
		NN<Media::DrawBrush> textBrush = dimg->NewBrushARGB(this->txtColor);
		NN<Media::DrawBrush> selBrush = dimg->NewBrushARGB(this->selColor);
		NN<Media::DrawBrush> selTextBrush = dimg->NewBrushARGB(this->selTextColor);
		NN<Media::DrawBrush> frameBrush = dimg->NewBrushARGB(this->frameColor);
		NN<Media::DrawBrush> fieldBrush = dimg->NewBrushARGB(this->fieldColor);
		Math::Coord2DDbl currPos = Math::Coord2DDbl(0, 0);
		Double hHeight = this->pageLineHeight * 0.5;
		Double dHeight = UIntOS2Double(dimg->GetHeight());
		UIntOS i;
		UIntOS j;
		UTF8Char c;
		UTF32Char wc;
		Data::ByteArray currPtr;
		UIntOS k;
		UIntOS readBuffSize = (this->pageLineCnt + 1) * 16;
		UnsafeArray<const UTF8Char> textPtr;
		UnsafeArray<const UTF8Char> textPtr2;
		UIntOS textSkip;
		UInt64 drawOfst;
		Optional<const IO::FileAnalyse::FrameDetail::FieldInfo> fieldInfo = nullptr;
		NN<const IO::FileAnalyse::FrameDetail::FieldInfo> nnfieldInfo;
		NN<IO::FileAnalyse::FrameDetail> frame;
		if (this->frame.SetTo(frame))
		{
			Data::ArrayListNN<const IO::FileAnalyse::FrameDetail::FieldInfo> fieldList;
			frame->GetFieldInfos(this->currOfst, fieldList);
			if (fieldList.GetCount() > 0)
			{
				fieldInfo = fieldList.GetItem(0);
			}
		}
		Data::ByteBuffer readBuff(readBuffSize + 1);
		readBuffSize = this->GetFileData(currOfst, readBuffSize, readBuff);
		currPtr = readBuff;
		readBuff[readBuffSize] = 0;
		k = 0;
		textSkip = 0;

		while (currOfst < this->fileSize && currPos.y < dHeight)
		{
			currPos.x = 0;
			i = 0;
			if (this->fileSize < 0x100000000)
			{
				Text::StrHexVal32(sbuff, (UInt32)currOfst);
			}
			else
			{
				Text::StrHexVal64(sbuff, currOfst);
			}
			if (f.SetTo(fnt))
			{
				while (true)
				{
					c = sbuff[i];
					if (c == 0)
					{
						break;
					}
					sbuff2[0] = c;
					sbuff2[1] = 0;
					dimg->DrawString(currPos, {sbuff2, 1}, fnt, lineNumBrush);
					currPos.x += hHeight;
					i++;
				}
			}
			currPos.x += hHeight;

			if (readBuffSize >= 16)
			{
				k = 16;
			}
			else
			{
				k = readBuffSize;
			}
			readBuffSize -= k;
			textPtr = currPtr.Arr().Ptr();
			j = 0;
			while (j < k)
			{
				drawOfst = currOfst + j;
				if (this->frame.SetTo(frame) && (drawOfst >= frame->GetOffset()) && (drawOfst < frame->GetOffset() + frame->GetSize()))
				{
					if (j + 1 == k || (drawOfst + 1 == frame->GetOffset() + frame->GetSize()))
					{
						dimg->DrawRect(currPos, Math::Size2DDbl(this->pageLineHeight, this->pageLineHeight), nullptr, frameBrush);
					}
					else
					{
						dimg->DrawRect(currPos, Math::Size2DDbl(this->pageLineHeight * 1.5, this->pageLineHeight), nullptr, frameBrush);
					}
					if (fieldInfo.SetTo(nnfieldInfo) && drawOfst >= frame->GetOffset() + nnfieldInfo->ofst && drawOfst < frame->GetOffset() + nnfieldInfo->ofst + nnfieldInfo->size)
					{
						if (j + 1 == k || drawOfst + 1 == frame->GetOffset() + nnfieldInfo->ofst + nnfieldInfo->size)
						{
							dimg->DrawRect(currPos, Math::Size2DDbl(this->pageLineHeight, this->pageLineHeight), nullptr, fieldBrush);
						}
						else
						{
							dimg->DrawRect(currPos, Math::Size2DDbl(this->pageLineHeight * 1.5, this->pageLineHeight), nullptr, fieldBrush);
						}
					}
				}
				NN<Media::DrawBrush> tBrush = textBrush;
				if (this->currOfst == drawOfst)
				{
					dimg->DrawRect(currPos, Math::Size2DDbl(this->pageLineHeight, this->pageLineHeight), nullptr, selBrush);
					tBrush = selTextBrush;
				}
				Text::StrHexByte(sbuff, *currPtr++);
				if (f.SetTo(fnt))
				{
					sbuff2[0] = sbuff[0];
					sbuff2[1] = 0;
					dimg->DrawString(currPos, {sbuff2, 1}, fnt, tBrush);
					currPos.x += hHeight;
					sbuff2[0] = sbuff[1];
					sbuff2[1] = 0;
					dimg->DrawString(currPos, {sbuff2, 1}, fnt, tBrush);
					currPos.x += hHeight * 2;
				}
				else
				{
					currPos.x += hHeight * 3;
				}
				j++;
			}

			if (k < 16)
			{
				currPos.x += hHeight * 3 * UIntOS2Double(16 - k);
			}
			j = textSkip;
			if (textSkip > 0)
			{
				currPos.x += hHeight * UIntOS2Double(textSkip);
				textPtr += textSkip;
				textSkip = 0;
			}
			if (f.SetTo(fnt))
			{
				while (j < k)
				{
					if (Text::CharUtil::UTF8CharValid(textPtr))
					{
						textPtr2 = Text::StrReadChar(textPtr, wc);
						if (wc < 32)
						{
							dimg->DrawString(currPos, CSTR("."), fnt, textBrush);
						}
						else
						{
							sptr = Text::StrWriteChar(sbuff, wc);
							*sptr = 0;
							dimg->DrawString(currPos, CSTRZP(sbuff, sptr), fnt, textBrush);
						}
						currPos.x += hHeight * IntOS2Double(textPtr2 - textPtr);
						j += (UIntOS)(textPtr2 - textPtr);
						textPtr = textPtr2;
					}
					else
					{
						dimg->DrawString(currPos, CSTR("."), fnt, textBrush);
						textPtr++;
						currPos.x += hHeight;
						j++;
					}
				}
			}
			if (j > k)
			{
				textSkip = j - k;
			}

			currOfst += 16;
			currPos.y += this->pageLineHeight;
		}
		dimg->DelBrush(fieldBrush);
		dimg->DelBrush(frameBrush);
		dimg->DelBrush(selBrush);
		dimg->DelBrush(selTextBrush);
		dimg->DelBrush(textBrush);
		dimg->DelBrush(lineNumBrush);
		if (f.SetTo(fnt))
			dimg->DelFont(fnt);
	}
}

void UI::GUIHexFileView::UpdateCaretPos()
{
	IntOS posV = this->GetScrollVPos();
	Double currY = this->pageLineHeight * IntOS2Double((IntOS)(this->currOfst >> 4) - posV);
	Double currX;
	UIntOS charCnt;
	if (this->fileSize < 0x100000000)
	{
		charCnt = 9;
	}
	else
	{
		charCnt = 17;
	}
	charCnt += (UIntOS)(this->currOfst & 15) * 3;
	currX = UIntOS2Double(charCnt) * this->pageLineHeight * 0.5;
	this->SetCaretPos(Double2IntOS(currX), Double2IntOS(currY));
}

Bool UI::GUIHexFileView::LoadFile(Text::CStringNZ fileName, Bool dynamicSize)
{
	if (dynamicSize)
	{
		NN<IO::FileStream> fs;
		NEW_CLASSNN(fs, IO::FileStream(fileName, IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal));
		if (fs->IsError())
		{
			fs.Delete();
			return false;
		}
		this->analyse.Delete();
		this->fs.Delete();
		this->fd.Delete();
		this->frame.Delete();
		this->fs = fs;
		this->fileSize = 0;
		this->currOfst = 0;
	}
	else
	{
		NN<IO::StmData::FileData> fd;
		NEW_CLASSNN(fd, IO::StmData::FileData(fileName, false));
		if (fd->IsError())
		{
			fd.Delete();
			return false;
		}
		this->analyse.Delete();
		this->fs.Delete();
		this->fd.Delete();
		this->frame.Delete();
		this->fd = fd;
		this->analyse = IO::FileAnalyse::FileAnalyser::AnalyseFile(fd);
		this->fileSize = fd->GetDataSize();
		this->currOfst = 0;
		this->SetScrollVRange(0, (UIntOS)(this->fileSize >> 4));
		this->GoToOffset(0);
	}
	this->Redraw();
	return true;
}

Bool UI::GUIHexFileView::LoadData(NN<IO::StreamData> data, Optional<IO::FileAnalyse::FileAnalyser> fileAnalyse)
{
	this->analyse.Delete();
	this->fs.Delete();
	this->fd.Delete();
	this->frame.Delete();
	this->fd = data;
	NN<IO::FileAnalyse::FileAnalyser> nnfileAnalyse;
	if (fileAnalyse.SetTo(nnfileAnalyse))
	{
		this->analyse = nnfileAnalyse;
	}
	else
	{
		this->analyse = IO::FileAnalyse::FileAnalyser::AnalyseFile(data);
	}
	this->fileSize = data->GetDataSize();
	this->currOfst = 0;
	this->SetScrollVRange(0, (UIntOS)(this->fileSize >> 4));
	this->GoToOffset(0);
	this->Redraw();
	return true;

}

void UI::GUIHexFileView::GetTextPos(Double scnPosX, Double scnPosY, UInt64 *byteOfst)
{
	UIntOS addrLen;
	if (this->fileSize < 0x100000000)
	{
		addrLen = 9;
	}
	else
	{
		addrLen = 17;
	}

	IntOS vPos = this->GetScrollVPos();
	UInt64 ofst;
	vPos = (IntOS)(IntOS2Double(vPos) + scnPosY / this->pageLineHeight);
	if (vPos < 0)
	{
		vPos = 0;
	}
	if (scnPosX < UIntOS2Double(addrLen) * this->pageLineHeight * 0.5)
	{
		ofst = (UIntOS)vPos * 16;
	}
	else if (scnPosX >= UIntOS2Double(addrLen + 48) * this->pageLineHeight * 0.5)
	{
		ofst = (UIntOS)vPos * 16 + 15;
	}
	else
	{
		ofst = (UIntOS)vPos * 16 + ((UIntOS)(scnPosX / this->pageLineHeight * 2.0) - addrLen) / 3;
	}
	if (this->fileSize == 0)
	{
		ofst = 0;
	}
	else if (ofst >= this->fileSize)
	{
		ofst = this->fileSize - 1;
	}
	*byteOfst = ofst;
}

void UI::GUIHexFileView::GoToOffset(UInt64 ofst)
{
	if (ofst >= this->fileSize)
	{
		return;
	}
	if (ofst == this->currOfst)
	{
		return;
	}
	NN<IO::FileAnalyse::FileAnalyser> analyse;
	NN<IO::FileAnalyse::FrameDetail> frame;
	if (this->analyse.SetTo(analyse))
	{
		if (!this->frame.SetTo(frame) || ofst < frame->GetOffset() || ofst >= frame->GetOffset() + frame->GetSize())
		{
			this->frame.Delete();
			UIntOS i = analyse->GetFrameIndex(ofst);
			if (i != INVALID_INDEX)
			{
				this->frame = analyse->GetFrameDetail(i);
			}
		}
	}

	IntOS vPos = this->GetScrollVPos();
	this->currOfst = ofst;
	if (vPos > (IntOS)(ofst >> 4))
	{
		this->SetScrollVPos((UIntOS)(ofst >> 4), true);
	}
	else if (vPos + (Int32)this->pageLineCnt <= (Int64)(ofst >> 4))
	{
		this->SetScrollVPos((UIntOS)(ofst >> 4) - this->pageLineCnt + 1, true);
	}
	this->Redraw();
	this->UpdateCaretPos();
	UIntOS i = this->hdlrList.GetCount();
	while (i-- > 0)
	{
		Data::CallbackStorage<OffsetChgHandler> cb = this->hdlrList.GetItem(i);
		cb.func(cb.userObj, ofst);
	}
}

UInt64 UI::GUIHexFileView::GetCurrOfst()
{
	return this->currOfst;
}

UInt64 UI::GUIHexFileView::GetFileSize()
{
	return this->fileSize;
}

UIntOS UI::GUIHexFileView::GetFileData(UInt64 ofst, UIntOS size, Data::ByteArray outBuff)
{
	NN<IO::StreamData> fd;
	NN<IO::FileStream> fs;
	if (this->fd.SetTo(fd))
	{
		return fd->GetRealData(ofst, size, outBuff);
	}
	else if (this->fs.SetTo(fs))
	{
		fs->SeekFromBeginning(ofst);
		return fs->Read(outBuff.WithSize(size));
	}
	else
	{
		return 0;
	}
}

void UI::GUIHexFileView::HandleOffsetChg(OffsetChgHandler hdlr, AnyType hdlrObj)
{
	this->hdlrList.Add({hdlr, hdlrObj});
}

Text::CString UI::GUIHexFileView::GetAnalyzerName()
{
	NN<IO::FileAnalyse::FileAnalyser> analyse;
	if (this->analyse.SetTo(analyse))
	{
		return analyse->GetFormatName();
	}
	return nullptr;
}

Bool UI::GUIHexFileView::GetFrameName(NN<Text::StringBuilderUTF8> sb)
{
	NN<IO::FileAnalyse::FileAnalyser> analyse;
	if (!this->analyse.SetTo(analyse))
	{
		return false;
	}
	UIntOS index = analyse->GetFrameIndex(this->currOfst);
	if (index == INVALID_INDEX)
	{
		return false;
	}
	return analyse->GetFrameName(index, sb);
}

UIntOS UI::GUIHexFileView::GetFieldInfos(NN<Data::ArrayListNN<const IO::FileAnalyse::FrameDetail::FieldInfo>> fieldList)
{
	NN<IO::FileAnalyse::FileAnalyser> analyse;
	NN<IO::FileAnalyse::FrameDetail> frame;
	if (this->frame.SetTo(frame) && this->analyse.SetTo(analyse))
	{
		UIntOS i = frame->GetFieldInfos(this->currOfst, fieldList);
		if (i > 0)
		{
			NN<const IO::FileAnalyse::FrameDetail::FieldInfo> field;
			UIntOS k = fieldList->GetCount();
			UIntOS j = k - i;
			while (j < k)
			{
				field = fieldList->GetItemNoCheck(j);
				if (field->fieldType == IO::FileAnalyse::FrameDetail::FT_SUBFRAME)
				{
					j = analyse->GetFrameIndex(this->currOfst);
					if (j == INVALID_INDEX)
					{
						return i;
					}
					this->frame.Delete();
					this->frame = analyse->GetFrameDetail(j);
					fieldList->RemoveRange(k - i, i);
					if (this->frame.SetTo(frame))
						return frame->GetFieldInfos(this->currOfst, fieldList);
					else
						return i;
				}
				j++;
			}
		}
		return i;
	}
	return 0;
}

UIntOS UI::GUIHexFileView::GetAreaInfos(NN<Data::ArrayListNN<const IO::FileAnalyse::FrameDetail::FieldInfo>> areaList)
{
	NN<IO::FileAnalyse::FrameDetail> frame;
	if (this->frame.SetTo(frame))
	{
		return frame->GetAreaInfos(this->currOfst, areaList);
	}
	return 0;
}

Bool UI::GUIHexFileView::GoToNextUnkField()
{
	NN<IO::FileAnalyse::FileAnalyser> analyse;
	if (!this->analyse.SetTo(analyse))
	{
		return false;
	}
	UInt64 currOfst = this->currOfst;
	UIntOS index = analyse->GetFrameIndex(currOfst);
	if (index == INVALID_INDEX)
	{
		return true;
	}
	NN<IO::FileAnalyse::FrameDetail> frame;
	Data::ArrayListNN<const IO::FileAnalyse::FrameDetail::FieldInfo> fieldList;
	NN<const IO::FileAnalyse::FrameDetail::FieldInfo> field;
	if (!analyse->GetFrameDetail(index).SetTo(frame))
	{
		return true;
	}
	while (currOfst < this->fileSize)
	{
		if (currOfst >= frame->GetOffset() + frame->GetSize())
		{
			frame.Delete();
			index = analyse->GetFrameIndex(currOfst);
			if (index == INVALID_INDEX)
			{
				this->GoToOffset(currOfst);
				return true;
			}
			if (!analyse->GetFrameDetail(index).SetTo(frame))
			{
				this->GoToOffset(currOfst);
				return true;
			}
			if (currOfst < frame->GetOffset() || currOfst >= frame->GetOffset() + frame->GetSize())
			{
				this->GoToOffset(currOfst);
				frame.Delete();
				return true;
			}
		}
		fieldList.Clear();
		if (frame->GetFieldInfos(currOfst, fieldList) == 0)
		{
			this->GoToOffset(currOfst);
			frame.Delete();
			return true;
		}
		field = fieldList.GetItemNoCheck(0);
		currOfst = frame->GetOffset() + field->ofst + field->size;
	}
	frame.Delete();
	return false;
}

Optional<Data::ByteBuffer> UI::GUIHexFileView::GetDevrivedBuff() const
{
	NN<IO::FileAnalyse::FrameDetail> frame;
	if (this->frame.SetTo(frame))
	{
		return frame->GetDevrivedBuff();
	}
	return nullptr;
}

Optional<IO::FileAnalyse::FileAnalyser> UI::GUIHexFileView::CreateDevrivedAnaylse() const
{
	NN<Data::ByteBuffer> devrivedBuff;
	NN<IO::FileAnalyse::FrameDetail> frame;
	if (!this->frame.SetTo(frame) || !frame->GetDevrivedBuff().SetTo(devrivedBuff))
	{
		return nullptr;
	}
	return frame->CreateDevrivedAnaylse();
}
