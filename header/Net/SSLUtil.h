#ifndef _SM_NET_SSLUTIL
#define _SM_NET_SSLUTIL
#include "Crypto/Cert/X509File.h"
#include "Text/CString.h"
#include "Text/StringBuilderUTF8.h"

namespace Net
{
	enum class SSLVer
	{
		SSL3_0 = 0x300,
		TLS1_0 = 0x301,
		TLS1_1 = 0x302,
		TLS1_2 = 0x303,
		TLS1_3 = 0x304
	};

	struct SSLCipherSuite
	{
		UInt16 id;
		UnsafeArray<const UTF8Char> name;
		UIntOS nameLen;
	};

	class SSLUtil
	{
	private:
		static SSLCipherSuite csuitesObj[];
		static UInt16 csuites[];
		static UIntOS GenClientHello(UInt8 *buff, Text::CStringNZ serverHost, SSLVer ver);
	public:
		static UIntOS GenSSLClientHello(UInt8 *buff, Text::CStringNZ serverHost, SSLVer ver);
		static void ParseResponse(const UInt8 *buff, UIntOS packetSize, NN<Text::StringBuilderUTF8> sb, OutParam<Optional<Crypto::Cert::X509File>> cert);
		static Bool IncompleteHandshake(const UInt8 *buff, UIntOS packetSize);

		static Text::CStringZ AlertLevelGetName(UInt8 level);
		static Text::CStringZ AlertDescGetName(UInt8 desc);
		static Text::CStringZ RecordTypeGetName(UInt8 recordType);
		static Text::CStringZ HandshakeTypeGetName(UInt8 hsType);
		static Text::CStringZ CompressionMethodGetName(UInt8 method);
		static Text::CStringZ ExtensionTypeGetName(UInt16 extType);
		static Text::CStringZ ECPointFormatGetName(UInt8 fmt);
		static SSLCipherSuite *CipherSuiteGet(UInt16 cipherSuite);
		static Text::CStringZ CipherSuiteGetName(UInt16 cipherSuite);
	};

	Text::CStringZ SSLVerGetName(UInt16 ver);
}
#endif