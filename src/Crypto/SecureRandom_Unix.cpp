#include "Stdafx.h"
#include "Crypto/SecureRandom.h"
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

Bool Crypto::SecureRandom::NextBytes(Data::ByteArray buff)
{
	int flags = O_RDONLY;
#ifdef O_CLOEXEC
	flags |= O_CLOEXEC;
#endif
	int fd;
	do
	{
		fd = open("/dev/urandom", flags);
	} while (fd < 0 && errno == EINTR);
	if (fd < 0)
		return false;
	UIntOS offset = 0;
	while (offset < buff.GetSize())
	{
		UIntOS remaining = buff.GetSize() - offset;
		if (remaining > 65536)
			remaining = 65536;
		ssize_t n = read(fd, &buff.Arr()[offset], remaining);
		if (n < 0 && errno == EINTR)
			continue;
		if (n <= 0)
		{
			close(fd);
			return false;
		}
		offset += (UIntOS)n;
	}
	close(fd);
	return true;
}
