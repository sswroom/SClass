#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/ByteBuffer.h"
#include "Core/ByteTool_C.h"
#include "Data/StringMapNative.hpp"
#include "IO/Path.h"
#include "IO/VirtualPackageFileFast.h"
#include "Parser/ParserList.h"
#include "Parser/FileParser/ZIPParser.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"

#include <stdio.h>

Parser::FileParser::ZIPParser::ZIPParser()
{
	this->codePage = 65001;
	this->parsers = nullptr;
	this->encFact = nullptr;
	this->browser = nullptr;
}

Parser::FileParser::ZIPParser::~ZIPParser()
{
}

Int32 Parser::FileParser::ZIPParser::GetName()
{
	return *(Int32*)"ZIPP";
}

void Parser::FileParser::ZIPParser::SetCodePage(UInt32 codePage)
{
	this->codePage = codePage;
}

void Parser::FileParser::ZIPParser::SetWebBrowser(Optional<Net::WebBrowser> browser)
{
	this->browser = browser;
}

void Parser::FileParser::ZIPParser::SetParserList(Optional<Parser::ParserList> parsers)
{
	this->parsers = parsers;
}

void Parser::FileParser::ZIPParser::SetEncFactory(Optional<Text::EncodingFactory> encFact)
{
	this->encFact = encFact;
}

void Parser::FileParser::ZIPParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::PackageFile)
	{
		selector->AddFilter(CSTR("*.zip"), CSTR("ZIP File"));
	}
	if (t == IO::ParserType::Unknown || t == IO::ParserType::MapLayer)
	{
		selector->AddFilter(CSTR("*.kmz"), CSTR("KMZ File"));
	}
}

IO::ParserType Parser::FileParser::ZIPParser::GetParserType()
{
	return IO::ParserType::PackageFile;
}

typedef struct
{
	Int32 crc;
	UInt32 fnameSize;
	UInt64 compSize;
	UInt64 decSize;
	UInt32 extraSize;
	UInt32 commentSize;
} ZIPInfoEntry;

