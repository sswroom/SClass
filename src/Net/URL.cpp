#include "Stdafx.h"
#include "IO/FileStream.h"
#include "IO/Path.h"
#include "Net/FTPClient.h"
#include "Net/HTTPClient.h"
#include "Net/RTSPClient.h"
#include "Net/URL.h"
#include "Text/MyString.h"
#include "Text/URLString.h"
#include "Text/TextBinEnc/Base64Enc.h"

Optional<IO::ParsedObject> Net::URL::OpenObject(Text::CStringNZ url, Text::CString userAgent, NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Data::Duration timeout, NN<IO::LogTool> log)
{
	Optional<IO::ParsedObject> pobj;
	NN<IO::ParsedObject> nnpobj;
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	if (url.StartsWithICase(UTF8STRC("http://")))
	{
		NN<Net::HTTPClient> cli = Net::HTTPClient::CreateClient(clif, ssl, userAgent, true, false);
		cli->SetTimeout(timeout);
		cli->Connect(url, Net::WebUtil::RequestMethod::HTTP_GET, 0, 0, true);
		if (cli->GetRespStatus() == Net::WebStatus::SC_MOVED_TEMPORARILY || cli->GetRespStatus() == Net::WebStatus::SC_MOVED_PERMANENTLY)
		{
			Text::CStringNZ newUrl = cli->GetRespHeader(CSTR("Location")).OrEmpty();
			if (newUrl.leng > 0 && !newUrl.Equals(url.v, url.leng) && (newUrl.StartsWith(UTF8STRC("http://")) || newUrl.StartsWith(UTF8STRC("https://"))))
			{
				pobj = OpenObject(newUrl, userAgent, clif, ssl, timeout, log);
				cli.Delete();
				return pobj;
			}
		}
		return cli.Ptr();
	}
	else if (url.StartsWithICase(UTF8STRC("https://")))
	{
		NN<Net::HTTPClient> cli = Net::HTTPClient::CreateClient(clif, ssl, userAgent, true, true);
		cli->SetTimeout(timeout);
		cli->Connect(url, Net::WebUtil::RequestMethod::HTTP_GET, 0, 0, true);
		if (cli->GetRespStatus() == Net::WebStatus::SC_MOVED_TEMPORARILY || cli->GetRespStatus() == Net::WebStatus::SC_MOVED_PERMANENTLY)
		{
			Text::CStringNZ newUrl = cli->GetRespHeader(CSTR("Location")).OrEmpty();
			if (newUrl.leng > 0 && !newUrl.Equals(url.v, url.leng) && (newUrl.StartsWith(UTF8STRC("http://")) || newUrl.StartsWith(UTF8STRC("https://"))))
			{
				pobj = OpenObject(newUrl, userAgent, clif, ssl, timeout, log);
				cli.Delete();
				return pobj;
			}
		}
		return cli.Ptr();
	}
	else if (url.StartsWithICase(UTF8STRC("file:///")))
	{
		sbuff[0] = 0;
		sptr = Text::URLString::GetURLFilePath(sbuff, url.v, url.leng).Or(sbuff);
		NEW_CLASSNN(nnpobj, IO::FileStream(CSTRZP(sbuff, sptr), IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal));
		return nnpobj;
	}
	else if (url.StartsWithICase(UTF8STRC("ftp://")))
	{
		NEW_CLASSNN(nnpobj, Net::FTPClient(url, clif, true, 0, timeout));
		return nnpobj;
	}
	else if (url.StartsWithICase(UTF8STRC("rtsp://")))
	{
		pobj = Net::RTSPClient::ParseURL(clif, url, timeout, log);
		return pobj;
	}
	else if (url.StartsWithICase(UTF8STRC("data:")))
	{
		Text::StringBuilderUTF8 sb;
		sb.Append(url.Substring(5));
		Text::PString sarr[2];
		Text::PString sarr2[2];
		if (Text::StrSplitP(sarr, 2, sb, ';') != 2)
			return nullptr;
		if (Text::StrSplitP(sarr2, 2, sarr[1], ',') != 2)
			return nullptr;
		NN<IO::MemoryStream> mstm;
		if (sarr2[0].Equals(UTF8STRC("base64")))
		{
			Text::TextBinEnc::Base64Enc b64;
			UnsafeArray<UInt8> tmpData = MemAllocArr(UInt8, sarr2[1].leng);
			UIntOS dataLen = b64.DecodeBin(sarr2[1].ToCString(), tmpData);
			NEW_CLASSNN(mstm, IO::MemoryStream(dataLen));
			mstm->Write(Data::ByteArrayR(tmpData, dataLen));
			MemFreeArr(tmpData);
			mstm->SeekFromBeginning(0);
			return mstm;
		}
		return nullptr;

	}
	return nullptr;
}

