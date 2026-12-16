#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/ByteBuffer.h"
#include "Core/ByteTool_C.h"
#include "DB/WorkbookDB.h"
#include "IO/VirtualPackageFileFast.h"
#include "IO/StmData/BlockStreamData.h"
#include "Map/DBMapLayer.h"
#include "Parser/FileParser/CFBParser.h"
#include "Text/MyStringW.h"
#include "Text/StringBuilderUTF8.h"

Parser::FileParser::CFBParser::CFBParser()
{
}

Parser::FileParser::CFBParser::~CFBParser()
{
}

Int32 Parser::FileParser::CFBParser::GetName()
{
	return *(Int32*)"CFBP";
}

void Parser::FileParser::CFBParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::PackageFile || t == IO::ParserType::Workbook || t == IO::ParserType::MapLayer || t == IO::ParserType::ReadingDB)
	{
		selector->AddFilter(CSTR("*.xls"), CSTR("Excel Workbook File"));
	}
	if (t == IO::ParserType::Unknown || t == IO::ParserType::PackageFile)
	{
		selector->AddFilter(CSTR("*.msg"), CSTR("Outlook Message Item"));
	}
}

IO::ParserType Parser::FileParser::CFBParser::GetParserType()
{
	return IO::ParserType::Workbook;
}

Optional<IO::ParsedObject> Parser::FileParser::CFBParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UInt8 buff[4096];
	if (ReadLUInt32(&hdr[0]) != 0xe011cfd0 || ReadLUInt32(&hdr[4]) != 0xe11ab1a1)
	{
		return nullptr;
	}
	UIntOS i;
	UIntOS j;
	UIntOS sectorSize = ((UIntOS)1 << (ReadLUInt16(&hdr[30])));
	UIntOS miniStmSectSize = ((UIntOS)1 << (ReadLUInt16(&hdr[32])));
