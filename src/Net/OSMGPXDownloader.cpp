#include "Stdafx.h"
#include "IO/Path.h"
#include "IO/FileStream.h"
#include "Net/HTTPClient.h"
#include "Net/OSMGPXDownloader.h"
#include "Sync/SimpleThread.h"
#include "Sync/ThreadUtil.h"

Net::OSMGPXDownloader::OSMGPXDownloader(NN<Net::SocketFactory> sockf, Text::CStringNZ storeDir, NN<IO::Writer> writer)
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	sptr = storeDir.ConcatTo(sbuff);
	if (sptr[-1] != IO::Path::PATH_SEPERATOR)
	{
		*sptr++ = IO::Path::PATH_SEPERATOR;
		*sptr = 0;
	}
	this->writer = writer;
	this->storeDir = Text::String::New(sbuff, (UIntOS)(sptr - sbuff));
	this->sockf = sockf;
	NEW_CLASSNN(this->reader, Net::RSSReader(CSTR("http://www.openstreetmap.org/traces/rss"), sockf, nullptr, 900, *this, 60000, this->log));
}

Net::OSMGPXDownloader::~OSMGPXDownloader()
{
	this->reader.Delete();
	this->storeDir->Release();
}

void Net::OSMGPXDownloader::ItemAdded(NN<Net::RSSItem> item)
{
	UTF8Char gpxId[16];
	UTF8Char sbuff[512];
	UTF8Char sbuff2[512];
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UTF8Char> sptr2;
	UIntOS i;
	IO::Path::PathType pt;

	sptr = Text::String::OrEmpty(item->link)->ConcatTo(sbuff);
	i = Text::StrLastIndexOfCharC(sbuff, (UIntOS)(sptr - sbuff), '/');
	sptr = &sbuff[i + 1];
	Text::StrConcat(gpxId, sptr);
	sptr2 = Text::StrConcatC(sbuff2, UTF8STRC("http://www.openstreetmap.org/trace/"));
	sptr2 = Text::StrConcat(sptr2, gpxId);
	sptr2 = Text::StrConcatC(sptr2, UTF8STRC("/data"));

	sptr = this->storeDir->ConcatTo(sbuff);
	sptr = Text::String::OrEmpty(item->author)->ConcatTo(sptr);
	pt = IO::Path::GetPathType(CSTRZP(sbuff, sptr));
	if (pt == IO::Path::PathType::Unknown)
	{
		IO::Path::CreateDirectory(CSTRZP(sbuff, sptr));
	}
	*sptr++ = IO::Path::PATH_SEPERATOR;
	sptr = Text::StrConcat(sptr, gpxId);
	sptr = Text::StrConcatC(sptr, UTF8STRC(".gpx"));
	pt = IO::Path::GetPathType(CSTRZP(sbuff, sptr));
	if (pt == IO::Path::PathType::File)
	{
	}
	else
	{
		Text::StringBuilderUTF8 sb;
		NN<Net::HTTPClient> cli;
		UInt8 buff[2048];
		UIntOS readSize;
		UInt64 totalSize;
		NN<IO::FileStream> fs;
		UIntOS retryCnt = 3;

		sb.AppendC(UTF8STRC("Downloading: "));
		sb.AppendC(sbuff2, (UIntOS)(sptr2 - sbuff2));
		this->writer->WriteLine(sb.ToCString());

		while (retryCnt-- > 0)
		{
			NEW_CLASSNN(fs, IO::FileStream(CSTRZP(sbuff, sptr), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::NoWriteBuffer));
			cli = Net::HTTPClient::CreateConnect(sockf, nullptr, CSTRZP(sbuff2, sptr2), Net::WebUtil::RequestMethod::HTTP_GET, true);

			totalSize = 0;
			while (true)
			{
				readSize = cli->Read(Data::ByteArray(buff, 2048));
				if (readSize <= 0)
					break;
				totalSize += readSize;
				fs->Write(Data::ByteArrayR(buff, readSize));
			}
			cli.Delete();
			fs.Delete();

			if (totalSize > 1)
				break;
			IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff));
			Sync::SimpleThread::Sleep(10000);
		}
	}
}

void Net::OSMGPXDownloader::ItemRemoved(NN<Net::RSSItem> item)
{
}