Optional<IO::ParsedObject> Parser::FileParser::ZIPParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UTF8Char> sptrEnd;
	UInt8 buff[512];
	UInt8 recHdr[64];
	UInt8 z64eocdl[20];
	UInt8 z64eocd[56];
	UInt64 ofst;
	UInt32 recType;
	UIntOS i;
	UInt64 currOfst;
	UInt64 fileSize = fd->GetDataSize();

	if (ReadLInt32(&hdr[0]) != 0x04034b50)
	{
		return nullptr;
	}
	NN<IO::VirtualPackageFile> pf;
	IO::VirtualPackageFile *pf2;
	NN<IO::PackageFile> pf3;
	Text::Encoding enc(this->codePage);
	Text::StringBuilderUTF8 sb;
	Data::DateTime dt;
	Data::StringMapNative<UInt64> ofsts;
	UIntOS ui;
	Bool parseFile = true;
	dt.ToLocalTime();
	NEW_CLASSNN(pf, IO::VirtualPackageFileFast(fd->GetFullName()));

	if (fd->GetRealData(fileSize - 64, 64, BYTEARR(recHdr)) == 64)
	{
		i = 64 - 22;
		while (ReadMUInt32(&recHdr[i]) != 0x504B0506)
		{
			if (i == 0)
			{
				break;
			}
			i--;
		}
		recType = ReadMUInt32(&recHdr[i]);
		if (recType == 0x504B0506)
		{
			UInt32 sizeOfDir = ReadLUInt32(&recHdr[i + 12]);
			UInt32 ofstOfDir = ReadLUInt32(&recHdr[i + 16]);
			if (sizeOfDir == 0xffffffff || ofstOfDir == 0xffffffff)
			{
				fd->GetRealData(fileSize - 42, 20, BYTEARR(z64eocdl));

				if (ReadMUInt32(z64eocdl) == 0x504B0607)
				{
					UInt64 z64eocdOfst = ReadLUInt64(&z64eocdl[8]);
					fd->GetRealData(z64eocdOfst, 56, BYTEARR(z64eocd));
					if (ReadMUInt32(z64eocd) == 0x504B0606)
					{
						UInt64 cdSize = ReadLUInt64(&z64eocd[40]);
						UInt64 cdOfst = ReadLUInt64(&z64eocd[48]);
						if (cdSize <= 1048576)
						{
							Data::ByteBuffer cdBuff((UIntOS)cdSize);
							fd->GetRealData(cdOfst, (UIntOS)cdSize, cdBuff);
							ParseCentDir(pf, enc, fd, cdBuff, cdOfst);
						}
						else
						{
							Data::ByteBuffer cdBuff(1048576);
							UIntOS buffSize = 0;
							ofst = 0;
							while (ofst < cdSize)
							{
								if (1048576 < cdSize - ofst)
								{
									i = fd->GetRealData(cdOfst + ofst + buffSize, 1048576 - buffSize, cdBuff.SubArray(buffSize));
									buffSize += i;
								}
								else
								{
									i = fd->GetRealData(cdOfst + ofst + buffSize, (UIntOS)(cdSize - ofst), cdBuff.SubArray(buffSize));
									buffSize += i;
								}
								if (i == 0)
								{
									break;
								}
								i = ParseCentDir(pf, enc, fd, cdBuff.WithSize(buffSize), cdOfst + ofst);
								if (i == 0)
								{
									break;
								}
								if (i == buffSize)
								{
									ofst += i;
									buffSize = 0;
								}
								else
								{
									ofst += i;
									cdBuff.CopyInner(0, i, buffSize - i);
									buffSize -= i;
								}
							}
						}

						parseFile = false;
					}
				}
			}
			else
			{
				Data::ByteBuffer centDir(sizeOfDir);
				if (fd->GetRealData(ofstOfDir, sizeOfDir, centDir) == sizeOfDir)
				{
					ParseCentDir(pf, enc, fd, centDir, 0);
					parseFile = false;
				}
			}
		}
	}

	if (parseFile)
	{
		ZIPInfoEntry *zipInfo;
		ZIPInfoEntry *zipInfo2;
		Data::StringMapObj<ZIPInfoEntry*> zipInfos;

		printf("ZIPParser: Scan file\r\n");
		fd->GetRealData(fileSize - 22, 22, BYTEARR(buff));
		if (ReadLInt32(buff) == 0x06054b50)
		{
			currOfst = ReadLUInt32(&buff[16]);
			if (currOfst > 0 && currOfst < fileSize - 6)
			{
				while (true)
				{
					if (currOfst >= fileSize)
					{
						break;
					}
					fd->GetRealData(currOfst, 512, BYTEARR(buff));
					if (ReadLInt32(buff) == 0x08074b50)
					{
						currOfst += 16;
					}
					else if (ReadLInt32(buff) == 0x02014b50)
					{
						UInt16 flags = ReadLUInt16(&buff[8]);
						zipInfo = MemAlloc(ZIPInfoEntry, 1);
						zipInfo->crc = ReadLInt32(&buff[16]);
						zipInfo->compSize = ReadLUInt32(&buff[20]);
						zipInfo->decSize = ReadLUInt32(&buff[24]);
						zipInfo->fnameSize = ReadLUInt16(&buff[28]);
						zipInfo->extraSize = ReadLUInt16(&buff[30]);
						zipInfo->commentSize = ReadLUInt16(&buff[32]);
						if (flags & 0x800)
						{
							sptr = Text::StrConcatC(sbuff, &buff[46], zipInfo->fnameSize);
						}
						else
						{
							sptr = enc.UTF8FromBytes(sbuff, &buff[46], zipInfo->fnameSize, 0);
						}
						zipInfo2 = zipInfos.Put(CSTRZP(sbuff, sptr), zipInfo);
						if (zipInfo2)
						{
							MemFree(zipInfo2);
						}
						currOfst += 46 + zipInfo->fnameSize + zipInfo->extraSize + zipInfo->commentSize;
					}
					else if (ReadLInt32(buff) == 0x06054b50)
					{
						break;
					}
					else
					{
						break;
					}
				}
			}
		}

		currOfst = 0;
		while (true)
		{
			if (currOfst >= fileSize)
			{
				pf.Delete();
				return nullptr;
			}
			fd->GetRealData(currOfst, 512, BYTEARR(buff));
			if (ReadLInt32(buff) == 0x04034b50)
			{
				UInt32 fnameSize = ReadLUInt16(&buff[26]);
				UInt32 extraSize = ReadLUInt16(&buff[28]);
				UInt32 compMeth = ReadLUInt16(&buff[8]);
				UInt64 dataSize = ReadLUInt32(&buff[18]);
	//			UInt64 decompSize = ReadLUInt32(&buff[22]);
				UInt16 modTime = ReadLUInt16(&buff[10]);
				UInt16 modDate = ReadLUInt16(&buff[12]);
				Data::Timestamp accTime = nullptr;
				Data::Timestamp createTime = nullptr;
				dt.ToLocalTime();
				dt.SetMSDOSTime(modDate, modTime);
				UIntOS extraStart = 30 + fnameSize;
				UIntOS extraEnd = extraStart + extraSize;
				UInt16 extraHdr;
				UInt16 extraData;
				UInt32 unixAttr = 0;
				while (extraStart < extraEnd)
				{
					extraHdr = ReadLUInt16(&buff[extraStart]);
					extraData = ReadLUInt16(&buff[extraStart + 2]);
					if (extraHdr == 0x5455)
					{
						dt.SetUnixTimestamp(ReadLUInt32(&buff[extraStart + 5]));
						if (extraData >= 13) accTime = Data::Timestamp::FromEpochSec(ReadLUInt32(&buff[extraStart + 9]), Data::DateTimeUtil::GetLocalTzQhr());
						if (extraData >= 17) accTime = Data::Timestamp::FromEpochSec(ReadLUInt32(&buff[extraStart + 13]), Data::DateTimeUtil::GetLocalTzQhr());
					}
					else if (extraHdr == 1)
					{
						if (extraData >= 16)
						{
							dataSize = ReadLUInt64(&buff[extraStart + 4]);
	//						decompSize = ReadLUInt64(&buff[extraStart + 12]);
						}
					}
					else if (extraHdr == 10 && extraData >= 32 && ReadLUInt16(&buff[extraStart + 8]) == 1)
					{
						dt.SetValueFILETIME(&buff[extraStart + 12]);
						accTime = Data::Timestamp::FromFILETIME(&buff[extraStart + 20], Data::DateTimeUtil::GetLocalTzQhr());
						createTime = Data::Timestamp::FromFILETIME(&buff[extraStart + 28], Data::DateTimeUtil::GetLocalTzQhr());
					}
					else
					{
						modDate = 0;
					}
					extraStart += (UIntOS)extraData + 4;
				}
				if (buff[30 + fnameSize - 1] == '/')
				{
					sptrEnd = enc.UTF8FromBytes(sbuff, &buff[30], fnameSize - 1, 0);
					zipInfo = zipInfos.Get(CSTRZP(sbuff, sptrEnd));
					if (zipInfo && (zipInfo->compSize != 0xffffffff))
					{
						dataSize = zipInfo->compSize;
					}
					pf2 = pf.Ptr();
					sptr = sbuff;
					sb.ClearStr();
					sb.Append(fd->GetFullName());
					while (true)
					{
						i = Text::StrIndexOfChar(sptr, '/');
						if (i != INVALID_INDEX)
						{
							sptr[i] = 0;
							sb.AppendChar(IO::Path::PATH_SEPERATOR, 1);
							sb.AppendC(sptr, i);
							if (!pf2->GetPackFile({sptr, i}).SetTo(pf3))
							{
								NEW_CLASSNN(pf3, IO::VirtualPackageFileFast(sb.ToCString()));
								pf2->AddPack(pf3, {sptr, i}, Data::Timestamp(dt.ToInstant(), dt.GetTimeZoneQHR()), accTime, createTime, unixAttr);
							}
							pf2 = (IO::VirtualPackageFile*)pf3.Ptr();
							sptr = &sptr[i + 1];
						}
						else
						{
							sb.AppendC(UTF8STRC("\\"));
							sb.AppendC(sptr, (UIntOS)(sptrEnd - sptr));
							if (!pf2->GetPackFile({sptr, (UIntOS)(sptrEnd - sptr)}).SetTo(pf3))
							{
								NEW_CLASSNN(pf3, IO::VirtualPackageFileFast(sb.ToCString()));
								pf2->AddPack(pf3, CSTRZP(sptr, sptrEnd), Data::Timestamp(dt.ToInstant(), dt.GetTimeZoneQHR()), accTime, createTime, unixAttr);
							}
							break;
						}
					}
					currOfst += 30 + fnameSize + extraSize + dataSize;
				}
				else
				{
					IO::PackFileItem::CompressInfo compInfo;
					sptrEnd = enc.UTF8FromBytes(sbuff, &buff[30], fnameSize, 0);
					ofsts.Put(CSTRZP(sbuff, sptrEnd), currOfst + 30 + fnameSize + extraSize);
					zipInfo = zipInfos.Get(CSTRZP(sbuff, sptrEnd));
					if (zipInfo && (zipInfo->compSize != 0xffffffff))
					{
						dataSize = zipInfo->compSize;
					}
					pf2 = pf.Ptr();
					sptr = sbuff;
					sb.ClearStr();
					sb.Append(fd->GetFullName());
					while (true)
					{
						i = Text::StrIndexOfChar(sptr, '/');
						if (i != INVALID_INDEX)
						{
							sptr[i] = 0;
							sb.AppendChar(IO::Path::PATH_SEPERATOR, 1);
							sb.AppendC(sptr, i);
							if (!pf2->GetPackFile({sptr, i}).SetTo(pf3))
							{
								NEW_CLASSNN(pf3, IO::VirtualPackageFileFast(sb.ToCString()));
								pf2->AddPack(pf3, {sptr, i}, Data::Timestamp(dt.ToInstant(), dt.GetTimeZoneQHR()), accTime, createTime, unixAttr);
							}
							pf2 = (IO::VirtualPackageFile*)pf3.Ptr();
							sptr = &sptr[i + 1];
						}
						else
						{
							break;
						}
					}

					if (compMeth == 0)
					{
						pf2->AddData(fd, currOfst, dataSize, IO::PackFileItem::HeaderType::Zip, CSTRZP(sptr, sptrEnd), Data::Timestamp(dt.ToInstant(), dt.GetTimeZoneQHR()), accTime, createTime, unixAttr);
					}
					else
					{
						compInfo.checkMethod = Crypto::Hash::HashType::CRC32R_IEEE;
						if (zipInfo)
						{
							WriteMInt32(compInfo.checkBytes, zipInfo->crc);
							compInfo.compExtras = 0;
							compInfo.compExtraSize = 0;
							compInfo.compFlags = 0;
							if (compMeth == 8)
							{
								compInfo.compMethod = Data::Compress::Decompressor::CM_DEFLATE;
							}
							else
							{
								compInfo.compMethod = Data::Compress::Decompressor::CM_UNKNOWN;
							}
							compInfo.decSize = zipInfo->decSize;
						}
						else
						{
							WriteMInt32(compInfo.checkBytes, ReadLInt32(&buff[14]));
							compInfo.compExtras = 0;
							compInfo.compExtraSize = 0;
							compInfo.compFlags = 0;
							if (compMeth == 8)
							{
								compInfo.compMethod = Data::Compress::Decompressor::CM_DEFLATE;
							}
							else
							{
								compInfo.compMethod = Data::Compress::Decompressor::CM_UNKNOWN;
							}
							compInfo.decSize = ReadLUInt32(&buff[22]);
						}
						pf2->AddCompData(fd, currOfst, dataSize, IO::PackFileItem::HeaderType::Zip, &compInfo, CSTRZP(sptr, sptrEnd), Data::Timestamp(dt.ToInstant(), dt.GetTimeZoneQHR()), accTime, createTime, unixAttr);
					}
					currOfst += 30 + fnameSize + extraSize + dataSize;
				}
			}
			else if (ReadLInt32(buff) == 0x02014b50)
			{
				UInt32 fnameSize = ReadLUInt16(&buff[28]);
				UInt32 extraSize = ReadLUInt16(&buff[30]);
				UInt32 commentSize = ReadLUInt16(&buff[32]);
	//			UInt32 dataSize = ReadLUInt32(&buff[20]);
				currOfst += 46 + fnameSize + extraSize + commentSize;
			}
			else if (ReadLInt32(buff) == 0x06054b50)
			{
				break;
			}
			else if (ReadLInt32(buff) == 0x08074b50)
			{
				currOfst += 16;
			}
			else
			{
				currOfst = 0;
				break;
			}
		}
		NN<const Data::ArrayListObj<ZIPInfoEntry*>> zipInfoList = zipInfos.GetValues();
		ui = zipInfoList->GetCount();
		while (ui-- > 0)
		{
			zipInfo = zipInfoList->GetItem(ui);
			MemFree(zipInfo);
		}
	}

	NN<Parser::ParserList> parsers;
	if (targetType != IO::ParserType::PackageFile && this->parsers.SetTo(parsers))
	{
		NN<IO::ParsedObject> newObj;
		if (parsers->ParseObjectType(pf, targetType).SetTo(newObj))
		{
			pf.Delete();
			return newObj;
		}
	}
	return pf;
}