//	UInt16 majorVer = ReadLUInt16(&hdr[26]);
//	Int32 dirCnt = ReadLInt32(&hdr[40]);
	UInt32 fatCnt = ReadLUInt32(&hdr[44]);
	UInt32 dirSect = ReadLUInt32(&hdr[48]);
	UInt32 miniStreamCutoff = ReadLUInt32(&hdr[56]);
	UInt32 miniFatSect = ReadLUInt32(&hdr[60]);
	UInt32 miniFatCnt = ReadLUInt32(&hdr[64]);
	UInt32 difatSect = ReadLUInt32(&hdr[68]);
	UInt32 difatCnt = ReadLUInt32(&hdr[72]);
	UInt32 sectorNum;
	if (fatCnt <= 0)
		return nullptr;
	if ((sectorSize != 512 && sectorSize != 4096) || miniStmSectSize == 0 || miniStreamCutoff == 0)
		return nullptr;

	UInt32 currSect;
	UInt64 sizeLeft;
	Data::Timestamp createTS;
	Data::Timestamp modifyTS;
	Data::Timestamp rootCreateTS = nullptr;
	Data::Timestamp rootModifyTS = nullptr;

	Data::ByteBuffer fat(sectorSize * fatCnt);
	UIntOS fatSize = 0;
	i = 0;
	j = fatCnt;
	if (j > 109)
		j = 109;
	while (i < j)
	{
		sectorNum = ReadLUInt32(&hdr[76 + i * 4]);
		if (sectorNum < 0xfffffffc)
		{
			if (fd->GetRealData(sectorSize * ((UInt64)sectorNum + 1), sectorSize, fat.SubArray(fatSize)) != sectorSize)
				return nullptr;
			fatSize += sectorSize;
		}
		i++;
	}
	if (fatSize < sectorSize * fatCnt && difatCnt > 0)
	{
		UInt8 difatBuff[4096];
		UInt32 difatIndex = 0;
		while (difatIndex < difatCnt && fatSize < sectorSize * fatCnt)
		{
			if (difatSect >= 0xfffffffc || fd->GetRealData(sectorSize * ((UInt64)difatSect + 1), sectorSize, BYTEARR(difatBuff)) != sectorSize)
				return nullptr;
			i = 0;
			while (i + 1 < sectorSize / 4 && fatSize < sectorSize * fatCnt)
			{
				sectorNum = ReadLUInt32(&difatBuff[i * 4]);
				if (sectorNum < 0xfffffffc)
				{
					if (fd->GetRealData(sectorSize * ((UInt64)sectorNum + 1), sectorSize, fat.SubArray(fatSize)) != sectorSize)
						return nullptr;
					fatSize += sectorSize;
				}
				i++;
			}
			difatSect = ReadLUInt32(&difatBuff[sectorSize - 4]);
			difatIndex++;
		}
	}
	if (fatSize != sectorSize * fatCnt)
		return nullptr;
	Data::ByteBuffer miniFat(sectorSize * miniFatCnt);
	if (miniFatCnt > 0)
	{
		UIntOS miniFatSize = 0;
		i = 0;
		while (i < miniFatCnt)
		{
			if (miniFatSect >= 0xfffffffc || (UInt64)miniFatSect * 4 + 4 > fatSize)
			{
				return nullptr;
			}
			if (fd->GetRealData(sectorSize * ((UInt64)miniFatSect + 1), sectorSize, miniFat.SubArray(miniFatSize)) != sectorSize)
				return nullptr;
			miniFatSize += sectorSize;
			i++;

			if (i == miniFatCnt)
				break;
			miniFatSect = fat.ReadU32(miniFatSect * 4);
			if (miniFatSect == 0xfffffffe)
			{
				return nullptr;
			}
		}
	}

	Text::StringBuilderUTF8 sb;
	NN<IO::VirtualPackageFile> pkg;
	NEW_CLASSNN(pkg, IO::VirtualPackageFileFast(fd->GetFullFileName()));
	Optional<Text::String> workbookName = nullptr;
	IO::StmData::BlockStreamData miniStmFd(fd);
	UIntOS dirSectCount = 0;
	while (true)
	{
		if (dirSectCount >= fatSize / 4 || dirSect >= 0xfffffffc || (UInt64)dirSect * 4 + 4 > fatSize || fd->GetRealData(sectorSize * ((UInt64)dirSect + 1), sectorSize, BYTEARR(buff)) != sectorSize)
			break;
		dirSectCount++;
		i = 0;
		while (i < sectorSize)
		{
			if (ReadLInt32(&buff[i]) == 0)
				break;

			createTS = rootCreateTS;
			modifyTS = rootModifyTS;
			if (ReadLInt32(&buff[i + 100]) != 0 || ReadLInt32(&buff[i + 104]) != 0)
			{
				createTS = Data::Timestamp::FromFILETIME(&buff[i + 100], 0);
			}
			if (ReadLInt32(&buff[i + 108]) != 0 || ReadLInt32(&buff[i + 112]) != 0)
			{
				modifyTS = Data::Timestamp::FromFILETIME(&buff[i + 108], 0);
			}

			if (Text::StrEqualsICaseASCII((const UTF16Char *)&buff[i], "Root Entry"))
			{
				rootCreateTS = createTS;
				rootModifyTS = modifyTS;
				currSect = ReadLUInt32(&buff[i + 116]);
				sizeLeft = ReadLUInt64(&buff[i + 120]);
				while (sizeLeft > 0)
				{
					if (currSect == 0xfffffffe || currSect >= 0xfffffffc || (UInt64)currSect * 4 + 4 > fatSize)
						break;
					if (sizeLeft < sectorSize)
					{
						miniStmFd.Append(sectorSize * ((UInt64)currSect + 1), (UInt32)sizeLeft);
						sizeLeft = 0;
						break;
					}
					else
					{
						miniStmFd.Append(sectorSize * ((UInt64)currSect + 1), (UInt32)sectorSize);
						sizeLeft -= sectorSize;
					}
					currSect = ReadLUInt32(&fat[currSect * 4]);
				}
			}
			else
			{
				sb.ClearStr();
				UInt16 nameSize = ReadLUInt16(&buff[i + 64]);
				if (nameSize >= 2 && nameSize <= 64)
				{
					sb.AppendUTF16LE(&buff[i], nameSize / 2 - 1);
				}
				if (sb.EqualsICase(UTF8STRC("WORKBOOK")))
				{
					OPTSTR_DEL(workbookName);
					workbookName = Text::String::New(sb.ToCString());
				}
				currSect = ReadLUInt32(&buff[i + 116]);
				sizeLeft = ReadLUInt64(&buff[i + 120]);
				if (sizeLeft >= miniStreamCutoff)
				{
					IO::StmData::BlockStreamData itemFd(fd);
					while (sizeLeft > 0)
					{
						if (currSect == 0xfffffffe || currSect >= 0xfffffffc || (UInt64)currSect * 4 + 4 > fatSize)
							break;
						if (sizeLeft < sectorSize)
						{
							itemFd.Append(sectorSize * ((UInt64)currSect + 1), (UInt32)sizeLeft);
							sizeLeft = 0;
							break;
						}
						else
						{
							itemFd.Append(sectorSize * ((UInt64)currSect + 1), (UInt32)sectorSize);
							sizeLeft -= sectorSize;
						}
						currSect = ReadLUInt32(&fat[currSect * 4]);
					}
					pkg->AddData(itemFd, 0, itemFd.GetDataSize(), IO::PackFileItem::HeaderType::No, sb.ToCString(), modifyTS, modifyTS, createTS, 0);
				}
				else
				{
					IO::StmData::BlockStreamData itemFd(miniStmFd);
					while (sizeLeft > 0)
					{
						if (currSect == 0xfffffffe || currSect >= 0xfffffffc || (UInt64)currSect * 4 + 4 > miniFat.GetSize())
							break;
						if (sizeLeft < miniStmSectSize)
						{
							itemFd.Append(miniStmSectSize * currSect, (UInt32)sizeLeft);
							sizeLeft = 0;
							break;
						}
						else
						{
							itemFd.Append(miniStmSectSize * currSect, (UInt32)miniStmSectSize);
							sizeLeft -= miniStmSectSize;
						}
						currSect = ReadLUInt32(&miniFat[currSect * 4]);
					}
					pkg->AddData(itemFd, 0, itemFd.GetDataSize(), IO::PackFileItem::HeaderType::No, sb.ToCString(), modifyTS, modifyTS, createTS, 0);
				}
			}
			i += 128;
		}
		if (i < sectorSize)
		{
			break;
		}
		dirSect = ReadLUInt32(&fat[dirSect * 4]);
		if (dirSect == 0xfffffffe)
		{
			break;
		}
	}
	NN<IO::StreamData> stmData;
	NN<Text::String> nnworkbookName;
	if (workbookName.SetTo(nnworkbookName) && targetType != IO::ParserType::PackageFile && pkg->OpenStreamData(nnworkbookName->ToCString()).SetTo(stmData))
	{
		NN<Text::SpreadSheet::Workbook> wb;
		nnworkbookName->Release();
		NEW_CLASSNN(wb, Text::SpreadSheet::Workbook());
		wb->SetSourceName(fd->GetFullName());
		if (!createTS.IsNull())
		{
			wb->SetCreateTime(createTS);
		}
		if (!modifyTS.IsNull())
		{
			wb->SetModifyTime(modifyTS);
		}
		ParseWorkbook(stmData, 0, 0, wb);
		stmData.Delete();
		pkg.Delete();
		if (targetType == IO::ParserType::ReadingDB)
		{
			NN<DB::WorkbookDB> db;
			NEW_CLASSNN(db, DB::WorkbookDB(wb));
			return db;
		}
		else if (targetType == IO::ParserType::MapLayer || targetType == IO::ParserType::Unknown)
		{
			NN<Map::DBMapLayer> layer;
			NN<DB::WorkbookDB> db;
			NN<Text::SpreadSheet::Worksheet> sheet;
			if (!wb->GetItem(0).SetTo(sheet))
			{
				if (targetType == IO::ParserType::Unknown)
				{
					return wb;
				}
				else
				{
					wb.Delete();
					return nullptr;
				}
			}
			NEW_CLASSNN(db, DB::WorkbookDB(wb));
			NEW_CLASSNN(layer, Map::DBMapLayer(wb->GetSourceNameObj()));
			if (layer->SetDatabase(db, nullptr, sheet->GetName()->ToCString(), true))
			{
				return layer;
			}
			layer.Delete();
			if (targetType == IO::ParserType::Unknown)
			{
				return db;
			}
			else
			{
				db.Delete();
				return nullptr;
			}
		}
	}
	OPTSTR_DEL(workbookName);
	return pkg;
}


