#include "Stdafx.h"
#include "Text/MyString.h"
#include "Text/SpreadSheet/Workbook.h"

const UInt32 Text::SpreadSheet::Workbook::defPalette[56] = {
	0xff000000, 0xffffffff, 0xffff0000, 0xff00ff00, 0xff0000ff, 0xffffff00, 0xffff00ff, 0xff00ffff,
	0xff800000, 0xff008000, 0xff000080, 0xff808000, 0xff800080, 0xff008080, 0xffc0c0c0, 0xff808080,
	0xff9999ff, 0xff993366, 0xffffffcc, 0xffccffff, 0xff660066, 0xffff8080, 0xff0066cc, 0xffccccff,
	0xff000080, 0xffff00ff, 0xffffff00, 0xff00ffff, 0xff800080, 0xff800000, 0xff008080, 0xff0000ff,
	0xff00ccff, 0xffccffff, 0xffccffcc, 0xffffff99, 0xff99ccff, 0xffff99cc, 0xffcc99ff, 0xffffcc99,
	0xff3366ff, 0xff33cccc, 0xff99cc00, 0xffffcc00, 0xffff9900, 0xffff6600, 0xff666699, 0xff969696,
	0xff003366, 0xff339966, 0xff003300, 0xff333300, 0xff993300, 0xff993366, 0xff333399, 0xff333333
};

Text::SpreadSheet::Workbook::Workbook() : IO::ParsedObject(CSTR("Untitled"))
{
	this->author = nullptr;
	this->lastAuthor = nullptr;
	this->company = nullptr;
	this->createTime = nullptr;
	this->modifyTime = nullptr;
	this->version = 0;
	this->windowTopX = 0;
	this->windowTopY = 0;
	this->windowWidth = 0;
	this->windowHeight = 0;
	this->activeSheet = 0;

	MemCopyNO(this->palette, defPalette, sizeof(defPalette));

	this->NewCellStyle(nullptr, HAlignment::Unknown, VAlignment::Bottom, CSTR("general"));
	this->NewFont(CSTR("Arial"), 10.0, false)->SetFamily(FontFamily::Swiss);
	this->NewFont(CSTR("Arial"), 10.0, false);
	this->NewFont(CSTR("Arial"), 10.0, false);
	this->NewFont(CSTR("Arial"), 10.0, false);
}

Text::SpreadSheet::Workbook::~Workbook()
{
	this->sheets.DeleteAll();
	this->styles.DeleteAll();
	this->fonts.DeleteAll();
	SDEL_TEXT(this->author);
	SDEL_TEXT(this->lastAuthor);
	SDEL_TEXT(this->company);
	this->createTime.Delete();
	this->modifyTime.Delete();
}

IO::ParserType Text::SpreadSheet::Workbook::GetParserType() const
{
	return IO::ParserType::Workbook;
}

NN<Text::SpreadSheet::Workbook> Text::SpreadSheet::Workbook::Clone() const
{
	UIntOS i;
	UIntOS j;
	NN<Text::SpreadSheet::Workbook> newWB;
	NEW_CLASSNN(newWB, Text::SpreadSheet::Workbook());
	newWB->author = Text::StrSCopyNew(this->author);
	newWB->lastAuthor = Text::StrSCopyNew(this->lastAuthor);
	newWB->company = Text::StrSCopyNew(this->company);
	NN<Data::DateTime> dt;
	if (this->createTime.SetTo(dt))
	{
		NEW_CLASSOPT(newWB->createTime, Data::DateTime(dt));
	}
	if (this->modifyTime.SetTo(dt))
	{
		NEW_CLASSOPT(newWB->modifyTime, Data::DateTime(dt));
	}
	newWB->version = this->version;
	newWB->windowTopX = this->windowTopX;
	newWB->windowTopY = this->windowTopY;
	newWB->windowWidth = this->windowWidth;
	newWB->windowHeight = this->windowHeight;
	newWB->activeSheet = this->activeSheet;
	MemCopyNO(newWB->palette, this->palette, sizeof(defPalette));

	Data::ArrayIterator<NN<CellStyle>> itStyle = this->styles.Iterator();
	while (itStyle.HasNext())
	{
		newWB->styles.Add(itStyle.Next()->Clone());
	}
	Data::ArrayIterator<NN<Worksheet>> itSheet = this->sheets.Iterator();
	while (itSheet.HasNext())
	{
		newWB->sheets.Add(itSheet.Next()->Clone(*this, newWB));
	}
	i = 0;
	j = this->fonts.GetCount();
	while (i < j)
	{
		newWB->fonts.Add(this->fonts.GetItemNoCheck(i)->Clone());
		i++;
	}
	return newWB;
}

