#include "Stdafx.h"
#include "MyMemory.h"
#include "Net/SSLClient.h"
#include "Net/WebServer/WebServerRequest.h"
#include "Text/MyString.h"
#include "Text/StringBuilderUTF8.h"
#include "Text/TextBinEnc/URIEncoding.h"

//#define VERBOSE
#if defined(VERBOSE)
#include <stdio.h>
#endif

#define MAX_DATA_SIZE 104857600

NN<Data::FastStringMapNN<Text::String>> Net::WebServer::WebServerRequest::ParseQuery()
{
	UnsafeArray<UTF8Char> sbuff;
	UnsafeArray<UTF8Char> sbuff2;
	UnsafeArray<UTF8Char> sptr;
	NN<Text::String> url = this->GetRequestURI();
	UIntOS urlLen = url->leng;
	Text::PString strs1[2];
	Text::PString strs2[2];
	NN<Text::String> s;
	Optional<Text::String> opts;
	NN<Data::FastStringMapNN<Text::String>> queryMap;

	sbuff = MemAllocArr(UTF8Char, urlLen);
	NEW_CLASSNN(queryMap, Data::FastStringMapNN<Text::String>());
	this->queryMap = queryMap;
	if (this->GetQueryString(sbuff, urlLen).SetTo(sptr))
	{
		sbuff2 = MemAllocArr(UTF8Char, urlLen);
		UIntOS scnt;
		Bool hasMore;
		strs1[1].v = sbuff;
		strs1[1].leng = (UIntOS)(sptr - sbuff);
		hasMore = true;
		while (hasMore)
		{
			hasMore = (Text::StrSplitP(strs1, 2, strs1[1], '&') == 2);

			scnt = Text::StrSplitP(strs2, 2, strs1[0], '=');
			if (scnt == 2)
			{
				sptr = Text::TextBinEnc::URIEncoding::URIDecode(sbuff2, strs2[1].v);
			}
			else
			{
				sbuff2[0] = 0;
				sptr = sbuff2;
			}
			if (queryMap->GetC(strs2[0].ToCString()).SetTo(s))
			{
				Text::StringBuilderUTF8 sb;
				sb.Append(s);
				sb.AppendChar(PARAM_SEPERATOR, 1);
				sb.AppendC(sbuff2, (UIntOS)(sptr - sbuff2));
				opts = queryMap->PutC(strs2[0].ToCString(), Text::String::New(sb.ToString(), sb.GetLength()));
			}
			else
			{
				opts = queryMap->PutC(strs2[0].ToCString(), Text::String::New(sbuff2, (UIntOS)(sptr - sbuff2)));
			}
			if (opts.SetTo(s))
			{
				s->Release();
			}
		}
		MemFreeArr(sbuff2);
	}
	MemFreeArr(sbuff);
	return queryMap;
}

