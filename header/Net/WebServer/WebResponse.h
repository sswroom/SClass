#ifndef _SM_NET_WEBSERVER_WEBRESPONSE
#define _SM_NET_WEBSERVER_WEBRESPONSE
#include "AnyType.h"
#include "Data/DateTime.h"
#include "IO/Stream.h"
#include "Net/WebStatus.h"
#include "Net/WebServer/HTTPServerUtil.h"
#include "Net/WebServer/WebRequest.h"
#include "Text/CString.h"
#include "Text/StringTool.h"
#include "Text/TextBinEnc/URIEncoding.h"

namespace Net
{
	namespace WebServer
	{
		enum class SameSiteType
		{
			Unspecified,
			None,
			Lax,
			Strict
		};

		class ProtocolHandler
		{
		public:
			virtual void ProtocolData(UnsafeArray<const UInt8> data, UIntOS dataSize) = 0;
			virtual void ConnectionClosed() = 0;
		};

		class WebResponse : public IO::Stream
		{
		public:
			typedef void (CALLBACKFUNC SSEDisconnectHandler)(NN<Net::WebServer::WebResponse> resp, AnyType userObj);
		public:
			WebResponse(NN<Text::String> sourceName);
			WebResponse(Text::CStringNZ sourceName);
			virtual ~WebResponse();

			virtual void EnableWriteBuffer() = 0;
			virtual Bool SetStatusCode(Net::WebStatus::StatusCode code) = 0;
			virtual Int32 GetStatusCode() = 0;
			virtual Bool AddHeader(Text::CStringNZ name, Text::CStringNZ value) = 0;
			virtual Bool AddDefHeaders(NN<Net::WebServer::WebRequest> req) = 0;
			virtual UInt64 GetRespLength() = 0;
			virtual void ShutdownSend() = 0;
			virtual Bool ResponseSSE(Data::Duration timeout, SSEDisconnectHandler hdlr, AnyType userObj) = 0;
			virtual Bool SSESend(UnsafeArrayOpt<const UTF8Char> eventName, UnsafeArray<const UTF8Char> data) = 0;
			virtual Bool SwitchProtocol(Optional<ProtocolHandler> protoHdlr) = 0;
			virtual Text::CStringZ GetRespHeaders() = 0;
			virtual void CloseSSLSession() = 0;

			Bool ResponseError(NN<Net::WebServer::WebRequest> req, Net::WebStatus::StatusCode code);
			Bool RedirectURL(NN<Net::WebServer::WebRequest> req, Text::CStringNZ url, IntOS cacheAge);
			Bool VirtualRedirectURL(NN<Net::WebServer::WebRequest> req, Text::CStringNZ url, IntOS cacheAge);
			Bool ResponseNotModified(NN<Net::WebServer::WebRequest> req, IntOS cacheAge);
			Bool ResponseText(Text::CStringNZ txt);
			Bool ResponseText(Text::CStringNZ txt, Text::CStringNZ contentType);

			Bool AddHeaderS(Text::CStringNZ name, NN<Text::String> value)
			{
				return AddHeader(name, value->ToCString());
			}

			Bool AddCacheControl(IntOS cacheAge)
			{
				if (cacheAge < 0)
				{
					return this->AddHeader(CSTR("Cache-Control"), CSTR("public, max-age, immutable"));
				}
				else if (cacheAge == 0)
				{
					return this->AddHeader(CSTR("Cache-Control"), CSTR("no-cache, no-store, must-revalidate"));
				}
				else
				{
					UTF8Char sbuff[256];
					UnsafeArray<UTF8Char> sptr;
					sptr = Text::StrIntOS(Text::StrConcatC(sbuff, UTF8STRC("private; max-age=")), cacheAge);
					return this->AddHeader(CSTR("Cache-Control"), CSTRZP(sbuff, sptr));
				}
				return true;
			}

			Bool AddTimeHeader(Text::CStringNZ name, NN<Data::DateTime> dt)
			{
				UTF8Char sbuff[256];
				UnsafeArray<UTF8Char> sptr = Net::WebUtil::Date2Str(sbuff, dt);
				return this->AddHeader(name, CSTRZP(sbuff, sptr));
			}

			Bool AddTimeHeader(Text::CStringNZ name, const Data::Timestamp &ts)
			{
				UTF8Char sbuff[256];
				UnsafeArray<UTF8Char> sptr = Net::WebUtil::Date2Str(sbuff, ts);
				return this->AddHeader(name, CSTRZP(sbuff, sptr));
			}