void Text::SpreadSheet::Workbook::AddDefaultStyles()
{
	NN<Text::SpreadSheet::CellStyle> style;
	while (this->styles.GetCount() < 21)
	{
		NEW_CLASSNN(style, Text::SpreadSheet::CellStyle(this->styles.GetCount()));
		this->styles.Add(style);
	}
}

void Text::SpreadSheet::Workbook::SetAuthor(UnsafeArrayOpt<const UTF8Char> author)
{
	UnsafeArray<const UTF8Char> nns;
	if (this->author.SetTo(nns))
	{
		Text::StrDelNew(nns);
	}
	if (author.SetTo(nns))
	{
		this->author = Text::StrCopyNew(nns);
	}
	else
	{
		this->author = nullptr;
	}
}

void Text::SpreadSheet::Workbook::SetLastAuthor(UnsafeArrayOpt<const UTF8Char> lastAuthor)
{
	UnsafeArray<const UTF8Char> nns;
	if (this->lastAuthor.SetTo(nns))
	{
		Text::StrDelNew(nns);
	}
	if (lastAuthor.SetTo(nns))
	{
		this->lastAuthor = Text::StrCopyNew(nns);
	}
	else
	{
		this->lastAuthor = nullptr;
	}
}

void Text::SpreadSheet::Workbook::SetCompany(UnsafeArrayOpt<const UTF8Char> company)
{
	UnsafeArray<const UTF8Char> nns;
	if (this->company.SetTo(nns))
	{
		Text::StrDelNew(nns);
	}
	if (company.SetTo(nns))
	{
		this->company = Text::StrCopyNew(nns);
	}
	else
	{
		this->company = nullptr;
	}
}

void Text::SpreadSheet::Workbook::SetCreateTime(Optional<Data::DateTime> createTime)
{
	this->createTime.Delete();
	NN<Data::DateTime> dt;
	if (createTime.SetTo(dt))
	{
		NEW_CLASSOPT(this->createTime, Data::DateTime(dt));
	}
}

void Text::SpreadSheet::Workbook::SetCreateTime(Data::Timestamp createTime)
{
	if (createTime.IsNull())
	{
		this->createTime.Delete();
	}
	else
	{
		NN<Data::DateTime> dt;
		if (!this->createTime.SetTo(dt))
		{
			NEW_CLASSOPT(this->createTime, Data::DateTime(createTime.inst, createTime.tzQhr));
		}
		else
		{
			dt->SetValue(createTime.inst, createTime.tzQhr);
		}
	}
}

void Text::SpreadSheet::Workbook::SetModifyTime(Optional<Data::DateTime> modifyTime)
{
	this->modifyTime.Delete();
	NN<Data::DateTime> dt;
	if (modifyTime.SetTo(dt))
	{
		NEW_CLASSOPT(this->modifyTime, Data::DateTime(dt));
	}
}

void Text::SpreadSheet::Workbook::SetModifyTime(Data::Timestamp modifyTime)
{
	if (modifyTime.IsNull())
	{
		this->modifyTime.Delete();
	}
	else
	{
		NN<Data::DateTime> dt;
		if (!this->modifyTime.SetTo(dt))
		{
			NEW_CLASSOPT(this->modifyTime, Data::DateTime(modifyTime.inst, modifyTime.tzQhr));
		}
		else
		{
			dt->SetValue(modifyTime.inst, modifyTime.tzQhr);
		}
	}
}


void Text::SpreadSheet::Workbook::SetVersion(Double version)
{
	this->version = version;
}

UnsafeArrayOpt<const UTF8Char> Text::SpreadSheet::Workbook::GetAuthor() const
{
	return this->author;
}

UnsafeArrayOpt<const UTF8Char> Text::SpreadSheet::Workbook::GetLastAuthor() const
{
	return this->lastAuthor;
}

UnsafeArrayOpt<const UTF8Char> Text::SpreadSheet::Workbook::GetCompany() const
{
	return this->company;
}

Optional<Data::DateTime> Text::SpreadSheet::Workbook::GetCreateTime() const
{
	return this->createTime;
}

Optional<Data::DateTime> Text::SpreadSheet::Workbook::GetModifyTime() const
{
	return this->modifyTime;
}

Double Text::SpreadSheet::Workbook::GetVersion() const
{
	return this->version;
}

Bool Text::SpreadSheet::Workbook::HasInfo() const
{
	if (this->author.NotNull())
		return true;
	if (this->lastAuthor.NotNull())
		return true;
	if (this->company.NotNull())
		return true;
	if (this->createTime.NotNull())
		return true;
	if (this->version != 0)
		return true;
	return false;
}