void Net::WebServer::WebServerRequest::ParseFormStr(NN<Data::FastStringMapNN<Text::String>> formMap, UnsafeArray<const UInt8> buff, UIntOS buffSize)
{
	UInt8 *tmpBuff;
	UInt8 b;
	UInt8 b2;
	NN<Text::String> tmpStr;
	UnsafeArrayOpt<UTF8Char> tmpName;
	UnsafeArray<UTF8Char> nns;
	UIntOS tmpNameLen;
	UIntOS nameLen = 0;
	NN<Text::String> s;
	UIntOS buffPos;
	UIntOS charCnt;

	tmpBuff = MemAlloc(UInt8, buffSize + 1);
	buffPos = 0;
	tmpName = nullptr;
	while (buffSize-- > 0)
	{
		b = *buff++;
		if (b == '&')
		{
			if (tmpName.SetTo(nns))
			{
				tmpBuff[buffPos] = 0;
#if defined(VERBOSE)
				printf("WebRequest: Form: %s = %s\r\n", tmpBuff, nns.Ptr());
#endif
				if (formMap->GetC({tmpBuff, nameLen}).SetTo(s))
				{
					charCnt = s->leng + 1;
					tmpNameLen = (UIntOS)(&tmpBuff[buffPos] - nns);
					charCnt += tmpNameLen;
					tmpStr = Text::String::New(charCnt);
					Text::StrConcatC(Text::StrConcatC(s->ConcatTo(tmpStr->v), UTF8STRC(",")), nns, tmpNameLen);
					formMap->PutC({tmpBuff, nameLen}, tmpStr);
					s->Release();
				}
				else
				{
					formMap->PutC({tmpBuff, nameLen}, Text::String::New(nns, (UIntOS)(&tmpBuff[buffPos] - nns)));
				}
				tmpName = nullptr;
				buffPos = 0;
			}
		}
		else if (b == '=' && tmpName.IsNull() && buffPos > 0)
		{
			tmpBuff[buffPos] = 0;
			nameLen = buffPos;
			buffPos++;
			tmpName = &tmpBuff[buffPos];
		}
		else if (b == '%' && buffSize >= 2)
		{
			b = (UInt8)((*buff++) - 0x30);
			b2 = (UInt8)((*buff++) - 0x30);
			if (b >= 0x2a)
			{
				b = (UInt8)(b - 0x27);
			}
			else if (b >= 0xa)
			{
				b = (UInt8)(b - 7);
			}
			if (b2 >= 0x2a)
			{
				b2 = (UInt8)(b2 - 0x27);
			}
			else if (b2 >= 0xa)
			{
				b2 = (UInt8)(b2 - 7);
			}
			tmpBuff[buffPos] = (UInt8)(((b << 4) | b2) & 0xff);
			buffPos++;
			buffSize -= 2;
		}
		else if (b == '+')
		{
			tmpBuff[buffPos] = ' ';
			buffPos++;
		}
		else
		{
			tmpBuff[buffPos] = b;
			buffPos++;
		}
	}

	if (tmpName.SetTo(nns))
	{
		tmpBuff[buffPos] = 0;
#if defined(VERBOSE)
		printf("WebRequest: Form: %s = %s\r\n", tmpBuff, nns.Ptr());
#endif
		if (formMap->GetC({tmpBuff, nameLen}).SetTo(s))
		{
			charCnt = s->leng + 1;
			tmpNameLen = (UIntOS)(&tmpBuff[buffPos] - nns);
			charCnt += tmpNameLen;
			tmpStr = Text::String::New(charCnt);
			Text::StrConcatC(Text::StrConcatC(s->ConcatTo(tmpStr->v), UTF8STRC(",")), nns, tmpNameLen);
			formMap->PutC({tmpBuff, nameLen}, tmpStr);
			s->Release();
		}
		else
		{
			formMap->PutC({tmpBuff, nameLen}, Text::String::New(nns, (UIntOS)(&tmpBuff[buffPos] - nns)));
		}
		tmpName = nullptr;
		buffPos = 0;
	}

	MemFree(tmpBuff);
}

