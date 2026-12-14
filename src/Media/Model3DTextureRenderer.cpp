#include "Stdafx.h"
#include "Math/Math_C.h"
#include "Media/Model3DTextureRenderer.h"

static Double ModelTextureCoordinate(Double v, Bool repeat)
{
	if (repeat)
		return v - Math_Fix(v);
	if (v < 0) return 0;
	if (v > 1) return 1;
	return v;
}

void Media::Model3DTextureRenderer::DrawTriangle(NN<Media::StaticImage> target, UnsafeArray<const Math::Coord2DDbl> points, UnsafeArray<const Math::Coord2DDbl> uv, Optional<const Media::StaticImage> texture, Bool repeatU, Bool repeatV, UInt32 color)
{
	if (target->info.pf != Media::PF_B8G8R8A8 || target->info.fourcc != 0 || target->info.dispSize.x == 0 || target->info.dispSize.y == 0)
		return;
	for (UIntOS i = 0; i < 3; i++)
	{
		if (Math::IsNAN(points[i].x) || Math::IsNAN(points[i].y) || Math::IsInfinity(points[i].x) || Math::IsInfinity(points[i].y))
			return;
	}
	Double area = (points[1].x - points[0].x) * (points[2].y - points[0].y) - (points[1].y - points[0].y) * (points[2].x - points[0].x);
	if (Math::IsNAN(area) || Math::IsInfinity(area) || Math_Abs(area) < 1e-20)
		return;
	Double minX = Math_Max(0.0, Math_Min(points[0].x, Math_Min(points[1].x, points[2].x)));
	Double minY = Math_Max(0.0, Math_Min(points[0].y, Math_Min(points[1].y, points[2].y)));
	Double maxX = Math_Min(UIntOS2Double(target->info.dispSize.x), Math_Max(points[0].x, Math_Max(points[1].x, points[2].x)));
	Double maxY = Math_Min(UIntOS2Double(target->info.dispSize.y), Math_Max(points[0].y, Math_Max(points[1].y, points[2].y)));
	if (minX >= maxX || minY >= maxY)
		return;

	NN<const Media::StaticImage> img;
	Bool textured = texture.SetTo(img) && img->info.fourcc == 0 && img->info.pf == Media::PF_B8G8R8A8 && img->info.dispSize.x > 0 && img->info.dispSize.y > 0;
	if (textured)
	{
		for (UIntOS i = 0; i < 3; i++)
		{
			if (Math::IsNAN(uv[i].x) || Math::IsNAN(uv[i].y) || Math::IsInfinity(uv[i].x) || Math::IsInfinity(uv[i].y))
				textured = false;
		}
	}
	UIntOS x0 = (UIntOS)minX;
	UIntOS y0 = (UIntOS)minY;
	UIntOS x1 = (UIntOS)maxX + ((Double)(UIntOS)maxX < maxX ? 1 : 0);
	UIntOS y1 = (UIntOS)maxY + ((Double)(UIntOS)maxY < maxY ? 1 : 0);
	UIntOS destStride = target->info.storeSize.x * 4;
	for (UIntOS y = y0; y < y1; y++)
	{
		for (UIntOS x = x0; x < x1; x++)
		{
			Double px = UIntOS2Double(x) + 0.5;
			Double py = UIntOS2Double(y) + 0.5;
			Double w0 = ((points[1].x - px) * (points[2].y - py) - (points[1].y - py) * (points[2].x - px)) / area;
			Double w1 = ((points[2].x - px) * (points[0].y - py) - (points[2].y - py) * (points[0].x - px)) / area;
			Double w2 = 1.0 - w0 - w1;
			if (w0 < 0 || w1 < 0 || w2 < 0)
				continue;
			UnsafeArray<UInt8> dst = target->data + y * destStride + x * 4;
			if (textured)
			{
				Double u = w0 * uv[0].x + w1 * uv[1].x + w2 * uv[2].x;
				Double v = w0 * uv[0].y + w1 * uv[1].y + w2 * uv[2].y;
				if (Math::IsNAN(u) || Math::IsInfinity(u) || Math::IsNAN(v) || Math::IsInfinity(v))
					continue;
				u = ModelTextureCoordinate(u, repeatU);
				v = ModelTextureCoordinate(v, repeatV);
				UIntOS tx = (UIntOS)(u * UIntOS2Double(img->info.dispSize.x));
				UIntOS ty = (UIntOS)((1.0 - v) * UIntOS2Double(img->info.dispSize.y));
				if (tx >= img->info.dispSize.x) tx = img->info.dispSize.x - 1;
				if (ty >= img->info.dispSize.y) ty = img->info.dispSize.y - 1;
				UnsafeArray<const UInt8> src = img->data + (ty * img->info.storeSize.x + tx) * 4;
				UInt32 alpha = (img->info.atype == Media::AT_ALPHA || img->info.atype == Media::AT_PREMUL_ALPHA) ? src[3] : 255;
				for (UIntOS c = 0; c < 3; c++)
				{
					UInt32 component = src[c];
					if (img->info.atype != Media::AT_PREMUL_ALPHA)
						component = component * alpha / 255;
					dst[c] = (UInt8)(component + (UInt32)dst[c] * (255 - alpha) / 255);
				}
			}
			else
			{
				dst[0] = (UInt8)color;
				dst[1] = (UInt8)(color >> 8);
				dst[2] = (UInt8)(color >> 16);
			}
			dst[3] = 255;
		}
	}
}
