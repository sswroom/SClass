#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "Data/StringUTF8Map.hpp"
#include "IO/Path.h"
#include "IO/VirtualPackageFileFast.h"
#include "Parser/FileParser/RAR5Parser.h"

const UInt8 *Parser::FileParser::RAR5Parser::ReadVInt(const UInt8 *buffPtr, UInt64 *val)
{
	UInt64 v = 0;
	IntOS sh = 0;
	UInt8 b;
	while (true)
	{
		b = *buffPtr++;
		v |= ((UInt64)(b & 0x7f)) << sh;
		if ((b & 0x80) == 0)
		{
			break;
		}
		sh += 7;
	}
	*val = v;
	return buffPtr;
}

Parser::FileParser::RAR5Parser::RAR5Parser()
{
}

Parser::FileParser::RAR5Parser::~RAR5Parser()
{
}

Int32 Parser::FileParser::RAR5Parser::GetName()
{
	return *(Int32*)"RAR5";
}

void Parser::FileParser::RAR5Parser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::PackageFile)
	{
		selector->AddFilter(CSTR("*.rar"), CSTR("RAR File"));
	}
}

IO::ParserType Parser::FileParser::RAR5Parser::GetParserType()
{
	return IO::ParserType::PackageFile;
}

Optional<IO::ParsedObject> Parser::FileParser::RAR5Parser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	UInt8 buff[512];
	const UInt8 *buffPtr;
	const UInt8 *nextPtr;
	const UInt8 *extraEnd;
	UInt64 iVal;
	UInt64 headerFlags;
	UInt64 currOfst = 8;
	UInt64 endOfst = fd->GetDataSize();
	UInt32 headerSize;
	UInt64 extraSize;
	UInt64 dataSize;
	UInt32 headerType;

	if (ReadLInt32(&hdr[0]) != 0x21726152 || ReadLInt32(&hdr[4]) != 0x0001071A)
	{
		return nullptr;
	}
	NN<IO::VirtualPackageFile> pf;
	Data::DateTime dt;
	dt.ToLocalTime();
	NEW_CLASSNN(pf, IO::VirtualPackageFileFast(fd->GetFullName()));

	while (currOfst + 8 <= endOfst)
	{
		fd->GetRealData(currOfst, 512, BYTEARR(buff));
		buffPtr = buff + 4;
		buffPtr = ReadVInt(buffPtr, &iVal);
		if (iVal >= 1048576 * 2)
		{
			pf.Delete();
			return nullptr;
		}
		headerSize = (UInt32)(iVal + (UIntOS)(buffPtr - buff));
		buffPtr = ReadVInt(buffPtr, &iVal);
		if (iVal > 5)
		{
			pf.Delete();
			return nullptr;
		}
		headerType = (UInt32)iVal;
		buffPtr = ReadVInt(buffPtr, &iVal);
		headerFlags = iVal;
		extraSize = 0;
		if (headerFlags & 1)
		{
			buffPtr = ReadVInt(buffPtr, &extraSize); //extraSize;
		}
		if (headerFlags & 2)
		{
			buffPtr = ReadVInt(buffPtr, &iVal);
			dataSize = iVal;
		}
		else
		{
			dataSize = 0;
		}

		if (headerType == 2)
		{
			UInt64 compInfo;
			UInt64 unpackedSize;
			UInt32 dataCRC = 0;
			buffPtr = ReadVInt(buffPtr, &headerFlags);
			buffPtr = ReadVInt(buffPtr, &unpackedSize);
			buffPtr = ReadVInt(buffPtr, &iVal); //Attributes
			dt.SetTicks(0);
			if (headerFlags & 2)
			{
				dt.SetUnixTimestamp(ReadLUInt32(buffPtr));
				buffPtr += 4;
			}
			if (headerFlags & 4)
			{
				dataCRC = ReadLUInt32(buffPtr);
				buffPtr += 4;
			}
			buffPtr = ReadVInt(buffPtr, &compInfo);
			buffPtr = ReadVInt(buffPtr, &iVal); //host OS
			buffPtr = ReadVInt(buffPtr, &iVal); //name length
			sptr = Text::StrConcatC(sbuff, buffPtr, (UIntOS)iVal); //name
			buffPtr += iVal; //name

			extraEnd = buffPtr + (IntOS)extraSize;
			if (extraEnd <= buff + headerSize)
			{
				while (buffPtr < extraEnd)
				{
					buffPtr = ReadVInt(buffPtr, &extraSize);
					nextPtr = buffPtr + extraSize;
					if (nextPtr > extraEnd)
					{
						break;
					}
					buffPtr = ReadVInt(buffPtr, &iVal);
					if (iVal == 1)
					{
					}
					else if (iVal == 2)
					{
					}
					else if (iVal == 3)
					{
						buffPtr = ReadVInt(buffPtr, &headerFlags);
						if (headerFlags & 2)
						{
							if (headerFlags & 1)
							{
								dt.SetUnixTimestamp(ReadLUInt32(buffPtr));
								buffPtr += 4;
							}
							else
							{
								dt.SetValueFILETIME((void*)buffPtr);
								buffPtr += 8;
							}
						}
					}
					else if (iVal == 4)
					{
					}
					else if (iVal == 5)
					{
					}
					else if (iVal == 6)
					{
					}
					else if (iVal == 7)
					{
					}
					buffPtr = nextPtr;
				}
			}

	/*		sb->AppendC(UTF8STRC("\r\nCompression version = "));
			sb->AppendU32(iVal & 0x3f);
			sb->AppendC(UTF8STRC("\r\nCompression Solid Flag = "));
			sb->AppendU32((iVal & 0x40) >> 6);
			sb->AppendC(UTF8STRC("\r\nCompression method = "));
			sb->AppendU32((iVal & 0x380) >> 7);
			sb->AppendC(UTF8STRC("\r\nCompression dir size = "));
			sb->AppendU32((iVal & 0x3c00) >> 10);*/
			if (((compInfo & 0x380) >> 7) == 0)
			{
				pf->AddData(fd, currOfst + headerSize, dataSize, IO::PackFileItem::HeaderType::No, CSTRZP(sbuff, sptr), Data::Timestamp(dt.ToInstant(), dt.GetTimeZoneQHR()), nullptr, nullptr, 0);
			}
			else
			{
				IO::PackFileItem::CompressInfo cinfo;
				cinfo.checkMethod = Crypto::Hash::HashType::CRC32R_IEEE;
				WriteMUInt32(cinfo.checkBytes, dataCRC);
				cinfo.compExtras = 0;
				cinfo.compExtraSize = 0;
				cinfo.compFlags = (Int32)compInfo;
				cinfo.compMethod = Data::Compress::Decompressor::CM_UNKNOWN;
				cinfo.decSize = unpackedSize;
				pf->AddCompData(fd, currOfst + headerSize, dataSize, IO::PackFileItem::HeaderType::No, &cinfo, CSTRZP(sbuff, sptr), Data::Timestamp(dt.ToInstant(), dt.GetTimeZoneQHR()), nullptr, nullptr, 0);
			}
		}
		currOfst += headerSize + dataSize;
	}

	return pf;
}