void Net::WebServer::WebServerRequest::ParseFormPart(UnsafeArray<UInt8> data, UIntOS dataSize, UIntOS startOfst)
{
	NN<Data::FastStringMapNN<Text::String>> formMap;
	NN<Data::ArrayListNN<FormFileInfo>> formFileList;
	if (dataSize < 4 || !this->formMap.SetTo(formMap) || !this->formFileList.SetTo(formFileList))
		return;
	if (data[dataSize - 1] == '-' && data[dataSize - 2] == '-')
		dataSize -= 2;
	if (data[dataSize - 2] == 13 && data[dataSize - 1] == 10)
		dataSize -= 2;
	if (data[0] == 13 && data[1] == 10)
	{
		data += 2;
		dataSize -= 2;
		startOfst += 2;
	}
	UIntOS i;
	UIntOS j;
	UIntOS lineStart;
	Int32 contType = 0;
	Text::CString formName = nullptr;
	Text::CString fileName = nullptr;
	i = 0;
	lineStart = 0;
	while (i < dataSize)
	{
		if (data[i] == 13 && data[i + 1] == 10)
		{
			if (lineStart == i)
			{
				i += 2;
				break;
			}
			
			if (Text::StrStartsWithC(&data[lineStart], i - lineStart, UTF8STRC("Content-Disposition: form-data;")))
			{
				UnsafeArray<UTF8Char> line;
				Text::PString lineStrs[10];
				UIntOS strCnt;
				contType = 1;

				line = MemAllocArr(UTF8Char, i - lineStart - 30);
				MemCopyNO(line.Ptr(), &data[lineStart + 31], i - lineStart - 31);
				line[i - lineStart - 31] = 0;

				strCnt = Text::StrSplitTrimP(lineStrs, 10, {line, i - lineStart - 31}, ';');
				j = strCnt;
				while (j-- > 0)
				{
					if (Text::StrStartsWithC(lineStrs[j].v, lineStrs[j].leng, UTF8STRC("name=")))
					{
						SDEL_TEXT(formName.v);
						formName = ParseHeaderVal(&lineStrs[j].v[5], lineStrs[j].leng - 5);
					}
					else if (Text::StrStartsWithC(lineStrs[j].v, lineStrs[j].leng, UTF8STRC("filename=")))
					{
						SDEL_TEXT(fileName.v);
						contType = 2;
						fileName = ParseHeaderVal(&lineStrs[j].v[9], lineStrs[j].leng - 9);
					}
				}
				MemFreeArr(line);
			}
			i++;
			lineStart = i + 1;
		}
		i++;
	}

	Text::CStringNN formNameNN;
	Text::CStringNN fileNameNN;
	if (contType == 1)
	{
		NN<Text::String> s;
		if (formName.SetTo(formNameNN) && dataSize >= i)
		{
			if (formMap->GetC(formNameNN).SetTo(s))
			{
				s->Release();
				formMap->PutC(formNameNN, Text::String::New(&data[i], dataSize - i));
			}
			else
			{
				formMap->PutC(formNameNN, Text::String::New(&data[i], dataSize - i));
			}
		}
	}
	else if (contType == 2)
	{
		if (formName.SetTo(formNameNN) && fileName.SetTo(fileNameNN))
		{
			NN<FormFileInfo> info = MemAllocNN(FormFileInfo);
			info->ofst = startOfst + i;
			info->leng = dataSize - i;
			info->formName = Text::String::New(formNameNN);
			info->fileName = Text::String::New(fileNameNN);
			formFileList->Add(info);
		}
	}
	SDEL_TEXT(formName.v);
	SDEL_TEXT(fileName.v);
}

Text::CStringNN Net::WebServer::WebServerRequest::ParseHeaderVal(UnsafeArray<UTF8Char> headerData, UIntOS dataLen)
{
	UnsafeArray<UTF8Char> outStr;
	if (headerData[0] == '"' && headerData[dataLen-1] == '"')
	{
		outStr = MemAllocArr(UTF8Char, dataLen - 1);
		MemCopyNO(outStr.Ptr(), &headerData[1], dataLen - 2);
		outStr[dataLen - 2] = 0;
		dataLen -= 2;
	}
	else
	{
		outStr = MemAllocArr(UTF8Char, dataLen + 1);
		MemCopyNO(outStr.Ptr(), &headerData[1], dataLen);
		outStr[dataLen] = 0;
	}
	return {outStr, dataLen};
}

Net::WebServer::WebServerRequest::WebServerRequest(Text::CStringNN requestURI, Net::WebUtil::RequestMethod reqMeth, RequestProtocol reqProto, NN<Net::TCPClient> cli, NN<const Net::SocketUtil::AddressInfo> cliAddr, UInt16 cliPort, UInt16 svrPort)
{
	this->requestURI = Text::String::New(requestURI);
	this->reqMeth = reqMeth;
	this->reqProto = reqProto;
	this->cli = cli;
	this->cliAddr = *cliAddr.Ptr();
	this->cliPort = cliPort;
	this->svrPort = svrPort;
	this->queryMap = nullptr;
	this->formMap = nullptr;
	this->formFileList = nullptr;
	this->reqData = nullptr;
	this->reqDataSize = 0;
	this->chunkMStm = nullptr;
	this->remoteCert = nullptr;
}

Net::WebServer::WebServerRequest::~WebServerRequest()
{
	UIntOS i;
	this->requestURI->Release();
	NNLIST_FREE_STRING(&this->headers);
	NN<Data::FastStringMapNN<Text::String>> stringMap;
	NN<Data::ArrayListNN<FormFileInfo>> formFileList;
	UnsafeArray<UInt8> reqData;
	if (this->queryMap.SetTo(stringMap))
	{
		NNLIST_FREE_STRING(stringMap);
		stringMap.Delete();
		this->queryMap = nullptr;
	}
	if (this->formMap.SetTo(stringMap))
	{
		NNLIST_FREE_STRING(stringMap);
		stringMap.Delete();
		this->formMap = nullptr;
	}
	if (this->formFileList.SetTo(formFileList))
	{
		NN<FormFileInfo> fileInfo;
		i = formFileList->GetCount();
		while (i-- > 0)
		{
			fileInfo = formFileList->GetItemNoCheck(i);
			fileInfo->formName->Release();
			fileInfo->fileName->Release();
			MemFreeNN(fileInfo);
		}
		formFileList.Delete();
		this->formFileList = nullptr;
	}
	if (this->reqData.SetTo(reqData))
	{
		MemFreeArr(reqData);
		this->reqData = nullptr;
	}
	this->chunkMStm.Delete();
	this->remoteCert.Delete();
}

