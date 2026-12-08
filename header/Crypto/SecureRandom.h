#ifndef _SM_CRYPTO_SECURERANDOM
#define _SM_CRYPTO_SECURERANDOM
#include "Data/ByteArray.h"

namespace Crypto
{
	class SecureRandom
	{
	public:
		static Bool NextBytes(Data::ByteArray buff);
	};
}
#endif
