#include "Stdafx.h"
#include "Crypto/Encrypt/DES.h"
#include "Core/ByteTool_C.h"

const UInt8 Crypto::Encrypt::DES::initialPermutation[64] =
{
	58,50,42,34,26,18,10,2,60,52,44,36,28,20,12,4,
	62,54,46,38,30,22,14,6,64,56,48,40,32,24,16,8,
	57,49,41,33,25,17,9,1,59,51,43,35,27,19,11,3,
	61,53,45,37,29,21,13,5,63,55,47,39,31,23,15,7
};

const UInt8 Crypto::Encrypt::DES::finalPermutation[64] =
{
	40,8,48,16,56,24,64,32,39,7,47,15,55,23,63,31,
	38,6,46,14,54,22,62,30,37,5,45,13,53,21,61,29,
	36,4,44,12,52,20,60,28,35,3,43,11,51,19,59,27,
	34,2,42,10,50,18,58,26,33,1,41,9,49,17,57,25
};

const UInt8 Crypto::Encrypt::DES::expansionPermutation[48] =
{
	32,1,2,3,4,5,4,5,6,7,8,9,8,9,10,11,12,13,
	12,13,14,15,16,17,16,17,18,19,20,21,20,21,22,23,24,25,
	24,25,26,27,28,29,28,29,30,31,32,1
};

const UInt8 Crypto::Encrypt::DES::roundPermutation[32] =
{
	16,7,20,21,29,12,28,17,1,15,23,26,5,18,31,10,
	2,8,24,14,32,27,3,9,19,13,30,6,22,11,4,25
};

const UInt8 Crypto::Encrypt::DES::permutedChoice1[56] =
{
	57,49,41,33,25,17,9,1,58,50,42,34,26,18,
	10,2,59,51,43,35,27,19,11,3,60,52,44,36,
	63,55,47,39,31,23,15,7,62,54,46,38,30,22,
	14,6,61,53,45,37,29,21,13,5,28,20,12,4
};

const UInt8 Crypto::Encrypt::DES::permutedChoice2[48] =
{
	14,17,11,24,1,5,3,28,15,6,21,10,23,19,12,4,
	26,8,16,7,27,20,13,2,41,52,31,37,47,55,30,40,
	51,45,33,48,44,49,39,56,34,53,46,42,50,36,29,32
};

const UInt8 Crypto::Encrypt::DES::roundShifts[16] =
{
	1,1,2,2,2,2,2,2,1,2,2,2,2,2,2,1
};

const UInt8 Crypto::Encrypt::DES::substitutionBoxes[8][64] =
{
	{
		14,4,13,1,2,15,11,8,3,10,6,12,5,9,0,7,
		0,15,7,4,14,2,13,1,10,6,12,11,9,5,3,8,
		4,1,14,8,13,6,2,11,15,12,9,7,3,10,5,0,
		15,12,8,2,4,9,1,7,5,11,3,14,10,0,6,13
	},
	{
		15,1,8,14,6,11,3,4,9,7,2,13,12,0,5,10,
		3,13,4,7,15,2,8,14,12,0,1,10,6,9,11,5,
		0,14,7,11,10,4,13,1,5,8,12,6,9,3,2,15,
		13,8,10,1,3,15,4,2,11,6,7,12,0,5,14,9
	},
	{
		10,0,9,14,6,3,15,5,1,13,12,7,11,4,2,8,
		13,7,0,9,3,4,6,10,2,8,5,14,12,11,15,1,
		13,6,4,9,8,15,3,0,11,1,2,12,5,10,14,7,
		1,10,13,0,6,9,8,7,4,15,14,3,11,5,2,12
	},
	{
		7,13,14,3,0,6,9,10,1,2,8,5,11,12,4,15,
		13,8,11,5,6,15,0,3,4,7,2,12,1,10,14,9,
		10,6,9,0,12,11,7,13,15,1,3,14,5,2,8,4,
		3,15,0,6,10,1,13,8,9,4,5,11,12,7,2,14
	},
	{
		2,12,4,1,7,10,11,6,8,5,3,15,13,0,14,9,
		14,11,2,12,4,7,13,1,5,0,15,10,3,9,8,6,
		4,2,1,11,10,13,7,8,15,9,12,5,6,3,0,14,
		11,8,12,7,1,14,2,13,6,15,0,9,10,4,5,3
	},
	{
		12,1,10,15,9,2,6,8,0,13,3,4,14,7,5,11,
		10,15,4,2,7,12,9,5,6,1,13,14,0,11,3,8,
		9,14,15,5,2,8,12,3,7,0,4,10,1,13,11,6,
		4,3,2,12,9,5,15,10,11,14,1,7,6,0,8,13
	},
	{
		4,11,2,14,15,0,8,13,3,12,9,7,5,10,6,1,
		13,0,11,7,4,9,1,10,14,3,5,12,2,15,8,6,
		1,4,11,13,12,3,7,14,10,15,6,8,0,5,9,2,
		6,11,13,8,1,4,10,7,9,5,0,15,14,2,3,12
	},
	{
		13,2,8,4,6,15,11,1,10,9,3,14,5,0,12,7,
		1,15,13,8,10,3,7,4,12,5,6,11,0,14,9,2,
		7,11,4,1,9,12,14,2,0,6,10,13,15,3,5,8,
		2,1,14,7,4,10,8,13,15,12,9,0,3,5,6,11
	}
};