void Net::WebServer::WebServerRequest::AddHeader(Text::CStringNN name, Text::CStringNN value)
{
	Optional<Text::String> s = this->headers.PutC(name, Text::String::New(value));
	OPTSTR_DEL(s);
}

Optional<Text::String> Net::WebServer::WebServerRequest::GetSHeader(Text::CStringNN name) const
{
	return this->headers.GetC(name);
}

UnsafeArrayOpt<UTF8Char> Net::WebServer::WebServerRequest::GetHeader(UnsafeArray<UTF8Char> sbuff, Text::CStringNN name, UIntOS buffLen) const
{
	NN<Text::String> s;
	if (this->GetSHeader(name).SetTo(s))
	{
		return s->ConcatToS(sbuff, buffLen);
	}
	else
	{
		return nullptr;
	}
}

Bool Net::WebServer::WebServerRequest::GetHeaderC(NN<Text::StringBuilderUTF8> sb, Text::CStringNN name) const
{
	NN<Text::String> hdr;
	if (!this->GetSHeader(name).SetTo(hdr))
		return false;
	sb->Append(hdr);
	return true;
}

UIntOS Net::WebServer::WebServerRequest::GetHeaderNames(NN<Data::ArrayListStringNN> names) const
{
	UIntOS i = 0;
	UIntOS j = this->headers.GetCount();
	names->EnsureCapacity(j);
	while (i < j)
	{
		NN<Text::String> name;
		if (this->headers.GetKey(i).SetTo(name))
			names->Add(name);
		i++;
	}
	return j;
}

UIntOS Net::WebServer::WebServerRequest::GetHeaderCnt() const
{
	return this->headers.GetCount();
}

Optional<Text::String> Net::WebServer::WebServerRequest::GetHeaderName(UIntOS index) const
{
	return this->headers.GetKey(index);
}

Optional<Text::String> Net::WebServer::WebServerRequest::GetHeaderValue(UIntOS index) const
{
	return this->headers.GetItem(index);
}

NN<Text::String> Net::WebServer::WebServerRequest::GetRequestURI() const
{
	return this->requestURI;
}

Net::WebServer::WebRequest::RequestProtocol Net::WebServer::WebServerRequest::GetProtocol() const
{
	return this->reqProto;
}

Optional<Text::String> Net::WebServer::WebServerRequest::GetQueryValue(Text::CStringNN name)
{
	NN<Data::FastStringMapNN<Text::String>> queryMap;
	if (!this->queryMap.SetTo(queryMap))
	{
		queryMap = this->ParseQuery();
	}
	return queryMap->GetC(name);
}

Bool Net::WebServer::WebServerRequest::HasQuery(Text::CStringNN name)
{
	NN<Data::FastStringMapNN<Text::String>> queryMap;
	if (!this->queryMap.SetTo(queryMap))
	{
		queryMap = this->ParseQuery();
	}
	return queryMap->GetC(name).NotNull();
}

Net::WebUtil::RequestMethod Net::WebServer::WebServerRequest::GetReqMethod() const
{
	return this->reqMeth;
}

