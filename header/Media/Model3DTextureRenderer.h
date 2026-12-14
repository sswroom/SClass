#ifndef _SM_MEDIA_MODEL3DTEXTURERENDERER
#define _SM_MEDIA_MODEL3DTEXTURERENDERER
#include "Math/Coord2DDbl.h"
#include "Media/StaticImage.h"

namespace Media
{
	class Model3DTextureRenderer
	{
	public:
		static void DrawTriangle(NN<Media::StaticImage> target, UnsafeArray<const Math::Coord2DDbl> points, UnsafeArray<const Math::Coord2DDbl> uv, Optional<const Media::StaticImage> texture, Bool repeatU, Bool repeatV, UInt32 color);
	};
}
#endif
