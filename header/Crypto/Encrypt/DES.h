#ifndef _SM_CRYPTO_ENCRYPT_DES
#define _SM_CRYPTO_ENCRYPT_DES
#include "Crypto/Encrypt/BlockCipher.h"

namespace Crypto
{
	namespace Encrypt
	{
		class DES : public BlockCipher
		{
		private:
			UInt64 subkeys[16];

			static const UInt8 initialPermutation[64];
			static const UInt8 finalPermutation[64];
			static const UInt8 expansionPermutation[48];
			static const UInt8 roundPermutation[32];
			static const UInt8 permutedChoice1[56];
			static const UInt8 permutedChoice2[48];
			static const UInt8 roundShifts[16];
			static const UInt8 substitutionBoxes[8][64];			
		public:
			DES();
			DES(UnsafeArray<const UInt8> key, UIntOS keyLen);
			virtual ~DES();

			Bool SetKey(UnsafeArray<const UInt8> key, UIntOS keyLen);

			virtual UIntOS EncryptBlock(UnsafeArray<const UInt8> inBlock, UnsafeArray<UInt8> outBlock) const;
			virtual UIntOS DecryptBlock(UnsafeArray<const UInt8> inBlock, UnsafeArray<UInt8> outBlock) const;

			static UInt64 Permute(UInt64 value, UIntOS inputBits, UnsafeArray<const UInt8> table, UIntOS outputBits);
			static UInt32 DESFunction(UInt32 right, UInt64 subkey);
			static UInt64 DESBlock(UInt64 block, UnsafeArray<const UInt64> subkeys, Bool decrypt);
		};
	}
}
#endif