void Net::WebServer::WebServerRequest::ParseHTTPForm()
{
	UnsafeArray<UInt8> reqData;
	if (this->formMap.NotNull())
	{
		return;
	}
	if (!this->reqData.SetTo(reqData) || (this->reqDataSize != this->reqCurrSize))
	{
		return;
	}

	Text::StringBuilderUTF8 sb;
	if (this->GetHeaderC(sb, CSTR("Content-Type")))
	{
		if (sb.StartsWith(UTF8STRC("application/x-www-form-urlencoded")))
		{
			NN<Data::FastStringMapNN<Text::String>> formMap;
			NEW_CLASSNN(formMap, Data::FastStringMapNN<Text::String>());
			this->formMap = formMap.Ptr();
			ParseFormStr(formMap, reqData, this->reqDataSize);
		}
		else if (sb.StartsWith(UTF8STRC("multipart/form-data")))
		{
			UnsafeArray<UTF8Char> sptr = sb.v;
			UIntOS i = Text::StrIndexOfC(sptr, sb.GetLength(), UTF8STRC("boundary="));
			if (i != INVALID_INDEX)
			{
				UInt8 *boundary = &sptr[i + 9];
				UIntOS boundSize = sb.GetLength() - i - 9;
				NEW_CLASSOPT(this->formMap, Data::FastStringMapNN<Text::String>());
				NEW_CLASSOPT(this->formFileList, Data::ArrayListNN<FormFileInfo>());

				UIntOS formStart;
				UIntOS formCurr;
				Bool eq;
				formStart = 0;
				formCurr = 0;
				while (formCurr <= this->reqDataSize - boundSize)
				{
					eq = true;
					i = boundSize;
					while (i-- > 0)
					{
						if (boundary[i] != reqData[formCurr + i])
						{
							eq = false;
							break;
						}
					}
					if (eq)
					{
						if (formCurr > formStart)
						{
							ParseFormPart(&reqData[formStart], formCurr - formStart, formStart);
						}
						formCurr += boundSize;
						if (formCurr + 2 <= this->reqDataSize && reqData[formCurr] == 13 && reqData[formCurr + 1] == 10)
						{
							formCurr += 2;
						}
						formStart = formCurr;
					}
					else
					{
						formCurr++;
					}
				}
				if (formStart < this->reqDataSize)
				{
					ParseFormPart(&reqData[formStart], this->reqDataSize - formStart, formStart);
				}
			}
		}
	}
}

Optional<Text::String> Net::WebServer::WebServerRequest::GetHTTPFormStr(Text::CStringNN name)
{
	NN<Data::FastStringMapNN<Text::String>> formMap;
	if (!this->formMap.SetTo(formMap))
		return nullptr;
	return formMap->GetC(name);
}

UnsafeArrayOpt<const UInt8> Net::WebServer::WebServerRequest::GetHTTPFormFile(Text::CStringNN formName, UIntOS index, UnsafeArrayOpt<UTF8Char> fileName, UIntOS fileNameBuffSize, OptOut<UnsafeArray<UTF8Char>> fileNameEnd, OptOut<UIntOS> fileSize)
{
	UnsafeArray<UInt8> reqData;
	NN<Data::ArrayListNN<FormFileInfo>> formFileList;
	if (!this->formFileList.SetTo(formFileList) || !this->reqData.SetTo(reqData))
		return nullptr;
	UIntOS i = 0;
	UIntOS j = formFileList->GetCount();
	while (i < j)
	{
		NN<FormFileInfo> info = formFileList->GetItemNoCheck(i);
		if (info->formName->Equals(formName.v, formName.leng))
		{
			if (index == 0)
			{
				fileSize.Set(info->leng);
				UnsafeArray<UTF8Char> nnfileName;
				if (fileName.SetTo(nnfileName))
				{
					fileNameEnd.Set(Text::StrConcatCS(nnfileName, info->fileName->v, info->fileName->leng, fileNameBuffSize));
				}
				return &reqData[info->ofst];
			}
			index--;
		}
		i++;
	}
	return nullptr;
}

void Net::WebServer::WebServerRequest::GetRequestURLBase(NN<Text::StringBuilderUTF8> sb)
{
	UInt16 defPort;
	NN<Text::String> s;
	switch (this->reqProto)
	{
	case RequestProtocol::HTTP1_0:
	case RequestProtocol::HTTP1_1:
	case RequestProtocol::HTTP2_0:
		if (this->cli->IsSSL())
		{
			sb->AppendC(UTF8STRC("https://"));
			defPort=443;
		}
		else
		{
			sb->AppendC(UTF8STRC("http://"));
			defPort=80;
		}
		if (this->GetSHeader(CSTR("Host")).SetTo(s))
		{
			sb->Append(s);
		}
		if (this->svrPort != defPort)
		{
//			sb->AppendUTF8Char(':');
//			sb->AppendU16(this->svrPort);
		}
		break;
	case RequestProtocol::RTSP1_0:
		sb->AppendC(UTF8STRC("rtsp://"));
		defPort=554;
		break;
	}
}

