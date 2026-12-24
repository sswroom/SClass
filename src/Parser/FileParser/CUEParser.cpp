#include "Stdafx.h"
#include "MyMemory.h"
#include "IO/Path.h"
#include "IO/StreamDataStream.h"
#include "IO/StreamReader.h"
#include "IO/StmData/FileData.h"
#include "Media/MediaFile.h"
#include "Parser/FileParser/CUEParser.h"
#include "Parser/ParserList.h"

Parser::FileParser::CUEParser::CUEParser()
{
	this->parsers = nullptr;
}

Parser::FileParser::CUEParser::~CUEParser()
{
}

Int32 Parser::FileParser::CUEParser::GetName()
{
	return *(Int32*)"CUEP";
}

void Parser::FileParser::CUEParser::SetParserList(Optional<Parser::ParserList> parsers)
{
	this->parsers = parsers;
}

void Parser::FileParser::CUEParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::MediaFile)
	{
		selector->AddFilter(CSTR("*.cue"), CSTR("Cuesheet File"));
	}
}

IO::ParserType Parser::FileParser::CUEParser::GetParserType()
{
	return IO::ParserType::MediaFile;
}

Optional<IO::ParsedObject> Parser::FileParser::CUEParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	UTF8Char sbuff[512];
	UTF8Char sbuff2[512];
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UTF8Char> sptr2;
	Media::MediaFile *mf = 0;
	UIntOS currTrack;
	UIntOS maxTrack = 0;
	Optional<Text::String> fileName = nullptr;
	Optional<Text::String> artists[100];
	Optional<Text::String> titles[100];
	UInt32 stmTime[100];
	UInt32 lastTime;
	UIntOS i;
	Bool errorFound = false;
	NN<Parser::ParserList> parsers;
	if (!fd->GetFullName()->EndsWithICase(UTF8STRC(".CUE")) || !this->parsers.SetTo(parsers))
		return nullptr;

	i = 100;
	while (i-- > 0)
	{
		artists[i] = nullptr;
		titles[i] = nullptr;
		stmTime[i] = 0;
	}
	currTrack = 0;

	IO::StreamDataStream stm(fd);
	IO::StreamReader reader(stm, 0);
	while (reader.ReadLine(sbuff, 511).SetTo(sptr))
	{
		sptr = Text::StrTrimC(sbuff, (UIntOS)(sptr - sbuff));
		if (Text::StrStartsWithC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("PERFORMER ")))
		{
			sptr2 = ReadString(sbuff2, &sbuff[10]);
			if (artists[currTrack].NotNull())
			{
				errorFound = true;
				break;
			}
			artists[currTrack] = Text::String::NewP(sbuff2, sptr2);
		}
		else if (Text::StrStartsWithC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("TITLE ")))
		{
			sptr2 = ReadString(sbuff2, &sbuff[6]);
			if (titles[currTrack].NotNull())
			{
				errorFound = true;
				break;
			}
			titles[currTrack] = Text::String::NewP(sbuff2, sptr2);
		}
		else if (Text::StrStartsWithC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("FILE ")))
		{
			sptr = ReadString(sbuff2, &sbuff[5]);
			if (fileName.NotNull())
			{
				errorFound = true;
				break;
			}
			fileName = Text::String::New(sbuff2, (UIntOS)(sptr - sbuff2));
		}
		else if (Text::StrStartsWithC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("TRACK ")))
		{
			ReadString(sbuff2, &sbuff[6]);
			currTrack = Text::StrToUInt32(sbuff2);
			if(currTrack == 0)
			{
				errorFound = true;
				break;
			}
			if (currTrack > maxTrack)
			{
				maxTrack = currTrack;
			}
		}
		else if (Text::StrStartsWithC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("INDEX ")))
		{
			ReadString(sbuff2, &sbuff[6]);
			i = Text::StrToUInt32(sbuff2);
			if (i == 1)
			{
				if (currTrack == 0)
				{
					errorFound = true;
					break;
				}
				else
				{
					stmTime[currTrack] = ReadTime(&sbuff[9]);
				}
			}
		}
	}

	NN<Text::String> nnfileName;
	NN<Text::String> s;
	if (!errorFound && fileName.SetTo(nnfileName))
	{
		NN<IO::ParsedObject> pobj;
		sptr = fd->GetFullName()->ConcatTo(sbuff);
		sptr = IO::Path::AppendPath(sbuff, sptr, nnfileName->ToCString());
		IO::StmData::FileData data(CSTRZP(sbuff, sptr), false);
		if (parsers->ParseFile(data).SetTo(pobj))
		{
			if (pobj->GetParserType() == IO::ParserType::MediaFile)
			{
				mf = (Media::MediaFile*)pobj.Ptr();
				NN<Media::ChapterInfo> chapters;
				NEW_CLASSNN(chapters, Media::ChapterInfo());
				lastTime = 0;
				i = 1;
				while (i <= maxTrack)
				{
					if (lastTime > stmTime[i])
					{
						DEL_CLASS(mf);
						mf = 0;
						break;
					}
					sptr = sbuff;
					if (titles[i].SetTo(s))
					{
						sptr = s->ConcatTo(sptr);
					}
					else
					{
						sptr = Text::StrInt32(Text::StrConcatC(sptr, UTF8STRC("Track ")), (Int32)i);
					}
					chapters->AddChapter(stmTime[i], CSTRZP(sbuff, sptr), artists[i].SetTo(s)?s->ToCString():Text::String::OrEmpty(artists[0])->ToCString());

					lastTime = stmTime[i];
					i++;
				}
				mf->SetChapterInfo(chapters, true);
			}
			else
			{
				pobj.Delete();
			}
		}
	}
	OPTSTR_DEL(fileName);
	i = 100;
	while (i-- > 0)
	{
		OPTSTR_DEL(artists[i]);
		OPTSTR_DEL(titles[i]);
	}

	return mf;
}

UnsafeArray<UTF8Char> Parser::FileParser::CUEParser::ReadString(UnsafeArray<UTF8Char> sbuff, UnsafeArray<const UTF8Char> cueStr)
{
	Bool isQuote = false;
	UnsafeArray<const UTF8Char> sptr = cueStr;
	UTF8Char c;
	while (true)
	{
		c = *sptr++;
		if (c == '"')
		{
			if (!isQuote)
			{
				isQuote = true;
			}
			else if (*sptr == '"')
			{
				*sbuff++ = c;
				sptr++;
			}
			else
			{
				isQuote = false;
			}
		}
		else if (c == 0)
		{
			break;
		}
		else if (c == ' ' && !isQuote)
		{
			break;
		}
		else
		{
			*sbuff++ = c;
		}
	}
	*sbuff = 0;
	return sbuff;
}

UInt32 Parser::FileParser::CUEParser::ReadTime(UnsafeArray<const UTF8Char> timeStr)
{
	UTF8Char sbuff[10];
	UnsafeArray<UTF8Char> sarr[4];
	if (Text::StrConcatS(sbuff, timeStr, 10) - sbuff == 8)
	{
		if (Text::StrSplit(sarr, 4, sbuff, ':') == 3)
		{
			return Text::StrToUInt32(sarr[0]) * 60000 + Text::StrToUInt32(sarr[1]) * 1000 + (Text::StrToUInt32(sarr[2]) * 1000 / 75);
		}
		else
		{
			return 0;
		}
	}
	else
	{
		return 0;
	}
}