Optional<IO::Stream> Net::URL::OpenStream(Text::CStringNZ url, Text::CString userAgent, NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Data::Duration timeout, NN<IO::LogTool> log)
{
	Optional<IO::Stream> stm;
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	if (url.leng < 511)
	{
		sptr = url.ConcatTo(sbuff);
		if (IO::Path::GetPathType(CSTRZP(sbuff, sptr)) == IO::Path::PathType::File)
		{
			NEW_CLASSOPT(stm, IO::FileStream(url, IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal));
			return stm;
		}
	}
	if (url.StartsWithICase(UTF8STRC("http://")))
	{
		NN<Net::HTTPClient> cli = Net::HTTPClient::CreateClient(clif, ssl, userAgent, true, false);
		cli->SetTimeout(timeout);
		cli->Connect(url, Net::WebUtil::RequestMethod::HTTP_GET, 0, 0, true);
		if (cli->GetRespStatus() == Net::WebStatus::SC_MOVED_TEMPORARILY || cli->GetRespStatus() == Net::WebStatus::SC_MOVED_PERMANENTLY)
		{
			Text::CStringNZ newUrl = cli->GetRespHeader(CSTR("Location")).OrEmpty();
			if (newUrl.leng > 0 && !newUrl.Equals(url.v, url.leng) && (newUrl.StartsWith(UTF8STRC("http://")) || newUrl.StartsWith(UTF8STRC("https://"))))
			{
				stm = OpenStream(newUrl, userAgent, clif, ssl, timeout, log);
				cli.Delete();
				return stm;
			}
		}
		return cli;
	}
	else if (url.StartsWithICase(UTF8STRC("https://")))
	{
		NN<Net::HTTPClient> cli = Net::HTTPClient::CreateClient(clif, ssl, userAgent, true, true);
		cli->SetTimeout(timeout);
		cli->Connect(url, Net::WebUtil::RequestMethod::HTTP_GET, 0, 0, true);
		if (cli->GetRespStatus() == Net::WebStatus::SC_MOVED_TEMPORARILY || cli->GetRespStatus() == Net::WebStatus::SC_MOVED_PERMANENTLY)
		{
			Text::CStringNZ newUrl = cli->GetRespHeader(CSTR("Location")).OrEmpty();
			if (newUrl.leng > 0 && !newUrl.Equals(url.v, url.leng) && (newUrl.StartsWith(UTF8STRC("http://")) || newUrl.StartsWith(UTF8STRC("https://"))))
			{
				stm = OpenStream(newUrl, userAgent, clif, ssl, timeout, log);
				cli.Delete();
				return stm;
			}
		}
		return cli;
	}
	else if (url.StartsWithICase(UTF8STRC("file:///")))
	{
		sbuff[0] = 0;
		sptr = Text::URLString::GetURLFilePath(sbuff, url.v, url.leng).Or(sbuff);
		NEW_CLASSOPT(stm, IO::FileStream(CSTRZP(sbuff, sptr), IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal));
		return stm;
	}
	return nullptr;
};