UIntOS Parser::FileParser::ZIPParser::ParseCentDir(NN<IO::VirtualPackageFile> pf, NN<Text::Encoding> enc, NN<IO::StreamData> fd, Data::ByteArrayR buff, UInt64 ofst)
{
	IO::VirtualPackageFile *pf2;
	NN<IO::PackageFile> pf3;
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UTF8Char> sptrEnd;
	UInt16 flags;
	UInt16 compMeth;
	UInt64 compSize;
	UInt64 uncompSize;
	UInt16 fnameLen;
	UInt16 extraLen;
	UInt16 commentLen;
	UInt32 recType;
	UInt32 extAttr;
	UInt32 unixAttr;
	Data::Timestamp modTime;
	Data::Timestamp accTime;
	Data::Timestamp createTime;
	UIntOS i;
	UIntOS j;
	i = 0;
	while (i < buff.GetSize())
	{
		if (i + 46 > buff.GetSize())
		{
			return i;
		}
		recType = ReadMUInt32(&buff[i]);
		if (recType != 0x504B0102)
		{
			break;
		}
		flags = ReadLUInt16(&buff[i + 8]);
		compMeth = ReadLUInt16(&buff[i + 10]);
		compSize = ReadLUInt32(&buff[i + 20]);
		uncompSize = ReadLUInt32(&buff[i + 24]);
		fnameLen = ReadLUInt16(&buff[i + 28]);
		extraLen = ReadLUInt16(&buff[i + 30]);
		commentLen = ReadLUInt16(&buff[i + 32]);
		extAttr = ReadLUInt32(&buff[i + 38]);
		if (buff[i + 7] == 3)
		{
			unixAttr = extAttr >> 16;
		}
		else
		{
			unixAttr = 0x124;
			if ((extAttr & 1) == 0)
				unixAttr |= 0x92;
			if (extAttr & 16)
				unixAttr |= 0x4000 | 0x49;
		}
		ofst = ReadLUInt32(&buff[i + 42]);
		modTime = Data::Timestamp::FromMSDOSTime(ReadLUInt16(&buff[i + 14]), ReadLUInt16(&buff[i + 12]), Data::DateTimeUtil::GetLocalTzQhr());
		accTime = nullptr;
		createTime = nullptr;

		if (i + 46 + (UIntOS)fnameLen + extraLen + commentLen > buff.GetSize())
		{
			return i;
		}
		if (extraLen > 0)
		{
			const UInt8 *extraBuff = &buff[i + 46 + (UIntOS)fnameLen];
			j = 0;
			UInt16 extraTag;
			UInt16 extraSize;
			while (j + 4 <= extraLen)
			{
				extraTag = ReadLUInt16(&extraBuff[j]);
				extraSize = ReadLUInt16(&extraBuff[j + 2]);
				if (extraTag == 1)
				{
					const UInt8 *zip64Info = &extraBuff[j + 4];
					if (uncompSize == 0xffffffff)
					{
						uncompSize = ReadLUInt64(zip64Info);
						zip64Info += 8;
					}
					if (compSize == 0xffffffff)
					{
						compSize = ReadLUInt64(zip64Info);
						zip64Info += 8;
					}
					if (ofst == 0xffffffff)
					{
						ofst = ReadLUInt64(zip64Info);
						zip64Info += 8;
					}
				}
				else if (extraTag == 0x5455)
				{
					modTime = Data::Timestamp::FromEpochSec(ReadLUInt32(&extraBuff[j + 5]), Data::DateTimeUtil::GetLocalTzQhr());
					if (extraSize >= 13) accTime = Data::Timestamp::FromEpochSec(ReadLUInt32(&extraBuff[j + 9]), Data::DateTimeUtil::GetLocalTzQhr());
					if (extraSize >= 17) createTime = Data::Timestamp::FromEpochSec(ReadLUInt32(&extraBuff[j + 13]), Data::DateTimeUtil::GetLocalTzQhr());
				}
				else if (extraTag == 10 && extraSize >= 32 && ReadLUInt16(&extraBuff[j + 8]) == 1)
				{
					modTime = Data::Timestamp::FromFILETIME(&extraBuff[j + 12], Data::DateTimeUtil::GetLocalTzQhr());
					accTime = Data::Timestamp::FromFILETIME(&extraBuff[j + 20], Data::DateTimeUtil::GetLocalTzQhr());
					createTime = Data::Timestamp::FromFILETIME(&extraBuff[j + 28], Data::DateTimeUtil::GetLocalTzQhr());
				}
				j += 4 + (UIntOS)extraSize;
			}
		}
		if (flags & 0x800)
		{
			sptrEnd = Text::StrConcatC(sbuff, &buff[i + 46], fnameLen);
		}
		else
		{
			sptrEnd = enc->UTF8FromBytes(sbuff, &buff[i + 46], fnameLen, 0);
		}
		if (sptrEnd[-1] == '/')
		{
			sptrEnd--;
			*sptrEnd = 0;
			pf2 = pf.Ptr();
			sptr = sbuff;
			while (true)
			{
				j = Text::StrIndexOfChar(sptr, '/');
				if (j != INVALID_INDEX)
				{
					sptr[j] = 0;
					if (!pf2->GetPackFile({sptr, j}).SetTo(pf3))
					{
						NEW_CLASSNN(pf3, IO::VirtualPackageFileFast(CSTRZP(sbuff, &sptr[j])));
						pf2->AddPack(pf3, {sptr, j}, modTime, accTime, createTime, unixAttr);
					}
					pf2 = (IO::VirtualPackageFile*)pf3.Ptr();
					sptr[j] = '/';
					sptr = &sptr[j + 1];
				}
				else
				{
					if (!pf2->GetPackFile({sptr, (UIntOS)(sptrEnd - sptr)}).SetTo(pf3))
					{
						NEW_CLASSNN(pf3, IO::VirtualPackageFileFast(CSTRZP(sbuff, sptrEnd)));
						pf2->AddPack(pf3, CSTRZP(sptr, sptrEnd), modTime, accTime, createTime, unixAttr);
					}
					break;
				}
			}
		}
		else
		{
			IO::PackFileItem::CompressInfo compInfo;
			pf2 = pf.Ptr();
			sptr = sbuff;
			while (true)
			{
				j = Text::StrIndexOfChar(sptr, '/');
				if (j != INVALID_INDEX)
				{
					sptr[j] = 0;
					if (!pf2->GetPackFile({sptr, j}).SetTo(pf3))
					{
						NEW_CLASSNN(pf3, IO::VirtualPackageFileFast(CSTRZP(sbuff, &sptr[j])));
						pf2->AddPack(pf3, {sptr, j}, modTime, accTime, createTime, unixAttr);
					}
					pf2 = (IO::VirtualPackageFile*)pf3.Ptr();
					sptr[j] = '/';
					sptr = &sptr[j + 1];
				}
				else
				{
					break;
				}
			}
/*			UIntOS hdrLen = 30 + (UIntOS)fnameLen;
			if (compSize >= 0xffffffffLL || uncompSize >= 0xffffffffLL)
			{
				hdrLen += 4;
				if (compSize >= 0xffffffffLL)
					hdrLen += 8;
				if (uncompSize >= 0xffffffffLL)
					hdrLen += 8;
			}*/
			if (compMeth == 0)
			{
				pf2->AddData(fd, ofst, compSize, IO::PackFileItem::HeaderType::Zip, CSTRZP(sptr, sptrEnd), modTime, accTime, createTime, unixAttr);
			}
			else
			{
				compInfo.checkMethod = Crypto::Hash::HashType::CRC32R_IEEE;
				WriteMInt32(compInfo.checkBytes, ReadLInt32(&buff[i + 16]));
				compInfo.compExtras = 0;
				compInfo.compExtraSize = 0;
				compInfo.compFlags = 0;
				if (compMeth == 8)
				{
					compInfo.compMethod = Data::Compress::Decompressor::CM_DEFLATE;
				}
				else
				{
					compInfo.compMethod = Data::Compress::Decompressor::CM_UNKNOWN;
				}
				compInfo.decSize = uncompSize;
				pf2->AddCompData(fd, ofst, compSize, IO::PackFileItem::HeaderType::Zip, &compInfo, CSTRZP(sptr, sptrEnd), modTime, accTime, createTime, unixAttr);
			}
		}

		i += 46 + (UIntOS)fnameLen + extraLen + commentLen;
	}
	return i;
}
