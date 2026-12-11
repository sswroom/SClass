#ifndef _SM_CRYPTO_ENCRYPT_TRIPLEDES
#define _SM_CRYPTO_ENCRYPT_TRIPLEDES
#include "Crypto/Encrypt/BlockCipher.h"
#include "Crypto/Encrypt/DES.h"

namespace Crypto
{
	namespace Encrypt
	{
		class TripleDES : public BlockCipher
		{
		private:
			DES des1;
			DES des2;
			DES des3;

		public:
			TripleDES();
			TripleDES(UnsafeArray<const UInt8> key, UIntOS keyLen);
			virtual ~TripleDES();

			Bool SetKey(UnsafeArray<const UInt8> key, UIntOS keyLen);

			virtual UIntOS EncryptBlock(UnsafeArray<const UInt8> inBlock, UnsafeArray<UInt8> outBlock) const;
			virtual UIntOS DecryptBlock(UnsafeArray<const UInt8> inBlock, UnsafeArray<UInt8> outBlock) const;
		};
	}
}
#endif