Bool Parser::FileParser::CFBParser::ParseWorkbook(NN<IO::StreamData> fd, UInt64 ofst, UInt64 ofstRef, NN<Text::SpreadSheet::Workbook> wb)
{
	Bool eofFound = false;
	Bool bofFound = false;
	WorkbookStatus status;
	Optional<Parser::FileParser::CFBParser::FontInfo> font;
	NN<Parser::FileParser::CFBParser::FontInfo> nnfont;
	NN<Text::SpreadSheet::CellStyle> style;
	UIntOS readBuffSize;
	UIntOS readSize;
	UIntOS i;
	UInt16 recNo;
	UInt16 recLeng;
	UInt64 currOfst = ofst;
	NN<Text::String> fmt;
	Data::ByteBuffer readBuff(1048576);
	readBuffSize = 0;
	Text::SpreadSheet::Workbook::GetDefPalette(status.palette);

	status.formatMap.Put(0x1, Text::String::New(UTF8STRC("0")));
	status.formatMap.Put(0x2, Text::String::New(UTF8STRC("0.00")));
	status.formatMap.Put(0x3, Text::String::New(UTF8STRC("#,##0")));
	status.formatMap.Put(0x4, Text::String::New(UTF8STRC("#,##0.00")));
	status.formatMap.Put(0x5, Text::String::New(UTF8STRC("($#,##0_);($#,##0)")));
	status.formatMap.Put(0x6, Text::String::New(UTF8STRC("($#,##0_);[Red]($#,##0)")));
	status.formatMap.Put(0x7, Text::String::New(UTF8STRC("($#,##0.00_);($#,##0.00)")));
	status.formatMap.Put(0x8, Text::String::New(UTF8STRC("($#,##0.00_);[Red]($#,##0.00)")));
	status.formatMap.Put(0x9, Text::String::New(UTF8STRC("0%")));
	status.formatMap.Put(0xa, Text::String::New(UTF8STRC("0.00%")));
	status.formatMap.Put(0xb, Text::String::New(UTF8STRC("0.00E+00")));
	status.formatMap.Put(0xc, Text::String::New(UTF8STRC("# ?/?")));
	status.formatMap.Put(0xd, Text::String::New(UTF8STRC("# \?\?/\?\?")));
	status.formatMap.Put(0xe, Text::String::New(UTF8STRC("m/d/yy")));
	status.formatMap.Put(0xf, Text::String::New(UTF8STRC("d-mmm-yy")));

	status.formatMap.Put(0x10, Text::String::New(UTF8STRC("d-mmm")));
	status.formatMap.Put(0x11, Text::String::New(UTF8STRC("mmm-yy")));
	status.formatMap.Put(0x12, Text::String::New(UTF8STRC("h:mm AM/PM")));
	status.formatMap.Put(0x13, Text::String::New(UTF8STRC("h:mm:ss AM/PM")));
	status.formatMap.Put(0x14, Text::String::New(UTF8STRC("h:mm")));
	status.formatMap.Put(0x15, Text::String::New(UTF8STRC("h:mm:ss")));
	status.formatMap.Put(0x16, Text::String::New(UTF8STRC("m/d/yy h:mm")));

	status.formatMap.Put(0x25, Text::String::New(UTF8STRC("(#,##0_);(#,##0)")));
	status.formatMap.Put(0x26, Text::String::New(UTF8STRC("(#,##0_);[Red](#,##0)")));
	status.formatMap.Put(0x27, Text::String::New(UTF8STRC("(#,##0.00_);(#,##0.00)")));
	status.formatMap.Put(0x28, Text::String::New(UTF8STRC("(#,##0.00_);[Red](#,##0.00)")));
	status.formatMap.Put(0x29, Text::String::New(UTF8STRC("_(* #,##0_);_(* (#,##0);_(* \"-\"_);_(@_)")));
	status.formatMap.Put(0x2a, Text::String::New(UTF8STRC("_($* #,##0_);_($* (#,##0);_($* \"-\"_);_(@_)")));
	status.formatMap.Put(0x2b, Text::String::New(UTF8STRC("_(* #,##0.00_);_(* (#,##0.00);_(* \"-\"??_);_(@_)")));
	status.formatMap.Put(0x2c, Text::String::New(UTF8STRC("_($* #,##0.00_);_($* (#,##0.00);_($* \"-\"??_);_(@_)")));
	status.formatMap.Put(0x2d, Text::String::New(UTF8STRC("mm:ss")));
	status.formatMap.Put(0x2e, Text::String::New(UTF8STRC("[h]:mm:ss")));
	status.formatMap.Put(0x2f, Text::String::New(UTF8STRC("mm:ss.0")));

	status.formatMap.Put(0x30, Text::String::New(UTF8STRC("##0.0E+0")));
	status.formatMap.Put(0x31, Text::String::New(UTF8STRC("@")));

	Text::StringBuilderUTF8 sb;
	while (!eofFound)
	{
		readSize = fd->GetRealData(currOfst, 1048576 - readBuffSize, readBuff.SubArray(readBuffSize));
		if (readSize <= 0)
			break;

		if (!bofFound && ReadLUInt16(&readBuff[0]) != 0x809)
			break;
		readBuffSize += readSize;
		currOfst += readSize;
		i = 0;
		while (i < readBuffSize)
		{
			if (i + 4 > readBuffSize)
				break;
			
			recNo = ReadLUInt16(&readBuff[i]);
			recLeng = ReadLUInt16(&readBuff[i + 2]);
			if (i + 4 + recLeng > readBuffSize)
				break;
			switch (recNo)
			{
			case 0xa: //EOF
				eofFound = true;
				break;
			case 0xe: //PRECISION
				break;
			case 0x12: //PROTECT
				break;
			case 0x13: //PASSWORD
				break;
			case 0x17: //EXTERNSHEET
				break;
			case 0x18: //LABEL
				//////////////////////////
				break;
			case 0x19: //WINDOWPROTECT
				break;
			case 0x22: //1904
				break;
			case 0x31: //Undefined: Font Style
				{
					font = nnfont = MemAllocNN(Parser::FileParser::CFBParser::FontInfo);
					nnfont->height = ReadLInt16(&readBuff[i + 4]);
					nnfont->grbit = ReadLInt16(&readBuff[i + 6]);
					nnfont->icv = ReadLInt16(&readBuff[i + 8]);
					nnfont->bls = ReadLInt16(&readBuff[i + 10]);
					nnfont->sss = ReadLInt16(&readBuff[i + 12]);
					nnfont->uls = readBuff[i + 14];
					nnfont->bFamily = readBuff[i + 15];
					nnfont->bCharSet = readBuff[i + 16];
					sb.ClearStr();
					ReadUStringB(&readBuff[i + 18], sb);
					nnfont->fontName = Text::String::New(sb.ToCString());
					if (status.fontList.GetCount() == 4)
					{
						status.fontList.Add(nullptr);
					}
					status.fontList.Add(nnfont);

					Bool isBold = false;
					if (nnfont->bls == 0x2bc)
						isBold = true;
					NN<Text::SpreadSheet::WorkbookFont> f = wb->NewFont(nnfont->fontName->ToCString(), nnfont->height * 0.05, isBold);
					if (nnfont->icv < 8 || nnfont->icv >= 64)
					{
					}
					else
					{
						f->SetColor(status.palette[nnfont->icv - 8]);
					}
				}
				break;
			case 0x3d: //WINDOW1
				wb->SetWindowTopX(ReadLInt16(&readBuff[i + 4]));
				wb->SetWindowTopY(ReadLInt16(&readBuff[i + 6]));
				wb->SetWindowWidth(ReadLInt16(&readBuff[i + 8]));
				wb->SetWindowHeight(ReadLInt16(&readBuff[i + 10]));
				wb->SetActiveSheet(ReadLUInt16(&readBuff[i + 14]));
				break;
			case 0x40: //BACKUP
				break;
			case 0x42: //CODEPAGE
				break;
			case 0x5c: //WRITEACCESS
				sb.ClearStr();
				ReadUString(&readBuff[i + 4], sb);
				wb->SetAuthor(sb.ToString());
				break;
			case 0x85: //BOUNDSHEET
				{
					sb.ClearStr();
					if (readBuff[i + 11] & 1)
					{
						NN<Text::String> s = Text::String::NewW((UTF16Char*)&readBuff[i + 12], readBuff[i + 10]);
						sb.Append(s);
						s->Release();
					}
					else
					{
						sb.AppendC((UTF8Char*)&readBuff[i + 12], readBuff[i + 10]);
					}
					NN<WorksheetStatus> wsStatus = MemAllocNN(WorksheetStatus);
					wsStatus->ws = wb->AddWorksheet(sb.ToCString());
					wsStatus->ofst = ofstRef + ReadLUInt32(&readBuff[i + 4]);
					status.wsList.Add(wsStatus);
				}
				break;
			case 0x8c: //COUNTRY
				break;
			case 0x8d: //HIDEOBJb
				break;
			case 0x92: //PALETTE
				{
					UIntOS j = ReadLUInt16(&readBuff[i + 4]);
					UIntOS k;
					k = 0;
					while (k < j)
					{
						status.palette[k] = 0xff000000 | (UInt32)(readBuff[i + 6 + k * 4] << 16) | (UInt32)(readBuff[i + 7 + k * 4] << 8) | (UInt32)(readBuff[i + 8 + k * 4]);
						k++;
					}
					wb->SetPalette(status.palette);
				}
				break;
			case 0x9c: //FNGROUPCOUNT
				break;
			case 0xc1: //MMS
				break;
			case 0xd3: //OBPROJ
				break;
			case 0xda: //BOOKBOOL
				break;
			case 0xe0: //XF
				{
					style = wb->NewCellStyle();
					UIntOS j = ReadLUInt16(&readBuff[i + 4]);
					if (j)
					{
						font = status.fontList.GetItem(j);
						NN<Text::SpreadSheet::WorkbookFont> wbfont;
						if (font.NotNull() && wb->GetFont(j).SetTo(wbfont))
						{
							style->SetFont(wbfont);
						}
					}
					j = ReadLUInt16(&readBuff[i + 6]);
					if (j)
					{
						style->SetDataFormat(status.formatMap.Get((Int32)j));
					}
					Text::SpreadSheet::CellStyle::BorderStyle borderLeft;
					Text::SpreadSheet::CellStyle::BorderStyle borderRight;
					Text::SpreadSheet::CellStyle::BorderStyle borderTop;
					Text::SpreadSheet::CellStyle::BorderStyle borderBottom;
					Int16 icv;
					borderLeft.borderType = Text::SpreadSheet::BorderType::None;
					borderTop.borderType = Text::SpreadSheet::BorderType::None;
					borderRight.borderType = Text::SpreadSheet::BorderType::None;
					borderBottom.borderType = Text::SpreadSheet::BorderType::None;
					Int32 tmpV = ReadLInt16(&readBuff[i + 14]);
					if (tmpV != 0)
					{
						tmpV = ReadLInt16(&readBuff[i + 14]);
					}
					borderLeft.borderType = (Text::SpreadSheet::BorderType)(tmpV & 0xf);
					borderRight.borderType = (Text::SpreadSheet::BorderType)((tmpV & 0xf0) >> 4);
					borderTop.borderType = (Text::SpreadSheet::BorderType)((tmpV & 0xf00) >> 8);
					borderBottom.borderType = (Text::SpreadSheet::BorderType)((tmpV & 0xf000) >> 12);
					tmpV = ReadLInt16(&readBuff[i + 16]);
					icv = (tmpV & 0x7f);
					if (icv < 8 || icv >= 64)
					{
						borderLeft.borderColor = 0;
					}
					else
					{
						borderLeft.borderColor = status.palette[icv - 8];
					}
					icv = (tmpV & 0x3f80) >> 7;
					if (icv < 8 || icv >= 64)
					{
						borderRight.borderColor = 0;
					}
					else
					{
						borderRight.borderColor = status.palette[icv - 8];
					}
					tmpV = ReadLInt16(&readBuff[i + 18]);
					icv = (tmpV & 0x7f);
					if (icv < 8 || icv >= 64)
					{
						borderTop.borderColor = 0;
					}
					else
					{
						borderTop.borderColor = status.palette[icv - 8];
					}
					icv = (tmpV & 0x3f80) >> 7;
					if (icv < 8 || icv >= 64)
					{
						borderBottom.borderColor = 0;
					}
					else
					{
						borderBottom.borderColor = status.palette[icv - 8];
					}
					if (borderLeft.borderType != Text::SpreadSheet::BorderType::None)
					{
						style->SetBorderLeft(borderLeft);
					}
					if (borderRight.borderType != Text::SpreadSheet::BorderType::None)
					{
						style->SetBorderRight(borderRight);
					}
					if (borderTop.borderType != Text::SpreadSheet::BorderType::None)
					{
						style->SetBorderTop(borderTop);
					}
					if (borderBottom.borderType != Text::SpreadSheet::BorderType::None)
					{
						style->SetBorderBottom(borderBottom);
					}

					icv = (ReadLInt16(&readBuff[i + 22]) & 0x7f);
					if (icv < 8 || icv >= 64)
					{
					}
					else
					{
						style->SetFillColor(status.palette[icv - 8], (Text::SpreadSheet::CellStyle::FillPattern)(readBuff[i + 21] >> 2));
					}
					j = ReadLUInt16(&readBuff[i + 10]);
					switch (j & 7)
					{
					case 0:
						style->SetHAlign(Text::HAlignment::Unknown);
						break;
					case 1:
						style->SetHAlign(Text::HAlignment::Left);
						break;
					case 2:
						style->SetHAlign(Text::HAlignment::Center);
						break;
					case 3:
						style->SetHAlign(Text::HAlignment::Right);
						break;
					case 4:
						style->SetHAlign(Text::HAlignment::Fill);
						break;
					case 5:
						style->SetHAlign(Text::HAlignment::Justify);
						break;
					case 6:
						style->SetHAlign(Text::HAlignment::Unknown);
						break;
					}
					switch ((j & 0x70) >> 4)
					{
					case 0:
						style->SetVAlign(Text::VAlignment::Top);
						break;
					case 1:
						style->SetVAlign(Text::VAlignment::Center);
						break;
					case 2:
						style->SetVAlign(Text::VAlignment::Bottom);
						break;
					case 3:
						style->SetVAlign(Text::VAlignment::Justify);
						break;
					default:
						style->SetVAlign(Text::VAlignment::Unknown);
						break;
					}
					style->SetWordWrap((j & 0x8) != 0);
				}
				break;
			case 0xe1: //INTERFACEHDR
				break;
			case 0xe2: //INTERFACEEND
				break;
			case 0xeb: //MSODRAWINGGROUP
				break;
			case 0xfc: //SST
				{
					UIntOS j = i + 12;
					UIntOS k;
					UInt32 nStr = ReadLUInt32(&readBuff[i + 8]);
					while (nStr-- > 0)
					{
						if (j >= i + 4 + recLeng)
						{
							i += (UIntOS)(4 + recLeng);
							recNo = ReadLUInt16(&readBuff[i]);
							recLeng = ReadLUInt16(&readBuff[i + 2]);
							if (i + 4 + recLeng > readBuffSize)
							{
								if (i >= readBuffSize)
								{
									readBuffSize = 0;
								}
								else
								{
									readBuff.CopyInner(0, i, readBuffSize - i);
									readBuffSize -= i;
								}
								readSize = fd->GetRealData(currOfst, 1048576 - readBuffSize, readBuff.SubArray(readBuffSize));
								if (readSize <= 0)
									break;

								readBuffSize += readSize;
								currOfst += readSize;
								i = 0;
							}
							if (recNo != 0x3c)
								break;
							j = i + 4;
						}
						sb.ClearStr();
						k = ReadUString(&readBuff[j], sb);
						if (j + k > i + 4 + recLeng)
						{
							UInt32 charCnt = ReadLUInt16(&readBuff[j]);
							sb.ClearStr();
							k = ReadUStringPartial(&readBuff[j + 2], i + 4 + recLeng - j - 2, charCnt, sb);
							while (true)
							{
								i += (UIntOS)(4 + recLeng);
								recNo = ReadLUInt16(&readBuff[i]);
								recLeng = ReadLUInt16(&readBuff[i + 2]);
								if (i + 4 + recLeng > readBuffSize)
								{
									readBuff.CopyInner(0, i, readBuffSize - i);
									readBuffSize -= i;
									readSize = fd->GetRealData(currOfst, 1048576 - readBuffSize, readBuff.SubArray(readBuffSize));
									if (readSize <= 0)
										break;

									readBuffSize += readSize;
									currOfst += readSize;
								}
								if (recNo != 0x3c)
									break;
								j = i + 4;
								k = ReadUStringPartial(&readBuff[i + 4], i + 4 + recLeng - j, charCnt, sb);
								if (charCnt <= 0)
									break;
							}
							j += k;
							status.sst.Add(Text::String::New(sb.ToCString()));
						}
						else
						{
							j += k;
							status.sst.Add(Text::String::New(sb.ToCString()));
						}
					}
					j = 0;
				}
				break;
			case 0xff: //EXTSST
				break;
			case 0x13d: //TABID
				break;
			case 0x160: //USESELFS
				break;
			case 0x161: //DSF
				break;
			case 0x1ae: //SUPBOOK
				break;
			case 0x1af: //PROT4REV
				break;
			case 0x1b7: //REFRESHALL
				break;
			case 0x1ba: //???
				break;
			case 0x1bc: //PROT4REVPASS
				break;
			case 0x1c0: //EXCEL9FILE
				break;
			case 0x1c1: //RECALCID
				break;
			case 0x293: //STYLE
				{

				}
				break;
			case 0x41e: //FORMAT
				{
					UInt16 ifmt = ReadLUInt16(&readBuff[i + 4]);
					sb.ClearStr();
					ReadUString(&readBuff[i + 6], sb);
					if (status.formatMap.Put(ifmt, Text::String::New(sb.ToCString())).SetTo(fmt))
					{
						fmt->Release();
					}
				}
				break;
			case 0x809: //BOF
				bofFound = true;
				break;
			case 0x863: //BOOKEXT
				break;
			case 0x87c: //XFCRC
				break;
			case 0x87d: //XFEXT
				{
					UInt16 ixfe = ReadLUInt16(&readBuff[i + 18]);
					Int16 cexts = ReadLInt16(&readBuff[i + 22]);
					UInt32 j;
					NN<Text::SpreadSheet::CellStyle> style;
					if (wb->GetStyle(ixfe).SetTo(style))
					{
						j = 24;
						while (cexts-- > 0 && j < recLeng)
						{
							switch (ReadLInt16(&readBuff[i + j]))
							{
							case 0: //xfextRGBForeColor
								break;
							case 1: //xfextRGBBackColor
								break;
							case 4: //xfextForeColor
								break;
							case 5: //xfextBackColor
								break;
							case 6: //xfextGradientTint
								break;
							case 7: //xfextBorderColorTop
								break;
							case 8: //xfextBorderColorBottom
								break;
							case 9: //xfextBorderColorLeft
								break;
							case 10: //xfextBorderColorRight
								break;
							case 11: //xfextBorderColorDiag
								break;
							case 13: //xfextTextColor
								{
/*									Int16 xclrType = ReadLInt16(&readBuff[i + j + 4]);
									if (xclrType == 1)
									{
										Int16 icv = ReadLInt32(&readBuff[i + j + 8]);
										if (icv >= 64)
										{
										}
										else
										{
											style->SetFontColor(status.palette[icv - 8]);
										}
									}
									else if (xclrType == 2)
									{
										style->SetFontColor(ReadLInt32(&readBuff[i + j + 8]));
									}
									else if (xclrType == 3)
									{
									}*/
								}
								break;
							case 14: //xfextFontScheme
								break;
							case 15: //xfextIndent
								break;
							}
							j += ReadLUInt16(&readBuff[i + j + 2]);
						}
					}
				}
				break;
			case 0x88c: //COMPAT12
				break;
			case 0x88e:	//TABLESTYLES
				break;
			case 0x892: //STYLEEXT
				/////////////////////////////
				break;
			case 0x896: //THEME
				break;
			case 0x897: //GUIDTYPELIB
				break;
			case 0x89a: //MTRSETTINGS
				break;
			case 0x89b: //COMPRESSPICTURES
				break;
			case 0x8a3: //FORCEFULLCALCULATION
				break;
			default:
				readSize = 0;
				break;
			}
			i += (UIntOS)(4 + recLeng);
			if (eofFound)
				break;
		}
		if (i >= readBuffSize)
		{
			readBuffSize = 0;
		}
		else
		{
			readBuff.CopyInner(0, i, readBuffSize - i);
			readBuffSize -= i;
		}
	}
	if (wb->GetDefaultStyle().SetTo(style))
	{
		font = status.fontList.GetItem(0);
		if (font.NotNull())
		{
			style->SetFont(wb->GetFont(0));
		}
	}

	i = status.wsList.GetCount();
	while (i-- > 0)
	{
		NN<WorksheetStatus> wsStatus = status.wsList.GetItemNoCheck(i);
		ParseWorksheet(fd, wsStatus->ofst, wb, wsStatus->ws, status);
		MemFreeNN(wsStatus);
	}
	i = status.sst.GetCount();
	while (i-- > 0)
	{
		OPTSTR_DEL(status.sst.GetItem(i));
	}
	i = status.fontList.GetCount();
	while (i-- > 0)
	{
		font = status.fontList.GetItem(i);
		if (font.SetTo(nnfont))
		{
			nnfont->fontName->Release();
			MemFreeNN(nnfont);
		}
	}
	i = status.formatMap.GetCount();
	while (i-- > 0)
	{
		NN<Text::String> fmt;
		if (status.formatMap.GetItem(i).SetTo(fmt))
		{
			fmt->Release();
		}
	}
	return eofFound;
}