void Text::SpreadSheet::Workbook::SetWindowTopX(Int32 windowTopX)
{
	this->windowTopX = windowTopX;
}

void Text::SpreadSheet::Workbook::SetWindowTopY(Int32 windowTopY)
{
	this->windowTopY = windowTopY;
}

void Text::SpreadSheet::Workbook::SetWindowWidth(Int32 windowWidth)
{
	this->windowWidth = windowWidth;
}

void Text::SpreadSheet::Workbook::SetWindowHeight(Int32 windowHeight)
{
	this->windowHeight = windowHeight;
}

void Text::SpreadSheet::Workbook::SetActiveSheet(UIntOS index)
{
	this->activeSheet = index;
}

Int32 Text::SpreadSheet::Workbook::GetWindowTopX()
{
	return this->windowTopX;
}

Int32 Text::SpreadSheet::Workbook::GetWindowTopY()
{
	return this->windowTopY;
}

Int32 Text::SpreadSheet::Workbook::GetWindowWidth()
{
	return this->windowWidth;
}

Int32 Text::SpreadSheet::Workbook::GetWindowHeight()
{
	return this->windowHeight;
}

UIntOS Text::SpreadSheet::Workbook::GetActiveSheet()
{
	return this->activeSheet;
}

Bool Text::SpreadSheet::Workbook::HasWindowInfo()
{
	if (this->windowTopX != 0 || this->windowTopY != 0 || this->windowWidth != 0 || this->windowHeight != 0 || this->activeSheet != 0)
		return true;
	return false;
}

Bool Text::SpreadSheet::Workbook::HasCellStyle()
{
	if (this->styles.GetCount() > 0)
		return true;
	return false;
}

NN<Text::SpreadSheet::CellStyle> Text::SpreadSheet::Workbook::NewCellStyle()
{
	NN<CellStyle> style;
	NEW_CLASSNN(style, CellStyle(this->styles.GetCount()));
	this->styles.Add(style);
	return style;
}

NN<Text::SpreadSheet::CellStyle> Text::SpreadSheet::Workbook::NewCellStyle(Optional<WorkbookFont> font, HAlignment halign, VAlignment valign, Text::CString dataFormat)
{
	NN<CellStyle> style;
	NEW_CLASSNN(style, CellStyle(this->styles.GetCount()));
	style->SetFont(font);
	style->SetHAlign(halign);
	style->SetVAlign(valign);
	style->SetDataFormat(dataFormat);
	this->styles.Add(style);
	return style;
}

UIntOS Text::SpreadSheet::Workbook::GetStyleCount() const
{
	return this->styles.GetCount();
}

IntOS Text::SpreadSheet::Workbook::GetStyleIndex(NN<CellStyle> style) const
{
	UIntOS i = this->styles.GetCount();
	while (i-- > 0)
	{
		if (this->styles.GetItem(i).OrNull() == style.Ptr())
			return (IntOS)i;
	}
	return -1;
}

Optional<Text::SpreadSheet::CellStyle> Text::SpreadSheet::Workbook::GetStyle(UIntOS index) const
{
	return this->styles.GetItem(index);
}

NN<Text::SpreadSheet::CellStyle> Text::SpreadSheet::Workbook::FindOrCreateStyle(NN<const CellStyle> tmpStyle)
{
	NN<CellStyle> style;
	UIntOS i = this->styles.GetCount();
	while (i-- > 0)
	{
		if (this->styles.GetItem(i).SetTo(style))
		{
			if (style->Equals(tmpStyle))
			{
				return style;
			}
		}
	}
	style = tmpStyle->Clone();
	style->SetIndex(this->styles.GetCount());
	this->styles.Add(style);
	return style;
}

Data::ArrayIterator<NN<Text::SpreadSheet::CellStyle>> Text::SpreadSheet::Workbook::StyleIterator() const
{
	return this->styles.Iterator();
}

Optional<Text::SpreadSheet::CellStyle> Text::SpreadSheet::Workbook::GetDefaultStyle()
{
	return this->styles.GetItem(0);
}

void Text::SpreadSheet::Workbook::GetPalette(UInt32 *palette)
{
	MemCopyNO(palette, this->palette, sizeof(UInt32) * 56);
}

void Text::SpreadSheet::Workbook::SetPalette(UInt32 *palette)
{
	MemCopyNO(this->palette, palette, sizeof(UInt32) * 56);
}

NN<Text::SpreadSheet::Worksheet> Text::SpreadSheet::Workbook::AddWorksheet()
{
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	NN<Text::SpreadSheet::Worksheet> ws;
	sptr = Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("Sheet")), this->sheets.GetCount());
	NEW_CLASSNN(ws, Text::SpreadSheet::Worksheet(CSTRZP(sbuff, sptr)));
	this->sheets.Add(ws);
	return ws;
}

