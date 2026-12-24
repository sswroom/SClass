#include "Stdafx.h"
#include "MyMemory.h"
#include "Crypto/Hash/HMAC.h"
#include "Crypto/Hash/SHA1.h"
#include "Data/DateTime.h"
#include "IO/Stream.h"
#include "Map/GoogleMap/GoogleStaticMap.h"
#include "Net/SocketFactory.h"
#include "Net/TCPClient.h"
#include "Net/HTTPClient.h"
#include "Sync/Event.h"
#include "Sync/Mutex.h"
#include "Sync/ThreadUtil.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"
#include "Text/MyStringFloat.h"
#include "Text/TextBinEnc/Base64Enc.h"

Map::GoogleMap::GoogleStaticMap::GoogleStaticMap(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Optional<Text::String> gooKey, Optional<Text::String> gooCliId, Optional<Text::String> gooPrivKey)
{
	this->clif = clif;
	this->ssl = ssl;
	NN<Text::String> nngooCliId;
	NN<Text::String> nngooPrivKey;
	if (gooCliId.SetTo(nngooCliId) && gooPrivKey.SetTo(nngooPrivKey))
	{
		Text::TextBinEnc::Base64Enc b64(Text::TextBinEnc::Base64Enc::Charset::URL, false);
		this->gooCliId = nngooCliId->Clone();
		UnsafeArray<UInt8> gooPrivKeyArr;
		this->gooPrivKey = gooPrivKeyArr = MemAllocArr(UInt8, nngooPrivKey->leng + 1);
		this->gooPrivKeyLeng = b64.DecodeBin(nngooPrivKey->ToCString(), gooPrivKeyArr);
		this->gooKey = nullptr;
	}
	else
	{
		this->gooCliId = nullptr;
		this->gooPrivKey = nullptr;
		this->gooKey = Text::String::CopyOrNull(gooKey);
	}
}

Map::GoogleMap::GoogleStaticMap::GoogleStaticMap(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Text::CString gooKey, Text::CString gooCliId, Text::CString gooPrivKey)
{
	this->clif = clif;
	this->ssl = ssl;
	Text::CStringNN nngooCliId;
	Text::CStringNN nngooPrivKey;
	if (gooCliId.SetTo(nngooCliId) && nngooCliId.leng > 0 && gooPrivKey.SetTo(nngooPrivKey) && nngooPrivKey.leng > 0)
	{
		Text::TextBinEnc::Base64Enc b64(Text::TextBinEnc::Base64Enc::Charset::URL, false);

		this->gooCliId = Text::String::New(nngooCliId);
		UnsafeArray<UInt8> gooPrivKeyArr;
		this->gooPrivKey = gooPrivKeyArr = MemAllocArr(UInt8, nngooPrivKey.leng + 1);
		this->gooPrivKeyLeng = b64.DecodeBin(nngooPrivKey, gooPrivKeyArr);
		this->gooKey = nullptr;
	}
	else
	{
		this->gooCliId = nullptr;
		this->gooPrivKey = nullptr;
		this->gooKey = Text::String::NewOrNull(gooKey);
	}
}

Map::GoogleMap::GoogleStaticMap::~GoogleStaticMap()
{
	UnsafeArray<UInt8> gooPrivKey;
	OPTSTR_DEL(this->gooCliId);
	if (this->gooPrivKey.SetTo(gooPrivKey))
	{
		MemFreeArr(gooPrivKey);
		this->gooPrivKey = nullptr;
	}
	OPTSTR_DEL(this->gooKey);
}

UInt32 Map::GoogleMap::GoogleStaticMap::Level2Scale(UInt32 level)
{
	UInt32 levels[] = {100000000,100000000,100000000,100000000,49827656,24913828,12456914,6228457,3114229,1557114,778557,389279,194639,97320,48660,24330,12165,6082,3041,1521};
	return levels[level];
}

UInt32 Map::GoogleMap::GoogleStaticMap::Scale2Level(UInt32 scale)
{
	if (scale > 70466947)
	{
		return 3;
	}
	else if (scale > 35233473)
	{
		return 4;
	}
	else if (scale > 17616737)
	{
		return 5;
	}
	else if (scale > 8808368)
	{
		return 6;
	}
	else if (scale > 4404184)
	{
		return 7;
	}
	else if (scale > 2202092)
	{
		return 8;
	}
	else if (scale > 1101046)
	{
		return 9;
	}
	else if (scale > 550523)
	{
		return 10;
	}
	else if (scale > 275262)
	{
		return 11;
	}
	else if (scale > 137631)
	{
		return 12;
	}
	else if (scale > 68815)
	{
		return 13;
	}
	else if (scale > 34408)
	{
		return 14;
	}
	else if (scale > 17204)
	{
		return 15;
	}
	else if (scale > 8602)
	{
		return 16;
	}
	else if (scale > 4301)
	{
		return 17;
	}
	else if (scale > 2150)
	{
		return 18;
	}
	else
	{
		return 19;
	}
}