Bool Parser::FileParser::CFBParser::ParseWorksheet(NN<IO::StreamData> fd, UInt64 ofst, NN<Text::SpreadSheet::Workbook> wb, NN<Text::SpreadSheet::Worksheet> ws, NN<WorkbookStatus> status)
{
	Bool eofFound = false;
	Bool bofFound = false;
	UIntOS readBuffSize;
	UIntOS readSize;
	UIntOS i;
	UInt16 recNo;
	UInt16 recLeng;
	UInt64 currOfst = ofst;
	Data::ByteBuffer readBuff(1048576);
	readBuffSize = 0;
	while (!eofFound)
	{
		readSize = fd->GetRealData(currOfst, 1048576 - readBuffSize, readBuff.SubArray(readBuffSize));
		if (readSize <= 0)
			break;
		readBuffSize += readSize;
		currOfst += readSize;
		i = 0;
		while (i < readBuffSize)
		{
			if (i + 4 > readBuffSize)
				break;
			
			if (!bofFound && ReadLUInt16(&readBuff[0]) != 0x809)
				break;
			recNo = ReadLUInt16(&readBuff[i]);
			recLeng = ReadLUInt16(&readBuff[i + 2]);
			if (i + 4 + recLeng > readBuffSize)
				break;
			switch (recNo)
			{
			case 0x6: ////////
				break;
			case 0xa: //EOF
				eofFound = true;
				break;
			case 0xc: //CALCCOUNT
				break;
			case 0xd: //CALCMODE
				break;
			case 0xf: //REFMODE
				break;
			case 0x10: //DELTA
				break;
			case 0x11: //ITERATION
				break;
			case 0x12: //PROTECT
				break;
			case 0x13: //PASSWORD
				break;
			case 0x14: //HEADER
				break;
			case 0x15: //FOOTER
				break;
			case 0x1b: //HORIZONTALPAGEBREAKS
				/////////////////////////////////
				break;
			case 0x1c: //NOTE
				/////////////////////////////////
				break;
			case 0x1d: //SELECTION
				break;
			case 0x26: //LEFTMARGIN
				ws->SetMarginLeft(ReadLDouble(&readBuff[i + 4]));
				break;
			case 0x27: //RIGHTMARGIN
				ws->SetMarginRight(ReadLDouble(&readBuff[i + 4]));
				break;
			case 0x28: //TOPMARGIN
				ws->SetMarginTop(ReadLDouble(&readBuff[i + 4]));
				break;
			case 0x29: //BOTTOMMARGIN
				ws->SetMarginBottom(ReadLDouble(&readBuff[i + 4]));
				break;
			case 0x2a: //PRINTHEADERS
				break;
			case 0x2b: //PRINTGRIDLINES
				break;
			case 0x3c: //CONTINUE
				break;
			case 0x3d: //WINDOW1
				break;
			case 0x41: //PANE
				break;
			case 0x4d: //PLS
				break;
			case 0x55: //DEFCOLWIDTH
				break;
			case 0x5d: //OBJ
				break;
			case 0x5f: //SAVERECALC
				break;
			case 0x63: //OBJPROTECT
				break;
			case 0x7d: //COLINFO
				{
					UInt16 colStart = ReadLUInt16(&readBuff[i + 4]);
					UInt16 colEnd = ReadLUInt16(&readBuff[i + 6]);
					Double w = ReadLUInt16(&readBuff[i + 8]) / 256.0 * 5.25 + 0.05;
					while (colStart <= colEnd)
					{
						ws->SetColWidth(colStart, w, Math::Unit::Distance::DU_POINT);
						colStart++;
					}
				}
				break;
			case 0x80: //GUTS
				break;
			case 0x81: //WSBOOL
				break;
			case 0x82: //GRIDSET
				break;
			case 0x83: //HCENTER
				break;
			case 0x84: //VCENTER
				break;
			case 0x9d: //AUTOFILTERINFO
				break;
			case 0xa1: //SETUP
				ws->SetMarginHeader(ReadLDouble(&readBuff[i + 20]));
				ws->SetMarginFooter(ReadLDouble(&readBuff[i + 28]));
				break;
			case 0xbd: //MULRK
				{
					UInt16 row = ReadLUInt16(&readBuff[i + 4]);
					UInt16 colStart = ReadLUInt16(&readBuff[i + 6]);
					UInt16 colEnd = ReadLUInt16(&readBuff[i + recLeng + 2]);
					UIntOS currI = i + 8;
					while (colStart <= colEnd)
					{
						ws->SetCellDouble(row, colStart, ParseRKNumber(ReadLInt32(&readBuff[currI + 2])));
						ws->SetCellStyle(row, colStart, wb->GetStyle(ReadLUInt16(&readBuff[currI])));

						currI += 6;
						colStart++;
					}
				}
				break;
			case 0xbe: //MULBLANK
				{
					UInt16 row = ReadLUInt16(&readBuff[i + 4]);
					UInt16 colStart = ReadLUInt16(&readBuff[i + 6]);
					UInt16 colEnd = ReadLUInt16(&readBuff[i + recLeng + 2]);
					UIntOS currI = i + 8;
					while (colStart <= colEnd)
					{
						ws->SetCellStyle(row, colStart, wb->GetStyle(ReadLUInt16(&readBuff[currI])));

						currI += 2;
						colStart++;
					}
				}
				break;
			case 0xd7: //DBCELL
				break;
			case 0xdd: //SCENPROTECT
				break;
			case 0xe5: //MERGECELLS
				{
					UInt16 cnt = (UInt16)(ReadLUInt16(&readBuff[i + 4]));
					UInt16 v = 0;
					UIntOS vofst = i + 6;
					while (v < cnt)
					{
						ws->MergeCells(ReadLUInt16(&readBuff[vofst]), ReadLUInt16(&readBuff[vofst + 4]), (UInt32)ReadLUInt16(&readBuff[vofst + 2]) - ReadLUInt16(&readBuff[vofst]) + 1, (UInt32)ReadLUInt16(&readBuff[vofst + 6]) - ReadLUInt16(&readBuff[vofst + 4]) + 1);
						vofst += 8;
						v++;
					}
				}
				break;
			case 0xec: //MSODRAWING
				break;
			case 0xed: //MSODRAWINGSELECTION
				break;
			case 0xef: ///////////////////////////////////
				break;
			case 0xfd: //LABELSST
				ws->SetCellString(ReadLUInt16(&readBuff[i + 4]), ReadLUInt16(&readBuff[i + 6]), Text::String::OrEmpty(status->sst.GetItem(ReadLUInt32(&readBuff[i + 10]))));
				ws->SetCellStyle(ReadLUInt16(&readBuff[i + 4]), ReadLUInt16(&readBuff[i + 6]), wb->GetStyle(ReadLUInt16(&readBuff[i + 8])));
				break;
			case 0x1b6: //TXO
				break;
			case 0x1c2: //???
				break;
			case 0x200: //DIMENSIONS
				break;
			case 0x201: //BLANK
				ws->SetCellStyle(ReadLUInt16(&readBuff[i + 4]), ReadLUInt16(&readBuff[i + 6]), wb->GetStyle(ReadLUInt16(&readBuff[i + 8])));
				break;
			case 0x203: //NUMBER
				ws->SetCellDouble(ReadLUInt16(&readBuff[i + 4]), ReadLUInt16(&readBuff[i + 6]), ReadLDouble(&readBuff[i + 10]));
				ws->SetCellStyle(ReadLUInt16(&readBuff[i + 4]), ReadLUInt16(&readBuff[i + 6]), wb->GetStyle(ReadLUInt16(&readBuff[i + 8])));
				break;
			case 0x207: //STRING

				break;
			case 0x208: //ROW
				ws->SetRowHeight(ReadLUInt16(&readBuff[i + 4]), ReadLInt16(&readBuff[i + 10]) * 0.05);
				break;
			case 0x20b: //INDEX
				break;
			case 0x225: //DEFAULTROWHEIGHT
				break;
			case 0x23e: //WINDOW2
				ws->SetOptions(ReadLUInt16(&readBuff[i + 4]));
				ws->SetZoom(ReadLUInt16(&readBuff[i + 16]));
				break;
			case 0x27e: // RK? ////////////////////////////
				ws->SetCellDouble(ReadLUInt16(&readBuff[i + 4]), ReadLUInt16(&readBuff[i + 6]), ParseRKNumber(ReadLInt32(&readBuff[i + 10])));
				ws->SetCellStyle(ReadLUInt16(&readBuff[i + 4]), ReadLUInt16(&readBuff[i + 6]), wb->GetStyle(ReadLUInt16(&readBuff[i + 8])));
				break;
			case 0x4bc: //SHRFMLA?
				break;
			case 0x809: //BOF
				bofFound = true;
				break;
			default:
				readSize = 0;
				break;
			}
			i += (UIntOS)(4 + recLeng);
			if (eofFound)
				break;
		}
		if (i >= readBuffSize)
		{
			readBuffSize = 0;
		}
		else
		{
			readBuff.CopyInner(0, i, readBuffSize - i);
			readBuffSize -= i;
		}
	}
	return eofFound;
}

