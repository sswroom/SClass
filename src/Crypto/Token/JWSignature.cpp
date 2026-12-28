#include "Stdafx.h"
#include "Crypto/Cert/X509Key.h"
#include "Crypto/Hash/HMAC.h"
#include "Crypto/Hash/SHA256.h"
#include "Crypto/Hash/SHA384.h"
#include "Crypto/Hash/SHA512.h"
#include "Crypto/Token/JWSignature.h"
#include "Text/EnumFinder.hpp"
#include "Text/TextBinEnc/Base64Enc.h"

Crypto::Token::JWSignature::JWSignature(Optional<Net::SSLEngine> ssl, Algorithm alg, UnsafeArray<const UInt8> privateKey, UIntOS privateKeyLeng, Crypto::Cert::X509Key::KeyType keyType)
{
	this->ssl = ssl;
	this->alg = alg;
	this->keyType = keyType;
	this->hashValSize = 0;
	this->privateKey = MemAllocArr(UInt8, privateKeyLeng);
	MemCopyNO(this->privateKey.Ptr(), privateKey.Ptr(), privateKeyLeng);
	this->privateKeyLeng = privateKeyLeng;
}

Crypto::Token::JWSignature::~JWSignature()
{
	MemFreeArr(this->privateKey);
}

Bool Crypto::Token::JWSignature::CalcHash(UnsafeArray<const UInt8> buff, UIntOS buffSize)
{
	NN<Crypto::Hash::HashAlgorithm> hash;
	switch (alg)
	{
	case Algorithm::HS256:
		{
			Crypto::Hash::SHA256 ihash;
			NEW_CLASSNN(hash, Crypto::Hash::HMAC(ihash, this->privateKey, this->privateKeyLeng));
		}
		break;
	case Algorithm::HS384:
		{
			Crypto::Hash::SHA384 ihash;
			NEW_CLASSNN(hash, Crypto::Hash::HMAC(ihash, this->privateKey, this->privateKeyLeng));
		}
		break;
	case Algorithm::HS512:
		{
			Crypto::Hash::SHA512 ihash;
			NEW_CLASSNN(hash, Crypto::Hash::HMAC(ihash, this->privateKey, this->privateKeyLeng));
		}
		break;
	case Algorithm::RS256:
	case Algorithm::RS384:
	case Algorithm::RS512:
		{
			NN<Net::SSLEngine> ssl;
			if (!this->ssl.SetTo(ssl) || this->keyType != Crypto::Cert::X509Key::KeyType::RSA)
			{
				return false;
			}
			NN<Crypto::Cert::X509Key> key;
			Bool succ = false;
			NEW_CLASSNN(key, Crypto::Cert::X509Key(CSTR("rsakey"), Data::ByteArray(this->privateKey, this->privateKeyLeng), Crypto::Cert::X509Key::KeyType::RSA));
			if (alg == Algorithm::RS256)
				succ = ssl->Signature(key, Crypto::Hash::HashType::SHA256, Data::ByteArrayR(buff, buffSize), this->hashVal, this->hashValSize);
			else if (alg == Algorithm::RS384)
				succ = ssl->Signature(key, Crypto::Hash::HashType::SHA384, Data::ByteArrayR(buff, buffSize), this->hashVal, this->hashValSize);
			if (alg == Algorithm::RS512)
				succ = ssl->Signature(key, Crypto::Hash::HashType::SHA512, Data::ByteArrayR(buff, buffSize), this->hashVal, this->hashValSize);
			key.Delete();
			return succ;
		}
		break;
	case Algorithm::PS256:
	case Algorithm::PS384:
	case Algorithm::PS512:
	case Algorithm::ES256:
	case Algorithm::ES256K:
	case Algorithm::ES384:
	case Algorithm::ES512:
	case Algorithm::EDDSA:
	case Algorithm::Unknown:
	default:
		return false;
	}

	hash->Calc(buff.Ptr(), buffSize);
	hash->GetValue(this->hashVal);
	this->hashValSize = hash->GetResultSize();
	hash.Delete();
	return true;
}

