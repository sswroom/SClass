#ifndef _SM_DATA_COMPRESS_DRACODECODER
#define _SM_DATA_COMPRESS_DRACODECODER
#include "Data/ByteBuffer.h"

namespace Data
{
	namespace Compress
	{
		class DracoDecoder
		{
		public:
			static Bool DecodeMesh(Data::ByteArrayR data, UInt32 positionId, UInt32 uvId, Bool hasUV, Data::ByteBuffer &positions, Data::ByteBuffer &uv, Data::ByteBuffer &indices);
		};
	}
}
#endif
