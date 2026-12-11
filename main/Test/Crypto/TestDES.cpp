#include "Stdafx.h"
#include "Core/Core.h"
#include "Crypto/Encrypt/DES.h"
#include "Crypto/Encrypt/TripleDES.h"
#include "Core/ByteTool_C.h"

Bool DESTest(UInt64 key, UInt64 plainText, UInt64 cipherText)
{
	UInt8 keyBuff[8];
	UInt8 plainBuff[8];
	UInt8 cipherBuff[8];
	WriteMUInt64(keyBuff, key);
	WriteMUInt64(plainBuff, plainText);
	Crypto::Encrypt::DES des(keyBuff, 8);
	des.Encrypt(plainBuff, 8, cipherBuff);
	if (ReadMUInt64(cipherBuff) != cipherText)
	{
		return false;
	}
	des.Decrypt(cipherBuff, 8, plainBuff);
	return ReadMUInt64(plainBuff) == plainText;
}

Bool TripleDESTest(UInt64 key1, UInt64 key2, UInt64 key3, UIntOS keyLen, UInt64 plainText, UInt64 cipherText)
{
	UInt8 keyBuff[24];
	UInt8 plainBuff[8];
	UInt8 cipherBuff[8];
	WriteMUInt64(&keyBuff[0], key1);
	WriteMUInt64(&keyBuff[8], key2);
	WriteMUInt64(&keyBuff[16], key3);
	WriteMUInt64(plainBuff, plainText);
	Crypto::Encrypt::TripleDES des(keyBuff, keyLen);
	des.Encrypt(plainBuff, 8, cipherBuff);
	if (ReadMUInt64(cipherBuff) != cipherText)
	{
		return false;
	}
	des.Decrypt(cipherBuff, 8, plainBuff);
	return ReadMUInt64(plainBuff) == plainText;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	if (!DESTest(0x133457799bbcdff1, 0x0123456789abcdef, 0x85e813540f0ab405)) return 1;
	if (!DESTest(0x0000000000000000, 0x0000000000000000, 0x8ca64de9c1b123a7)) return 1;
	if (!TripleDESTest(0x0123456789abcdef, 0x23456789abcdef01, 0x0000000000000000, 16, 0x0000000000000000, 0x86e965bd1ec44461)) return 1;
	if (!TripleDESTest(0x0123456789abcdef, 0xfedcba9876543210, 0x0011223344556677, 24, 0x0000000000000000, 0xcbe6a76f9e351c6f)) return 1;
	return 0;
}