Crypto::Encrypt::DES::DES() : BlockCipher(8)
{
	UIntOS i = 0;
	while (i < 16)
	{
		this->subkeys[i] = 0;
		i++;
	}
}

Crypto::Encrypt::DES::DES(UnsafeArray<const UInt8> key, UIntOS keyLen) : DES()
{
	this->SetKey(key, keyLen);
}

Crypto::Encrypt::DES::~DES()
{
}

Bool Crypto::Encrypt::DES::SetKey(UnsafeArray<const UInt8> key, UIntOS keyLen)
{
	if (keyLen != 8)
	{
		return false;
	}
	UInt64 keyValue = 0;
	UIntOS i = 0;
	while (i < 8)
	{
		keyValue = (keyValue << 8) | key[i];
		i++;
	}
	UInt64 permuted = Permute(keyValue, 64, permutedChoice1, 56);
	UInt32 left = (UInt32)(permuted >> 28);
	UInt32 right = (UInt32)(permuted & 0x0fffffff);
	UInt64 subkeys[16];
	i = 0;
	while (i < 16)
	{
		UIntOS shift = roundShifts[i];
		left = ((left << shift) | (left >> (28 - shift))) & 0x0fffffff;
		right = ((right << shift) | (right >> (28 - shift))) & 0x0fffffff;
		subkeys[i] = Permute(((UInt64)left << 28) | right, 56, permutedChoice2, 48);
		i++;
	}
	i = 0;
	while (i < 16)
	{
		this->subkeys[i] = subkeys[i];
		i++;
	}
	return true;
}

UIntOS Crypto::Encrypt::DES::EncryptBlock(UnsafeArray<const UInt8> inBlock, UnsafeArray<UInt8> outBlock) const
{
	UInt64 block = 0;
	UIntOS i = 0;
	while (i < 8)
	{
		block = (block << 8) | inBlock[i];
		i++;
	}
	UInt64 encrypted = DESBlock(block, this->subkeys, false);
	i = 8;
	while (i-- > 0)
	{
		outBlock[i] = (UInt8)encrypted;
		encrypted >>= 8;
	}
	return 8;
}

UIntOS Crypto::Encrypt::DES::DecryptBlock(UnsafeArray<const UInt8> inBlock, UnsafeArray<UInt8> outBlock) const
{
	UInt64 block = 0;
	UIntOS i = 0;
	while (i < 8)
	{
		block = (block << 8) | inBlock[i];
		i++;
	}
	UInt64 decrypted = DESBlock(block, this->subkeys, true);
	i = 8;
	while (i-- > 0)
	{
		outBlock[i] = (UInt8)decrypted;
		decrypted >>= 8;
	}
	return 8;
}

UInt64 Crypto::Encrypt::DES::Permute(UInt64 value, UIntOS inputBits, UnsafeArray<const UInt8> table, UIntOS outputBits)
{
	UInt64 result = 0;
	UIntOS i = 0;
	while (i < outputBits)
	{
		result = (result << 1) | ((value >> (inputBits - table[i])) & 1);
		i++;
	}
	return result;
}

UInt32 Crypto::Encrypt::DES::DESFunction(UInt32 right, UInt64 subkey)
{
	UInt64 expanded = Permute(right, 32, expansionPermutation, 48) ^ subkey;
	UInt32 substituted = 0;
	UIntOS i = 0;
	while (i < 8)
	{
		UInt8 value = (UInt8)((expanded >> (42 - i * 6)) & 0x3f);
		UInt8 row = (UInt8)(((value & 0x20) >> 4) | (value & 1));
		UInt8 column = (UInt8)((value >> 1) & 0x0f);
		substituted = (substituted << 4) | substitutionBoxes[i][row * 16 + column];
		i++;
	}
	return (UInt32)Permute(substituted, 32, roundPermutation, 32);
}

UInt64 Crypto::Encrypt::DES::DESBlock(UInt64 block, UnsafeArray<const UInt64> subkeys, Bool decrypt)
{
	UInt64 permuted = Permute(block, 64, initialPermutation, 64);
	UInt32 left = (UInt32)(permuted >> 32);
	UInt32 right = (UInt32)permuted;
	UIntOS round = 0;
	while (round < 16)
	{
		UInt32 next = left ^ DESFunction(right, subkeys[decrypt ? 15 - round : round]);
		left = right;
		right = next;
		round++;
	}
	return Permute(((UInt64)right << 32) | left, 64, finalPermutation, 64);
}