NN<const Net::SocketUtil::AddressInfo> Net::WebServer::WebServerRequest::GetClientAddr() const
{
	return this->cliAddr;
}

NN<Net::NetConnection> Net::WebServer::WebServerRequest::GetNetConn() const
{
	return this->cli;
}

UInt16 Net::WebServer::WebServerRequest::GetClientPort() const
{
	return this->cliPort;
}

Bool Net::WebServer::WebServerRequest::IsSecure() const
{
	return this->cli->IsSSL() || this->IsForwardedSSL();
}

Optional<Crypto::Cert::X509Cert> Net::WebServer::WebServerRequest::GetClientCert()
{
	if (this->remoteCert.NotNull())
	{
		return this->remoteCert;
	}
	if (!this->cli->IsSSL())
	{
		return nullptr;
	}
	Net::SSLClient *cli = (Net::SSLClient*)this->cli.Ptr();
	NN<Crypto::Cert::Certificate> cert;
	if (cli->GetRemoteCert().SetTo(cert))
	{
		this->remoteCert = cert->CreateX509Cert();
		return this->remoteCert;
	}
	return nullptr;
}

UnsafeArrayOpt<const UInt8> Net::WebServer::WebServerRequest::GetReqData(OutParam<UIntOS> dataSize)
{
	if (this->reqData.IsNull())
	{
		dataSize.Set(0);
		return nullptr;
	}
	else
	{
		dataSize.Set(this->reqCurrSize);
		return this->reqData;
	}
}

Bool Net::WebServer::WebServerRequest::IsForwardedSSL() const
{
	NN<Text::String> s;
	if (this->GetSHeader(CSTR("Forwarded")).SetTo(s))
	{
		return s->IndexOf(CSTR("proto=https")) != INVALID_INDEX;
	}
	if (this->GetSHeader(CSTR("X-Forwarded-Proto")).SetTo(s))
	{
		return s->Equals(CSTR("https"));
	}
	if (this->GetSHeader(CSTR("X-Forwarded-Ssl")).SetTo(s))
	{
		return s->Equals(CSTR("on"));
	}
	if (this->GetSHeader(CSTR("Front-End-Https")).SetTo(s))
	{
		return s->Equals(CSTR("on"));
	}
	if (this->GetSHeader(CSTR("X-Url-Scheme")).SetTo(s))
	{
		return s->Equals(CSTR("https"));
	}
	return false;
}

Bool Net::WebServer::WebServerRequest::HasData()
{
	NN<Text::String> contLeng;
	if (!this->GetSHeader(CSTR("Content-Length")).SetTo(contLeng))
	{
		if (this->GetReqMethod() != Net::WebUtil::RequestMethod::HTTP_POST)
		{
			return false;
		}
		if (!this->GetSHeader(CSTR("Connection")).SetTo(contLeng) || !contLeng->Equals(UTF8STRC("close")))
		{
			return false;
		}
		if (!this->GetSHeader(CSTR("Transfer-Encoding")).SetTo(contLeng) || !contLeng->Equals(UTF8STRC("chunked")))
		{
			return false;
		}
		this->reqDataSize = (UIntOS)-1;
		return true;
	}
	if (this->reqMeth == Net::WebUtil::RequestMethod::HTTP_HEAD)
	{
		this->reqDataSize = 0;
		return true;
	}
	this->reqDataSize = (UIntOS)contLeng->ToUInt64();
	if (this->reqDataSize > 0 && this->reqDataSize <= MAX_DATA_SIZE)
		return true;
	return false;
}

void Net::WebServer::WebServerRequest::DataStart()
{
	if (this->reqData.IsNull() && this->HasData())
	{
		if ((IntOS)this->reqDataSize == -1)
		{
			this->reqData = MemAlloc(UInt8, 65536);
			NEW_CLASSOPT(this->chunkMStm, IO::MemoryStream());
		}
		else
		{
			this->reqData = MemAlloc(UInt8, this->reqDataSize);
		}
		this->reqCurrSize = 0;
	}
}

Bool Net::WebServer::WebServerRequest::DataStarted()
{
	return this->reqData.NotNull();
}