UIntOS Map::GoogleMap::GoogleStaticMap::GetMap(UnsafeArray<UInt8> buff, Double lat, Double lon, UInt32 scale, Math::Size2D<UIntOS> imgSize, Text::CString lang, Int32 format, Double marker_lat, Double marker_lon)
{
	NN<Net::HTTPClient> cli;
	UTF8Char url[512];
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UTF8Char> urlStart;
	UIntOS retSize = 0;
	UIntOS thisSize;
	NN<Text::String> s;
	urlStart = sptr = Text::StrConcatC(url, UTF8STRC("http://maps.google.com"));
	sptr = Text::StrConcatC(sptr, UTF8STRC("/maps/api/staticmap?format="));
	if (format == 1)
	{
		sptr = Text::StrConcatC(sptr, UTF8STRC("gif"));
	}
	else if (format == 2)
	{
		sptr = Text::StrConcatC(sptr, UTF8STRC("jpg"));
	}
	else
	{
		sptr = Text::StrConcatC(sptr, UTF8STRC("png"));
	}
	sptr = Text::StrConcatC(sptr, UTF8STRC("&center="));
	sptr = Text::StrDouble(sptr, lat);
	sptr = Text::StrConcatC(sptr, UTF8STRC(","));
	sptr = Text::StrDouble(sptr, lon);
	sptr = Text::StrConcatC(sptr, UTF8STRC("&zoom="));
	sptr = Text::StrUInt32(sptr, Map::GoogleMap::GoogleStaticMap::Scale2Level(scale));
	sptr = Text::StrConcatC(sptr, UTF8STRC("&size="));
	sptr = Text::StrUIntOS(sptr, imgSize.x);
	sptr = Text::StrConcatC(sptr, UTF8STRC("x"));
	sptr = Text::StrUIntOS(sptr, imgSize.y);
	if (marker_lat != 0 || marker_lon != 0)
	{
		sptr = Text::StrConcatC(sptr, UTF8STRC("&markers="));
		sptr = Text::StrDouble(sptr, marker_lat);
		sptr = Text::StrConcatC(sptr, UTF8STRC(","));
		sptr = Text::StrDouble(sptr, marker_lon);
	}
	UnsafeArray<UInt8> gooPrivKey;
	if (this->gooCliId.SetTo(s) && this->gooPrivKey.SetTo(gooPrivKey))
	{
		sptr = Text::StrConcatC(sptr, UTF8STRC("&sensor=false"));
		sptr = Text::StrConcatC(sptr, UTF8STRC("&client="));
		sptr = s->ConcatTo(sptr);

		UInt8 result[20];
		Crypto::Hash::SHA1 sha;
		Crypto::Hash::HMAC hmac(sha, gooPrivKey, this->gooPrivKeyLeng);
		hmac.Calc(urlStart, (UIntOS)(sptr - urlStart));
		hmac.GetValue(result);
		Text::TextBinEnc::Base64Enc b64(Text::TextBinEnc::Base64Enc::Charset::URL, false);
		sptr = Text::StrConcatC(sptr, UTF8STRC("&signature="));
		sptr = b64.EncodeBin(sptr, result, 20);
	}
	else if (this->gooKey.SetTo(s))
	{
		sptr = Text::StrConcatC(sptr, UTF8STRC("&sensor=false"));
		sptr = Text::StrConcatC(sptr, UTF8STRC("&key="));
		sptr = s->ConcatTo(sptr);
	}

//	wprintf(L"%s\r\n", url);
	cli = Net::HTTPClient::CreateConnect(clif, ssl, CSTRZP(url, sptr), Net::WebUtil::RequestMethod::HTTP_GET, true);
	if (!cli->IsError())
	{
		if (lang.leng > 0)
		{
			cli->AddHeaderC(CSTR("Accept-Language"), lang);
		}

		while ((thisSize = cli->Read(Data::ByteArray(buff, 2048))) > 0)
		{
			retSize += thisSize;
			buff = &buff[thisSize];
		}
	}
	cli.Delete();
	
	return retSize;
} //lang = en-us, zh-cn, zh-tw, format = 0:png, 1:gif, 2:jpg
