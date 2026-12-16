#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/ByteBuffer.h"
#include "Core/ByteTool_C.h"
#include "IO/VirtualPackageFileFast.h"
#include "IO/StmData/BlockStreamData.h"
#include "Parser/FileParser/CFBParser.h"
#include "Parser/ObjParser/MXDParser.h"
#include "Parser/ObjParser/XLSParser.h"
#include "Text/MyStringW.h"
#include "Text/StringBuilderUTF8.h"

Parser::FileParser::CFBParser::CFBParser()
{
	this->parsers = nullptr;
}

Parser::FileParser::CFBParser::~CFBParser()
{
}

Int32 Parser::FileParser::CFBParser::GetName()
{
	return *(Int32*)"CFBP";
}

void Parser::FileParser::CFBParser::SetParserList(Optional<Parser::ParserList> parsers)
{
	this->parsers = parsers;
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
	Parser::ObjParser::XLSParser xlsParser;
	NN<IO::ParsedObject> nnparsed;
	if (xlsParser.ParseObject(pkg, pkgFile, targetType).SetTo(nnparsed))
	{
		pkg.Delete();
		return nnparsed;
	}
	Parser::ObjParser::MXDParser mxdParser;
	mxdParser.SetParserList(parsers);
	if (mxdParser.ParseObject(pkg, pkgFile, targetType).SetTo(nnparsed))
	{
		pkg.Delete();
		return nnparsed;
	}
	return pkg;
}