			Bool AddContentDisposition(Bool isAttachment, Text::CStringOptNZ attFileName, Net::BrowserInfo::BrowserType browser)
			{
				UTF8Char sbuff[512];
				UnsafeArray<UTF8Char> sptr;
				if (isAttachment)
				{
					sptr = Text::StrConcatC(sbuff, UTF8STRC("attachment"));
				}
				else
				{
					sptr = Text::StrConcatC(sbuff, UTF8STRC("inline"));
				}
				Text::CStringNZ nns;
				if (attFileName.SetTo(nns))
				{
					if (browser == Net::BrowserInfo::BT_IE)
					{
						sptr = Text::StrConcatC(sptr, UTF8STRC("; filename=\""));
						sptr = HTTPServerUtil::EscapeHeaderQuote(sptr, nns);
						sptr = Text::StrConcatC(sptr, UTF8STRC("\""));
					}
					else
					{
						if (Text::StringTool::IsNonASCII(nns))
						{
							sptr = Text::StrConcatC(sptr, UTF8STRC("; filename*="));
							sptr = HTTPServerUtil::EscapeHeader(sptr, nns);
						}
						else
						{
							sptr = Text::StrConcatC(sptr, UTF8STRC("; filename=\""));
							sptr = HTTPServerUtil::EscapeHeaderQuote(sptr, nns);
							sptr = Text::StrConcatC(sptr, UTF8STRC("\""));
						}
					}
				}
				return this->AddHeader(CSTR("Content-Disposition"), CSTRZP(sbuff, sptr));
			}

			Bool AddContentLength(UInt64 contentLeng)
			{
				UTF8Char sbuff[22];
				UnsafeArray<UTF8Char> sptr = Text::StrUInt64(sbuff, contentLeng);
				return this->AddHeader(CSTR("Content-Length"), CSTRZP(sbuff, sptr));
			}

			Bool AddContentType(Text::CStringNZ contentType)
			{
				return this->AddHeader(CSTR("Content-Type"), contentType);
			}

			Bool AddDate(NN<Data::DateTime> dt)
			{
				return this->AddTimeHeader(CSTR("Date"), dt);
			}

			Bool AddExpireTime(Optional<Data::DateTime> dt)
			{
				NN<Data::DateTime> nnDt;
				if (!dt.SetTo(nnDt))
				{
					return this->AddHeader(CSTR("Expires"), CSTR("0"));
				}
				else
				{
					return this->AddTimeHeader(CSTR("Expires"), nnDt);
				}
			}

			Bool AddLastModified(NN<Data::DateTime> dt)
			{
				return this->AddTimeHeader(CSTR("Last-Modified"), dt);
			}

			Bool AddLastModified(const Data::Timestamp &ts)
			{
				return this->AddTimeHeader(CSTR("Last-Modified"), ts);
			}

			Bool AddServer(Text::CStringNZ server)
			{
				return this->AddHeader(CSTR("Server"), server);
			}

			Bool AddAccessControlAllowOrigin(Text::CStringNZ origin)
			{
				return this->AddHeader(CSTR("Access-Control-Allow-Origin"), origin);
			}

			Bool AddSetCookie(Text::CString name, Text::CString value, Text::CString path, Bool httpOnly, Bool secure, SameSiteType sameSite, Data::Timestamp expires)
			{
				Text::StringBuilderUTF8 sb;
				sb.AppendOpt(name);
				sb.AppendUTF8Char('=');
				sb.AppendOpt(value);
				if (path.leng > 0)
				{
					sb.AppendC(UTF8STRC("; Path="));
					sb.AppendOpt(path);
				}
				if (secure)
				{
					sb.AppendC(UTF8STRC("; Secure"));
				}
				if (httpOnly)
				{
					sb.AppendC(UTF8STRC("; HttpOnly"));
				}
				switch (sameSite)
				{
				case SameSiteType::None:
					sb.AppendC(UTF8STRC("; SameSite=None"));
					break;
				case SameSiteType::Lax:
					sb.AppendC(UTF8STRC("; SameSite=Lax"));
					break;
				case SameSiteType::Strict:
					sb.AppendC(UTF8STRC("; SameSite=Strict"));
					break;
				case SameSiteType::Unspecified:
				default:
					break;
				}
				if (!expires.IsNull())
				{
					sb.AppendC(UTF8STRC("; Expires="));
					Net::WebUtil::Date2Str(sb, expires);
				}
				return this->AddHeader(CSTR("Set-Cookie"), sb.ToCString());
			}
		};
	}
}
#endif
