#ifndef _SM_CRYPTO_TOKEN_JWTOKEN
#define _SM_CRYPTO_TOKEN_JWTOKEN
#include "Crypto/Cert/X509PrivKey.h"
#include "Crypto/Token/JWTParam.h"
#include "Crypto/Token/JWSignature.h"
#include "Data/StringMapObj.hpp"
#include "Net/SSLEngine.h"
#include "Text/StringBuilderUTF8.h"

namespace Crypto
{
	namespace Token
	{
		class JWToken
		{
		public:
			enum class VerifyType
			{
				Unknown,
				Azure,
				Password,
				Key
			};
		private:
			struct PayloadMapping
			{
				UnsafeArray<const UTF8Char> key;
				UIntOS keyLen;
				UnsafeArray<const UTF8Char> name;
				UIntOS nameLen;
			};
		private:
			JWSignature::Algorithm alg;
			Optional<Text::String> header;
			Optional<Text::String> payload;
			UnsafeArrayOpt<UInt8> sign;
			UIntOS signSize;

			static PayloadMapping payloadNames[];

			JWToken(JWSignature::Algorithm alg);
			void SetHeader(Text::CStringNZ header);
			void SetPayload(Text::CStringNZ payload);
			void SetSignature(UnsafeArray<const UInt8> sign, UIntOS signSize);
		public:
			~JWToken();

			JWSignature::Algorithm GetAlgorithm() const;
			Optional<Text::String> GetHeader() const;
			Optional<Text::String> GetPayload() const;
			VerifyType GetVerifyType(NN<JWTParam> param) const;
			Bool SignatureValid(Optional<Net::SSLEngine> ssl, UnsafeArray<const UInt8> key, UIntOS keyLeng, Crypto::Cert::X509Key::KeyType keyType);
			void ToString(NN<Text::StringBuilderUTF8> sb) const;

			Optional<Data::StringMapObj<Optional<Text::String>>> ParsePayload(NN<JWTParam> param, Bool keepDefault, Optional<Text::StringBuilderUTF8> sbErr);
			void FreeResult(NN<Data::StringMapObj<Optional<Text::String>>> result);

			static Optional<JWToken> Generate(JWSignature::Algorithm alg, Text::CStringNZ payload, Optional<Net::SSLEngine> ssl, UnsafeArray<const UInt8> key, UIntOS keyLeng, Crypto::Cert::X509Key::KeyType keyType);
			static Optional<JWToken> GenerateRSA(JWSignature::Algorithm alg, Text::CStringNZ payload, Optional<Net::SSLEngine> ssl, Text::CStringNZ keyId, NN<Crypto::Cert::X509PrivKey> key);
			static Optional<JWToken> Parse(Text::CStringNZ token, Optional<Text::StringBuilderUTF8> sbErr);
			static Text::CStringZ PayloadName(Text::CStringZ key);
			static Text::CStringZ VerifyTypeGetName(VerifyType verifyType);
		};
	}
}
#endif