UIntOS Parser::FileParser::CFBParser::ReadUString(UnsafeArray<UInt8> buff, NN<Text::StringBuilderUTF8> sb)
{
	UIntOS currOfst = 0;
	UIntOS charCnt = ReadLUInt16(&buff[0]);
	UInt8 flags = buff[2];
	UIntOS fmtCnt;
	UIntOS cchExtRst;
	if ((flags & 12) == 0)
	{
		if (flags & 1)
		{
			NN<Text::String> s = Text::String::NewW((UTF16Char*)&buff[3], charCnt);
			sb->Append(s);
			s->Release();
			currOfst += 3 + charCnt * 2;
		}
		else
		{
			sb->AppendC((UTF8Char*)&buff[3], charCnt);
			currOfst += 3 + charCnt;
		}
	}
	else if ((flags & 12) == 4)
	{
		cchExtRst = ReadLUInt32(&buff[3]);
		if (flags & 1)
		{
			NN<Text::String> s = Text::String::NewW((UTF16Char*)&buff[7], charCnt);
			sb->Append(s);
			s->Release();
			currOfst += 7 + charCnt * 2;
		}
		else
		{
			sb->AppendC((UTF8Char*)&buff[7], charCnt);
			currOfst += 7 + charCnt;
		}
		currOfst += cchExtRst;
	}
	else if ((flags & 12) == 8)
	{
		///////////////////////////////////////
		fmtCnt = ReadLUInt16(&buff[3]);
		if (flags & 1)
		{
			NN<Text::String> s = Text::String::NewW((UTF16Char*)&buff[5], charCnt);
			sb->Append(s);
			s->Release();
			currOfst += 5 + charCnt * 2;
		}
		else
		{
			sb->AppendC((UTF8Char*)&buff[5], charCnt);
			currOfst += 5 + charCnt;
		}
		currOfst += fmtCnt * 4;
	}
	else if ((flags & 12) == 12)
	{
		///////////////////////////////////////
		fmtCnt = ReadLUInt16(&buff[3]);
		cchExtRst = ReadLUInt32(&buff[5]);
		if (flags & 1)
		{
			NN<Text::String> s = Text::String::NewW((UTF16Char*)&buff[9], charCnt);
			sb->Append(s);
			s->Release();
			currOfst += 9 + charCnt * 2;
		}
		else
		{
			sb->AppendC((UTF8Char*)&buff[9], charCnt);
			currOfst += 9 + charCnt;
		}
		currOfst += fmtCnt * 4;
		currOfst += cchExtRst;
	}
	return currOfst;
}

