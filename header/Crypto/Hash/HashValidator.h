#ifndef _SM_CRYPTO_HASH_HASHVALIDATOR
#define _SM_CRYPTO_HASH_HASHVALIDATOR
#include "Text/CString.h"

namespace Crypto
{
	namespace Hash
	{
		class HashValidatorSess;

		class HashValidator
		{
		public:
			virtual ~HashValidator(){};

			virtual NN<HashValidatorSess> CreateSess() = 0;
			virtual void DeleteSess(NN<HashValidatorSess> sess) = 0;
			virtual Bool SetHash(Text::CStringNZ hash) = 0;
			virtual Bool IsMatch(NN<HashValidatorSess> sess, Text::CStringNZ password) = 0;
		};
	}
}
#endif