Bool Crypto::Token::JWSignature::VerifyHash(UnsafeArray<const UInt8> buff, UIntOS buffSize, UnsafeArray<const UInt8> signature, UIntOS signatureSize)
{
	NN<Crypto::Hash::HashAlgorithm> hash;
	switch (alg)
	{
	case Algorithm::HS256:
		{
			Crypto::Hash::SHA256 ihash;
			NEW_CLASSNN(hash, Crypto::Hash::HMAC(ihash, this->privateKey, this->privateKeyLeng));
		}
		break;
	case Algorithm::HS384:
		{
			Crypto::Hash::SHA384 ihash;
			NEW_CLASSNN(hash, Crypto::Hash::HMAC(ihash, this->privateKey, this->privateKeyLeng));
		}
		break;
	case Algorithm::HS512:
		{
			Crypto::Hash::SHA512 ihash;
			NEW_CLASSNN(hash, Crypto::Hash::HMAC(ihash, this->privateKey, this->privateKeyLeng));
		}
		break;
	case Algorithm::RS256:
	case Algorithm::RS384:
	case Algorithm::RS512:
		{
			NN<Net::SSLEngine> ssl;
			if (!this->ssl.SetTo(ssl) || (this->keyType != Crypto::Cert::X509Key::KeyType::RSA && this->keyType != Crypto::Cert::X509Key::KeyType::RSAPublic))
			{
				return false;
			}
			NN<Crypto::Cert::X509Key> key;
			Bool succ = false;
			NEW_CLASSNN(key, Crypto::Cert::X509Key(CSTR("rsakey"), Data::ByteArray(this->privateKey, this->privateKeyLeng), this->keyType));
			if (alg == Algorithm::RS256)
				succ = ssl->SignatureVerify(key, Crypto::Hash::HashType::SHA256, Data::ByteArrayR(buff, buffSize), Data::ByteArrayR(signature, signatureSize));
			else if (alg == Algorithm::RS384)
				succ = ssl->SignatureVerify(key, Crypto::Hash::HashType::SHA384, Data::ByteArrayR(buff, buffSize), Data::ByteArrayR(signature, signatureSize));
			else if (alg == Algorithm::RS512)
				succ = ssl->SignatureVerify(key, Crypto::Hash::HashType::SHA512, Data::ByteArrayR(buff, buffSize), Data::ByteArrayR(signature, signatureSize));
			key.Delete();
			return succ;
		}
		break;
	case Algorithm::PS256:
	case Algorithm::PS384:
	case Algorithm::PS512:
	case Algorithm::ES256:
	case Algorithm::ES256K:
	case Algorithm::ES384:
	case Algorithm::ES512:
	case Algorithm::EDDSA:
	case Algorithm::Unknown:
	default:
		return false;
	}

	if (signatureSize != hash->GetResultSize())
	{
		hash.Delete();
		return false;
	}
	UInt8 hashVal[256];
	hash->Calc(buff.Ptr(), buffSize);
	hash->GetValue(hashVal);
	hash.Delete();
	return Text::StrEqualsC(hashVal, signatureSize, signature, signatureSize);
}

Bool Crypto::Token::JWSignature::GetHashB64(NN<Text::StringBuilderUTF8> sb) const
{
	if (this->hashValSize == 0)
	{
		return false;
	}
	Text::TextBinEnc::Base64Enc b64(Text::TextBinEnc::Base64Enc::Charset::URL, true);
	b64.EncodeBin(sb, this->hashVal, this->hashValSize);
	return true;
}

UnsafeArray<const UInt8> Crypto::Token::JWSignature::GetSignature() const
{
	return this->hashVal;
}

UIntOS Crypto::Token::JWSignature::GetSignatureLen() const
{
	return this->hashValSize;
}

Text::CStringZ Crypto::Token::JWSignature::AlgorithmGetName(Algorithm alg)
{
	switch (alg)
	{
	case Algorithm::HS256:
		return CSTR("HS256");
	case Algorithm::HS384:
		return CSTR("HS384");
	case Algorithm::HS512:
		return CSTR("HS512");
	case Algorithm::PS256:
		return CSTR("PS256");
	case Algorithm::PS384:
		return CSTR("PS384");
	case Algorithm::PS512:
		return CSTR("PS512");
	case Algorithm::RS256:
		return CSTR("RS256");
	case Algorithm::RS384:
		return CSTR("RS384");
	case Algorithm::RS512:
		return CSTR("RS512");
	case Algorithm::ES256:
		return CSTR("ES256");
	case Algorithm::ES256K:
		return CSTR("ES256K");
	case Algorithm::ES384:
		return CSTR("ES384");
	case Algorithm::ES512:
		return CSTR("ES512");
	case Algorithm::EDDSA:
		return CSTR("EdDSA");
	case Algorithm::Unknown:
	default:
		return CSTR("UNK");
	}
}

Crypto::Token::JWSignature::Algorithm Crypto::Token::JWSignature::AlgorithmGetByName(Text::CStringNZ name)
{
	Text::EnumFinder<Algorithm> finder(name, Algorithm::Unknown);
	finder.Entry(CSTR("HS256"), Algorithm::HS256);
	finder.Entry(CSTR("HS384"), Algorithm::HS384);
	finder.Entry(CSTR("HS512"), Algorithm::HS512);
	finder.Entry(CSTR("PS256"), Algorithm::PS256);
	finder.Entry(CSTR("PS384"), Algorithm::PS384);
	finder.Entry(CSTR("PS512"), Algorithm::PS512);
	finder.Entry(CSTR("RS256"), Algorithm::RS256);
	finder.Entry(CSTR("RS384"), Algorithm::RS384);
	finder.Entry(CSTR("RS512"), Algorithm::RS512);
	finder.Entry(CSTR("ES256"), Algorithm::ES256);
	finder.Entry(CSTR("ES256K"), Algorithm::ES256K);
	finder.Entry(CSTR("ES384"), Algorithm::ES384);
	finder.Entry(CSTR("ES512"), Algorithm::ES512);
	finder.Entry(CSTR("EdDSA"), Algorithm::EDDSA);
	return finder.GetResult();
}
