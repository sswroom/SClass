#ifndef _SM_NET_EMAIL_EMAILMESSAGE
#define _SM_NET_EMAIL_EMAILMESSAGE
#include "Crypto/Cert/X509Cert.h"
#include "Data/ArrayListNN.hpp"
#include "Data/ArrayListStringNN.h"
#include "Data/DateTime.h"
#include "Data/Timestamp.h"
#include "IO/Stream.h"
#include "Net/SSLEngine.h"
#include "Text/String.h"
#include "Text/StringBuilderUTF8.h"

namespace Net
{
	namespace Email
	{
		class EmailMessage
		{
		public:
			enum class RecipientType
			{
				From,
				To,
				Cc,
				Bcc
			};

			struct EmailAddress
			{
				RecipientType type;
				Optional<Text::String> name;
				NN<Text::String> addr;
			};

			struct Attachment
			{
				UnsafeArray<UInt8> content;
				NN<Text::String> contentType;
				UIntOS contentLen;
				NN<Text::String> contentId;
				NN<Text::String> fileName;
				Data::Timestamp createTime;
				Data::Timestamp modifyTime;
				Bool isInline;
			};
			
		private:
			Optional<EmailAddress> fromAddr;
			Data::ArrayListNN<EmailAddress> recpList;
			Data::ArrayListStringNN headerList;
			Optional<Text::String> contentType;
			UnsafeArrayOpt<UInt8> content;
			UIntOS contentLen;
			Data::ArrayListNN<Attachment> attachments;

			Optional<Net::SSLEngine> ssl;
			Optional<Crypto::Cert::X509Cert> signCert;
			Optional<Crypto::Cert::X509Key> signKey;

			UIntOS GetHeaderIndex(Text::CStringNZ name);
			Bool SetHeader(Text::CStringNZ name, Text::CStringNZ val);
			Bool AppendUTF8Header(NN<Text::StringBuilderUTF8> sb, Text::CStringNZ val);
			void GenMultipart(NN<IO::Stream> stm, Text::CStringNZ boundary);

			void WriteHeaders(NN<IO::Stream> stm);
			Bool WriteContents(NN<IO::Stream> stm);
			static UnsafeArray<UTF8Char> GenBoundary(UnsafeArray<UTF8Char> sbuff, UnsafeArray<const UInt8> data, UIntOS dataLen);
			static void WriteB64Data(NN<IO::Stream> stm, UnsafeArray<const UInt8> data, UIntOS dataSize);
			static void __stdcall AttachmentFree(NN<Attachment> attachment);
			static void __stdcall EmailAddressFree(NN<EmailAddress> recipient);
			static NN<EmailAddress> EmailAddressCreate(RecipientType type, Text::CString name, Text::CStringNZ addr);
		public:
			EmailMessage();
			~EmailMessage();
			
			Bool SetSubject(Text::CStringNZ subject);
			Bool SetContent(Text::CStringNZ content, Text::CStringNZ contentType);
			Bool SetSentDate(NN<Data::DateTime> dt);
			Bool SetSentDate(Data::Timestamp ts);
			Bool SetMessageId(Text::CStringNZ msgId);
			Bool SetFrom(Text::CString name, Text::CStringNZ addr);
			Bool AddTo(Text::CString name, Text::CStringNZ addr);
			Bool AddToList(Text::CStringNZ addrs);
			Bool AddCc(Text::CString name, Text::CStringNZ addr);
			Bool AddCcList(Text::CStringNZ addrs);
			Bool AddBcc(Text::CStringNZ addr);
			Bool AddBccList(Text::CStringNZ addrs);
			void AddCustomHeader(Text::CStringNZ name, Text::CStringNZ value);
			Optional<Attachment> AddAttachment(Text::CStringNZ fileName);
			NN<Attachment> AddAttachment(UnsafeArray<const UInt8> content, UIntOS contentLen, Text::CStringNZ fileName);
			Bool AddSignature(Optional<Net::SSLEngine> ssl, Optional<Crypto::Cert::X509Cert> cert, Optional<Crypto::Cert::X509Key> key);
			UIntOS AttachmentGetCount() const;
			Optional<Attachment> AttachmentGetItem(UIntOS index) const;

			Bool CompletedMessage();
			Optional<EmailAddress> GetFrom();
			NN<const Data::ArrayListNN<EmailAddress>> GetRecpList();
			Text::CString GetSubject();
			Optional<Text::String> GetContentType();
			UnsafeArrayOpt<UInt8> GetContent(OutParam<UIntOS> contentLeng);
			Bool WriteToStream(NN<IO::Stream> stm);

			static Bool GenerateMessageID(NN<Text::StringBuilderUTF8> sb, Text::CStringNZ fromAddr);
		};
	}
}
#endif
