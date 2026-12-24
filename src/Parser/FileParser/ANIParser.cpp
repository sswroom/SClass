#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/ByteBuffer.h"
#include "Core/ByteTool_C.h"
#include "Parser/FileParser/ANIParser.h"
#include "Media/ImageList.h"
#include "Text/Encoding.h"

Parser::FileParser::ANIParser::ANIParser()
{
}

Parser::FileParser::ANIParser::~ANIParser()
{
}

Int32 Parser::FileParser::ANIParser::GetName()
{
	return *(Int32*)"ANIP";
}

void Parser::FileParser::ANIParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::ImageList)
	{
		selector->AddFilter(CSTR("*.ani"), CSTR("ANI File"));
	}
}

IO::ParserType Parser::FileParser::ANIParser::GetParserType()
{
	return IO::ParserType::ImageList;
}

Optional<IO::ParsedObject> Parser::FileParser::ANIParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	UInt8 riffHdr[24];
	UInt32 aniSize;
	NN<Media::ImageList> imgList;
	UIntOS buffSize;
	UIntOS buffOfst;
	UInt32 tmp;
	UInt32 displayRate = 0;
	UInt32 nFrames = 0;
	Optional<Media::ImageList> currImage = nullptr;
	NN<Media::ImageList> nncurrImage;

	if (ReadNUInt32(&hdr[0]) != *(UInt32*)"RIFF" || ReadNUInt32(&hdr[8]) != *(UInt32*)"ACON")
	{
		return nullptr;
	}
	aniSize = ReadLUInt32(&hdr[4]) + 8;
	UIntOS currOfst = 12;
	NEW_CLASSNN(imgList, Media::ImageList(fd->GetFullName()));

	while (currOfst < aniSize)
	{
		fd->GetRealData(currOfst, 12, BYTEARR(riffHdr));
		if (ReadNUInt32(&riffHdr[0]) == *(UInt32*)"LIST" && ReadNUInt32(&riffHdr[8]) == *(UInt32*)"INFO")
		{
			buffSize = ReadLUInt32(&riffHdr[4]) - 4;
			Data::ByteBuffer buff(buffSize);
			buffOfst = 0;
			fd->GetRealData(currOfst + 12, buffSize, buff);
			while (buffOfst < buffSize)
			{
				tmp = *(UInt32*)&buff[buffOfst];
				if (tmp == *(UInt32*)"INAM")
				{
					sptr = Text::StrConcatC(sbuff, &buff[buffOfst + 8], *(UInt32*)&buff[buffOfst + 4]);
					imgList->SetValueStr(Media::ImageList::ValueType::DocumentName, CSTRZP(sbuff, sptr));
				}
				else if (tmp == *(UInt32*)"IART")
				{
					sptr = Text::StrConcatC(sbuff, &buff[buffOfst + 8], *(UInt32*)&buff[buffOfst + 4]);
					imgList->SetValueStr(Media::ImageList::ValueType::Author, CSTRZP(sbuff, sptr));
				}
				buffOfst += *(UInt32*)&buff[buffOfst + 4] + 8;
				if (buffOfst & 1)
				{
					buffOfst += 1;
				}
			}
		}
		else if (ReadNUInt32(&riffHdr[0]) == *(UInt32*)"anih")
		{
			buffSize = ReadLUInt32(&riffHdr[4]);
			Data::ByteBuffer buff(buffSize);
			fd->GetRealData(currOfst + 8, buffSize, buff);
			displayRate = ReadLUInt32(&buff[28]);
			nFrames = ReadLUInt32(&buff[4]);
		}
		else if (ReadNUInt32(&riffHdr[0]) == *(UInt32*)"LIST" && ReadNUInt32(&riffHdr[8]) == *(UInt32*)"fram")
		{
			buffSize = ReadLUInt32(&riffHdr[4]) - 4;
			Data::ByteBuffer buff(8);
			buffOfst = 0;
			while (buffOfst < buffSize)
			{
				fd->GetRealData(currOfst + 12 + buffOfst, 8, buff);
				tmp = *(UInt32*)&buff[0];
				if (tmp == *(UInt32*)"icon")
				{
					NN<Media::Image> img;
					if (currImage.SetTo(nncurrImage))
					{
						if (nncurrImage->GetImage2(0, 0).SetTo(img))
						{
							imgList->AddImage(img->Clone(), MulDivU32(displayRate, 1000, 60));
						}
						currImage.Delete();
					}
					NN<IO::StreamData> data = fd->GetPartialData(currOfst + 20 + buffOfst, *(UInt32*)&buff[4]);
					currImage = Optional<Media::ImageList>::ConvertFrom(this->icop.ParseFile(data, pkgFile, IO::ParserType::ImageList));
					data.Delete();
				}

				buffOfst += ReadLUInt32(&buff[4]) + 8;
				if (buffOfst & 1)
				{
					buffOfst += 1;
				}
			}

			if (currImage.SetTo(nncurrImage))
			{
				NN<Media::Image> img;
				if (nncurrImage->GetImage2(0, 0).SetTo(img))
				{
					imgList->AddImage(img->Clone(), MulDivU32(displayRate, 1000, 60));
				}
				currImage.Delete();
			}
		}
		currOfst += ReadLUInt32(&riffHdr[4]) + 8;
		if (currOfst & 1)
		{
			currOfst += 1;
		}
	}

	if (nFrames != imgList->GetCount())
	{
		imgList.Delete();
		return nullptr;
	}

	return imgList;
}
