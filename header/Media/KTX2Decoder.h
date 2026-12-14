#ifndef _SM_MEDIA_KTX2DECODER
#define _SM_MEDIA_KTX2DECODER
#include "Data/ByteArray.h"
#include "Media/StaticImage.h"

namespace Media
{
	class KTX2Decoder
	{
	public:
		static Optional<Media::StaticImage> Decode(Data::ByteArrayR data);
	};
}
#endif