Bool Net::WebServer::WebServerRequest::DataFull()
{
#if defined(VERBOSE)
	printf("WebServerRequest.DataFull: currSize=%llu, dataSize=%lld\r\n", this->reqCurrSize, (IntOS)this->reqDataSize);
	printf("WebServerRequest.DataFull: reqData: %d\r\n", this->reqData.NotNull()?1:0);
#endif
	if (this->reqData.IsNull() || ((IntOS)this->reqDataSize != -1 && this->reqCurrSize >= this->reqDataSize))
		return true;
	return false;
}

UIntOS Net::WebServer::WebServerRequest::DataPut(UnsafeArray<const UInt8> data, UIntOS dataSize)
{
	NN<IO::MemoryStream> chunkMStm;
	UnsafeArray<UInt8> reqData;
	if (!this->reqData.SetTo(reqData))
		return 0;
	if ((IntOS)this->reqDataSize == -1 && this->chunkMStm.SetTo(chunkMStm))
	{
		if (this->reqCurrSize + dataSize > 65536)
		{
			MemCopyNO(&reqData[this->reqCurrSize], data.Ptr(), 65536 - this->reqCurrSize);
			dataSize = 65536 - this->reqCurrSize;
			this->reqCurrSize = 65536;
			this->reqDataSize = 65536;
		}
		else
		{
			MemCopyNO(&reqData[this->reqCurrSize], data.Ptr(), dataSize);
			this->reqCurrSize += dataSize;
		}

		UIntOS i;
		UIntOS j;
		UInt32 leng;
		i = 0;
		while (i <= this->reqCurrSize - 2)
		{
			if (reqData[i] == 13 && reqData[i + 1] == 10)
			{
				UnsafeArray<UInt8> buff = chunkMStm->GetBuff(this->reqDataSize);
				MemFreeArr(reqData);
				this->reqData = reqData = MemAllocArr(UInt8, this->reqDataSize);
				reqData.CopyFromNO(buff, this->reqDataSize);
				this->reqCurrSize = this->reqDataSize;
				i = 0;
				break;
			}
			j = i;
			while (j <= this->reqCurrSize - 2)
			{
				if (reqData[j] == 13 && reqData[j + 1] == 10)
				{
					reqData[j] = 0;
					leng = Text::StrHex2UInt32C(&reqData[i]);
					reqData[j] = 13;
					if (j + 4 + leng <= this->reqCurrSize)
					{
						if (reqData[j + 2 + leng] != 13 || reqData[j + 3 + leng] != 10)
						{
							i = 0;
							this->reqDataSize = 0;
							MemFreeArr(reqData);
							this->reqData = nullptr;
							this->reqCurrSize = 0;
							break;
						}

						if (leng > 0)
						{
							chunkMStm->Write(Data::ByteArrayR(&reqData[j + 2], leng));
							i = j + 4 + leng;
						}
						else
						{
							UnsafeArray<UInt8> buff = chunkMStm->GetBuff(this->reqDataSize);
							MemFreeArr(reqData);
							this->reqData = reqData = MemAllocArr(UInt8, this->reqDataSize);
							reqData.CopyFromNO(buff, this->reqDataSize);
							this->reqCurrSize = this->reqDataSize;
							i = 0;
							j = 0;
						}
						break;
					}
					else
					{
						j = 0;
						break;
					}
				}
				j++;

				if (j - i > 8)
				{
					i = 0;
					this->reqDataSize = 0;
					MemFreeArr(reqData);
					this->reqData = nullptr;
					this->reqCurrSize = 0;
					break;
				}
			}
			if (j == 0 || j + 2 > this->reqCurrSize)
				break;
		}
		if (i >= this->reqCurrSize)
		{
			this->reqCurrSize = 0;
		}
		else if (i > 0)
		{
			reqData.CopyFromO(&reqData[i], this->reqCurrSize - i);
			this->reqCurrSize -= i;
		}
		return dataSize;
	}
	else
	{
		UIntOS sizeLeft = this->reqDataSize - this->reqCurrSize;
		if (sizeLeft > dataSize)
		{
			MemCopyNO(&reqData[this->reqCurrSize], data.Ptr(), dataSize);
			this->reqCurrSize += dataSize;
			return dataSize;
		}
		else if (sizeLeft > 0)
		{
			MemCopyNO(&reqData[this->reqCurrSize], data.Ptr(), sizeLeft);
			this->reqCurrSize += sizeLeft;
			return sizeLeft;
		}
	}
	return 0;
}

UIntOS Net::WebServer::WebServerRequest::GetMaxDataSize()
{
	return MAX_DATA_SIZE;
}
