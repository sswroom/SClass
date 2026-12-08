#include "Stdafx.h"
#include "Crypto/SecureRandom.h"
#include <windows.h>
#include <bcrypt.h>

Bool Crypto::SecureRandom::NextBytes(Data::ByteArray buff)
{
	UIntOS offset = 0;
	while (offset < buff.GetSize())
	{
		UIntOS remaining = buff.GetSize() - offset;
		ULONG size = remaining > 65536 ? 65536 : (ULONG)remaining;
		if (BCryptGenRandom(0, &buff.Arr()[offset], size, BCRYPT_USE_SYSTEM_PREFERRED_RNG) != 0)
			return false;
		offset += size;
	}
	return true;
}