UIntOS Parser::FileParser::CFBParser::ReadUStringPartial(UnsafeArray<UInt8> buff, UIntOS buffSize, InOutParam<UInt32> charCnt, NN<Text::StringBuilderUTF8> sb)
{
	UIntOS currOfst = 0;
	UInt8 flags = buff[0];
	UIntOS thisCnt = charCnt.Get();
	UIntOS fmtCnt;
	UIntOS cchExtRst;
	if ((flags & 12) == 0)
	{
		if (flags & 1)
		{
			if (thisCnt * 2 + 1 > buffSize)
				thisCnt = (buffSize - 1) >> 1;
			NN<Text::String> s = Text::String::NewW((UTF16Char*)&buff[1], thisCnt);
			sb->Append(s);
			s->Release();
			currOfst += 1 + thisCnt * 2;
		}
		else
		{
			if (thisCnt + 1 > buffSize)
				thisCnt = buffSize - 1;
			sb->AppendC((const UTF8Char*)&buff[1], thisCnt);
			currOfst += 1 + thisCnt;
		}
	}
	else if ((flags & 12) == 4)
	{
		cchExtRst = ReadLUInt32(&buff[1]);
		if (flags & 1)
		{
			if (thisCnt * 2 + 1 + cchExtRst > buffSize)
				thisCnt = (buffSize - 1 - cchExtRst) >> 1;
			NN<Text::String> s = Text::String::NewW((UTF16Char*)&buff[5], thisCnt);
			sb->Append(s);
			s->Release();
			currOfst += 5 + thisCnt * 2;
		}
		else
		{
			if (thisCnt + 1 + cchExtRst > buffSize)
				thisCnt = buffSize - 1 - cchExtRst;
			sb->AppendC((UTF8Char*)&buff[5], thisCnt);
			currOfst += 5 + thisCnt;
		}
		currOfst += cchExtRst;
	}
	else if ((flags & 12) == 8)
	{
		///////////////////////////////////////
		fmtCnt = ReadLUInt16(&buff[1]);
		if (flags & 1)
		{
			if (thisCnt * 2 + 3 + (fmtCnt << 2) > buffSize)
				thisCnt = (buffSize - 3 - (fmtCnt << 2)) >> 1;
			NN<Text::String> s = Text::String::NewW((UTF16Char*)&buff[3], thisCnt);
			sb->Append(s);
			s->Release();
			currOfst += 3 + thisCnt * 2;
		}
		else
		{
			if (thisCnt + 3 + (fmtCnt << 2) > buffSize)
				thisCnt = buffSize - 3 - (fmtCnt << 2);
			sb->AppendC((UTF8Char*)&buff[3], thisCnt);
			currOfst += 3 + thisCnt;
		}
		currOfst += fmtCnt * 4;
	}
	else if ((flags & 12) == 12)
	{
		///////////////////////////////////////
		fmtCnt = ReadLUInt16(&buff[1]);
		cchExtRst = ReadLUInt32(&buff[3]);
		if (flags & 1)
		{
			if (thisCnt * 2 + 7 + (fmtCnt << 2) + cchExtRst > buffSize)
				thisCnt = (buffSize - 7 - (fmtCnt << 2) - cchExtRst) >> 1;
			NN<Text::String> s = Text::String::NewW((UTF16Char*)&buff[7], thisCnt);
			sb->Append(s);
			s->Release();
			currOfst += 7 + thisCnt * 2;
		}
		else
		{
			if (thisCnt + 7 + (fmtCnt << 2) + cchExtRst > buffSize)
				thisCnt = buffSize - 7 - (fmtCnt << 2) - cchExtRst;
			sb->AppendC((UTF8Char*)&buff[7], thisCnt);
			currOfst += 7 + thisCnt;
		}
		currOfst += fmtCnt * 4;
		currOfst += cchExtRst;
	}
	charCnt.Set((UInt32)(charCnt.Get() - thisCnt));
	return currOfst;
}

