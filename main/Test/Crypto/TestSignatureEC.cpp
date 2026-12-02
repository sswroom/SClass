#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/Core.h"
#include "Net/OSSocketFactory.h"
#include "Net/SSLEngineFactory.h"
#include "Parser/FileParser/X509Parser.h"

#include <stdio.h>

const Char key[] = 
	"-----BEGIN EC PRIVATE KEY-----\r\n"
	"MIGkAgEBBDBNK0jwKqqf8zkM+Z2l++9r8bzdTS/XCoB4N1J07dPxpByyJyGbhvIy\r\n"
	"1kLvY2gIvlmgBwYFK4EEACKhZANiAAQvPxAK2RhvH/k5inDa9oMxUZPvvb9fq8G3\r\n"
	"9dKW1tS+ywhejnKeu/48HXAXgx2g6qMJjEPpcTy/DaYm12r3GTaRzOBQmxSItStk\r\n"
	"lpQg5vf23Fc9fFrQ9AnQKrb1dgTkoxQ=\r\n"
	"-----END EC PRIVATE KEY-----\r\n";

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Int32 ret = 1;
	UInt8 signData[2048];
	UIntOS signLen;
	Net::OSSocketFactory sockf(true);
	Net::TCPClientFactory clif(sockf);
	Optional<Net::SSLEngine> ssl = Net::SSLEngineFactory::Create(clif, true);
	Optional<Crypto::Cert::X509File> x509 = nullptr;
	NN<Crypto::Cert::X509File> nnx509;
	NN<Net::SSLEngine> nnssl;
	if (ssl.SetTo(nnssl))
	{
		NN<Text::String> fileName = Text::String::New(UTF8STRC("Temp.key"));
		x509 = Parser::FileParser::X509Parser::ParseBuff(Data::ByteArrayR((const UInt8*)key, sizeof(key) - 1), fileName);
		fileName->Release();
	}
	NN<Crypto::Cert::X509Key> key;
	if (x509.SetTo(nnx509) && ssl.SetTo(nnssl) && nnx509->GetFileType() == Crypto::Cert::X509File::FileType::Key)
	{
		key = NN<Crypto::Cert::X509Key>::ConvertFrom(nnx509);
		if (!nnssl->Signature(key, Crypto::Hash::HashType::SHA256, CSTR("123456").ToByteArray(), signData, signLen))
		{
			printf("Error in generating signature\r\n");
		}
		else
		{
			Text::StringBuilderUTF8 sb;
			sb.AppendHexBuff(signData, signLen, ' ', Text::LineBreakType::CRLF);
			printf("Signature:\r\n%s\r\n", sb.ToPtr());
			
			if (nnssl->SignatureVerify(key, Crypto::Hash::HashType::SHA256, CSTR("123456").ToByteArray(), Data::ByteArrayR(signData, signLen)))
			{
				UIntOS publicSize;
				UnsafeArray<const UInt8> publicData;
				const UInt8 curveOID[] = {0x2b, 0x81, 0x04, 0x00, 0x22};
				if (key->GetECPublic(publicSize).SetTo(publicData))
				{
					NN<Crypto::Cert::X509Key> publicKey = Crypto::Cert::X509Key::FromECPublicKey(Data::ByteArrayR(publicData, publicSize), Data::ByteArrayR(curveOID, sizeof(curveOID)));
					const UInt8 invalidPoint[] = {0x04};
					NN<Crypto::Cert::X509Key> invalidKey = Crypto::Cert::X509Key::FromECPublicKey(Data::ByteArrayR(invalidPoint, sizeof(invalidPoint)), Data::ByteArrayR(curveOID, sizeof(curveOID)));
					if (nnssl->SignatureVerify(publicKey, Crypto::Hash::HashType::SHA256, CSTR("123456").ToByteArray(), Data::ByteArrayR(signData, signLen)) &&
						!nnssl->SignatureVerify(publicKey, Crypto::Hash::HashType::SHA256, CSTR("123457").ToByteArray(), Data::ByteArrayR(signData, signLen)) &&
						!nnssl->SignatureVerify(invalidKey, Crypto::Hash::HashType::SHA256, CSTR("123456").ToByteArray(), Data::ByteArrayR(signData, signLen)))
					{
						ret = 0;
					}
					invalidKey.Delete();
					publicKey.Delete();
				}
				if (ret != 0)
					printf("Error in verifying with EC public key\r\n");
			}
			else
			{
				printf("Error in verifying signature, len = %d\r\n", (UInt32)signLen);
			}
		}
	}
	else
	{
		printf("Error in parsing private key\r\n");
	}
	x509.Delete();
	ssl.Delete();
	return ret;
}
