#include "Stdafx.h"
#include "Crypto/Encrypt/TripleDES.h"

Crypto::Encrypt::TripleDES::TripleDES() : BlockCipher(8)
{
}

Crypto::Encrypt::TripleDES::TripleDES(UnsafeArray<const UInt8> key, UIntOS keyLen) : TripleDES()
{
	this->SetKey(key, keyLen);
}

Crypto::Encrypt::TripleDES::~TripleDES()
{
}

Bool Crypto::Encrypt::TripleDES::SetKey(UnsafeArray<const UInt8> key, UIntOS keyLen)
{
	if (keyLen != 16 && keyLen != 24)
	{
		return false;
	}
	if (!this->des1.SetKey(key, 8))
	{
		return false;
	}
	if (!this->des2.SetKey(key + 8, 8))
	{
		return false;
	}
	if (!this->des3.SetKey(keyLen == 16 ? key : key + 16, 8))
	{
		return false;
	}
	return true;
}

UIntOS Crypto::Encrypt::TripleDES::EncryptBlock(UnsafeArray<const UInt8> inBlock, UnsafeArray<UInt8> outBlock) const
{
	UInt8 temp1[8];
	UInt8 temp2[8];
	this->des1.EncryptBlock(inBlock, temp1);
	this->des2.DecryptBlock(temp1, temp2);
	return this->des3.EncryptBlock(temp2, outBlock);
}

UIntOS Crypto::Encrypt::TripleDES::DecryptBlock(UnsafeArray<const UInt8> inBlock, UnsafeArray<UInt8> outBlock) const
{
	UInt8 temp1[8];
	UInt8 temp2[8];
	this->des3.DecryptBlock(inBlock, temp1);
	this->des2.EncryptBlock(temp1, temp2);
	return this->des1.DecryptBlock(temp2, outBlock);
}