UIntOS Parser::FileParser::CFBParser::ReadUStringB(UnsafeArray<UInt8> buff, NN<Text::StringBuilderUTF8> sb)
{
	UIntOS currOfst = 0;
	UIntOS charCnt = buff[0];
	UInt8 flags = buff[1];
	UIntOS fmtCnt;
	UIntOS cchExtRst;
	if ((flags & 12) == 0)
	{
		if (flags & 1)
		{
			NN<Text::String> s = Text::String::NewW((UTF16Char*)&buff[2], charCnt);
			sb->Append(s);
			s->Release();
			currOfst += 3 + charCnt * 2;
		}
		else
		{
			sb->AppendC((UTF8Char*)&buff[2], charCnt);
			currOfst += 3 + charCnt;
		}
	}
	else if ((flags & 12) == 4)
	{
		cchExtRst = ReadLUInt32(&buff[2]);
		if (flags & 1)
		{
			NN<Text::String> s = Text::String::NewW((UTF16Char*)&buff[6], charCnt);
			sb->Append(s);
			s->Release();
			currOfst += 7 + charCnt * 2;
		}
		else
		{
			sb->AppendC((UTF8Char*)&buff[6], charCnt);
			currOfst += 7 + charCnt;
		}
		currOfst += cchExtRst;
	}
	else if ((flags & 12) == 8)
	{
		///////////////////////////////////////
		fmtCnt = ReadLUInt16(&buff[2]);
		if (flags & 1)
		{
			NN<Text::String> s = Text::String::NewW((UTF16Char*)&buff[4], charCnt);
			sb->Append(s);
			s->Release();
			currOfst += 5 + charCnt * 2;
		}
		else
		{
			sb->AppendC((UTF8Char*)&buff[4], charCnt);
			currOfst += 5 + charCnt;
		}
		currOfst += fmtCnt * 4;
	}
	else if ((flags & 12) == 12)
	{
		///////////////////////////////////////
		fmtCnt = ReadLUInt16(&buff[2]);
		cchExtRst = ReadLUInt32(&buff[4]);
		if (flags & 1)
		{
			NN<Text::String> s = Text::String::NewW((UTF16Char*)&buff[8], charCnt);
			sb->Append(s);
			s->Release();
			currOfst += 9 + charCnt * 2;
		}
		else
		{
			sb->AppendC((UTF8Char*)&buff[8], charCnt);
			currOfst += 9 + charCnt;
		}
		currOfst += fmtCnt * 4;
		currOfst += cchExtRst;
	}
	return currOfst;
}

Double Parser::FileParser::CFBParser::ParseRKNumber(Int32 rkValue)
{
	UInt8 buff[8];
	if ((rkValue & 3) == 0)
	{
		WriteLInt32(&buff[4], rkValue & ~3);
		WriteLInt32(buff, 0);
		return ReadLDouble(buff);
	}
	else if ((rkValue & 3) == 1)
	{
		WriteLInt32(&buff[4], rkValue & ~3);
		WriteLInt32(buff, 0);
		return ReadLDouble(buff) * 0.01;
	}
	else if ((rkValue & 3) == 2)
	{
		return (rkValue >> 2);
	}
	else if ((rkValue & 3) == 3)
	{
		return (rkValue >> 2) * 0.01;
	}
	else
	{
		return 0;
	}
}