NN<Text::SpreadSheet::Worksheet> Text::SpreadSheet::Workbook::AddWorksheet(NN<Text::String> name)
{
	NN<Text::SpreadSheet::Worksheet> ws;
	NEW_CLASSNN(ws, Text::SpreadSheet::Worksheet(name));
	this->sheets.Add(ws);
	return ws;
}

NN<Text::SpreadSheet::Worksheet> Text::SpreadSheet::Workbook::AddWorksheet(Text::CStringNZ name)
{
	NN<Text::SpreadSheet::Worksheet> ws;
	NEW_CLASSNN(ws, Text::SpreadSheet::Worksheet(name));
	this->sheets.Add(ws);
	return ws;
}

NN<Text::SpreadSheet::Worksheet> Text::SpreadSheet::Workbook::InsertWorksheet(UIntOS index, Text::CStringNZ name)
{
	NN<Text::SpreadSheet::Worksheet> ws;
	NEW_CLASSNN(ws, Text::SpreadSheet::Worksheet(name));
	this->sheets.Insert(index, ws);
	return ws;
}

UIntOS Text::SpreadSheet::Workbook::GetCount() const
{
	return this->sheets.GetCount();
}

Optional<Text::SpreadSheet::Worksheet> Text::SpreadSheet::Workbook::GetItem(UIntOS index) const
{
	return this->sheets.GetItem(index);
}

Data::ArrayIterator<NN<Text::SpreadSheet::Worksheet>> Text::SpreadSheet::Workbook::Iterator() const
{
	return this->sheets.Iterator();
}

void Text::SpreadSheet::Workbook::RemoveAt(UIntOS index)
{
	this->sheets.RemoveAt(index).Delete();
}

Optional<Text::SpreadSheet::Worksheet> Text::SpreadSheet::Workbook::GetWorksheetByName(Text::CStringNZ name)
{
	Data::ArrayIterator<NN<Worksheet>> it = this->sheets.Iterator();
	NN<Worksheet> sheet;
	while (it.HasNext())
	{
		sheet = it.Next();
		if (sheet->GetName()->Equals(name.v, name.leng))
			return sheet;
	}
	return nullptr;
}

UIntOS Text::SpreadSheet::Workbook::GetFontCount() const
{
	return this->fonts.GetCount();
}

NN<Text::SpreadSheet::WorkbookFont> Text::SpreadSheet::Workbook::GetFontNoCheckc(UIntOS index) const
{
	return this->fonts.GetItemNoCheck(index);
}

Optional<Text::SpreadSheet::WorkbookFont> Text::SpreadSheet::Workbook::GetFont(UIntOS index) const
{
	return this->fonts.GetItem(index);
}

UIntOS Text::SpreadSheet::Workbook::GetFontIndex(NN<WorkbookFont> font)
{
	UIntOS i = this->fonts.GetCount();
	while (i-- > 0)
	{
		if (this->fonts.GetItemNoCheck(i) == font)
		{
			return i;
		}
	}
	return INVALID_INDEX;
}

NN<Text::SpreadSheet::WorkbookFont> Text::SpreadSheet::Workbook::NewFont(Text::CString name, Double size, Bool bold)
{
	NN<Text::SpreadSheet::WorkbookFont> font;
	NEW_CLASSNN(font, Text::SpreadSheet::WorkbookFont());
	this->fonts.Add(font);
	return font->SetName(name)->SetSize(size)->SetBold(bold);
}

void Text::SpreadSheet::Workbook::GetDefPalette(UInt32 *palette)
{
	MemCopyNO(palette, Text::SpreadSheet::Workbook::defPalette, sizeof(Text::SpreadSheet::Workbook::defPalette));
}

UnsafeArray<UTF8Char> Text::SpreadSheet::Workbook::ColCode(UnsafeArray<UTF8Char> sbuff, UIntOS col)
{
	if (col < 26)
	{
		*sbuff++ = (UTF8Char)(65 + col);
		*sbuff = 0;
		return sbuff;
	}
	col -= 26;
	if (col < 26 * 26)
	{
		*sbuff++ = (UTF8Char)(65 + (col / 26));
		*sbuff++ = (UTF8Char)(65 + (col % 26));
		*sbuff = 0;
		return sbuff;
	}
	col -= 26 * 26;
	sbuff[2] = (UTF8Char)(65 + (col % 26));
	col = col / 26;
	sbuff[1] = (UTF8Char)(65 + (col % 26));
	sbuff[0] = (UTF8Char)(65 + (col / 26));
	sbuff += 3;
	*sbuff = 0;
	return sbuff;
}
