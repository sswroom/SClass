#include "Stdafx.h"
#include "MyMemory.h"
#include "Math/Math_C.h"
#include "Math/Geometry/VectorImage.h"
#include "Media/StaticImage.h"

Math::Geometry::VectorImage::VectorImage(UInt32 srid, NN<Media::SharedImage> img, Math::Coord2DDbl tl, Math::Coord2DDbl br, Math::Coord2DDbl size, Bool scnCoord, Optional<Text::String> srcAddr, Int64 timeStart, Int64 timeEnd) : Math::Geometry::Vector2D(srid)
{
	this->img = img->Clone();
	NN<Media::StaticImage> simg;
	if (img->GetImage(nullptr).SetTo(simg))
	{
		this->srcRect = Math::RectAreaDbl(Math::Coord2DDbl(0, 0), simg->info.dispSize.ToDouble());
	}
	else
	{
		this->srcRect = Math::RectAreaDbl(Math::Coord2DDbl(0, 0), size);
	}
	if (scnCoord)
	{
		this->tl = tl;
		this->br = br;
		this->size = size;
	}
	else
	{
		this->size = Math::Coord2DDbl(0, 0);
		this->tl = tl.Min(br);
		this->br = tl.Max(br);
	}
	this->tr = Math::Coord2DDbl(br.x, tl.y);
	this->bl = Math::Coord2DDbl(tl.x, br.y);
	this->scnCoord = scnCoord;
	this->hasHeight = false;
	this->height = 0;
	this->srcAddr = Text::String::CopyOrNull(srcAddr);
	this->timeStart = timeStart;
	this->timeEnd = timeEnd;
	this->srcAlpha = -1;
	this->hasZIndex = false;
	this->zIndex = 0;
}

Math::Geometry::VectorImage::VectorImage(UInt32 srid, NN<Media::SharedImage> img, Math::Coord2DDbl tl, Math::Coord2DDbl br, Math::Coord2DDbl size, Bool scnCoord, Text::CString srcAddr, Int64 timeStart, Int64 timeEnd) : Math::Geometry::Vector2D(srid)
{
	this->img = img->Clone();
	NN<Media::StaticImage> simg;
	if (img->GetImage(nullptr).SetTo(simg))
	{
		this->srcRect = Math::RectAreaDbl(Math::Coord2DDbl(0, 0), simg->info.dispSize.ToDouble());
	}
	else
	{
		this->srcRect = Math::RectAreaDbl(Math::Coord2DDbl(0, 0), size);
	}
	if (scnCoord)
	{
		this->tl = tl;
		this->br = br;
		this->size = size;
	}
	else
	{
		this->size = Math::Coord2DDbl(0, 0);
		this->tl = tl.Min(br);
		this->br = tl.Max(br);
	}
	this->tr = Math::Coord2DDbl(br.x, tl.y);
	this->bl = Math::Coord2DDbl(tl.x, br.y);
	this->scnCoord = scnCoord;
	this->hasHeight = false;
	this->height = 0;
	this->srcAddr = Text::String::NewOrNull(srcAddr);
	this->timeStart = timeStart;
	this->timeEnd = timeEnd;
	this->srcAlpha = -1;
	this->hasZIndex = false;
	this->zIndex = 0;
}

Math::Geometry::VectorImage::~VectorImage()
{
	this->img.Delete();
	OPTSTR_DEL(this->srcAddr);
}

Math::Geometry::Vector2D::VectorType Math::Geometry::VectorImage::GetVectorType() const
{
	return Math::Geometry::Vector2D::VectorType::Image;
}

Math::Coord2DDbl Math::Geometry::VectorImage::GetCenter() const
{
	return (this->tl + this->br) * 0.5;
}

NN<Math::Geometry::Vector2D> Math::Geometry::VectorImage::Clone() const
{
	NN<Math::Geometry::VectorImage> vimg;
	NEW_CLASSNN(vimg, Math::Geometry::VectorImage(this->srid, this->img, this->tl, this->br, this->size, this->scnCoord, this->srcAddr, this->timeStart, this->timeEnd));
	vimg->tr = this->tr;
	vimg->bl = this->bl;
	if (this->hasHeight)
	{
		vimg->SetHeight(this->height);
	}
	if (this->hasZIndex)
	{
		vimg->SetZIndex(this->zIndex);
	}
	vimg->SetSrcAlpha(this->srcAlpha);
	return vimg;
}

Math::RectAreaDbl Math::Geometry::VectorImage::GetBounds() const
{
 	if (this->scnCoord)
	{
		return Math::RectAreaDbl(this->tl, this->br);
	}
	else
	{
		Math::Coord2DDbl min = tl.Min(br).Min(tr).Min(bl);
		Math::Coord2DDbl max = tl.Max(br).Max(tr).Max(bl);
		return Math::RectAreaDbl(min, max);
	}
}

Double Math::Geometry::VectorImage::CalBoundarySqrDistance(Math::Coord2DDbl pt, OutParam<Math::Coord2DDbl> nearPt) const
{
	Bool hCenter = false;
	Bool vCenter = false;
	Math::Coord2DDbl near;
	if (pt.x > br.x)
	{
		near.x = br.x;
	}
	else if (pt.x < tl.x)
	{
		near.x = tl.x;
	}
	else
	{
		near.x = pt.x;
		hCenter = true;
	}
	if (pt.y > br.y)
	{
		near.y = br.y;
	}
	else if (pt.y < tl.y)
	{
		near.y = tl.y;
	}
	else
	{
		near.y = pt.y;
		vCenter = true;
	}
	if (hCenter && vCenter)
	{
		Double d[4];
		d[0] = pt.x - tl.x;
		d[1] = pt.y - tl.y;
		d[2] = br.x - pt.x;
		d[3] = br.y - pt.y;
		UIntOS minIndex = 0;
		if (d[minIndex] > d[1])
		{
			minIndex = 1;
		}
		if (d[minIndex] > d[2])
		{
			minIndex = 2;
		}
		if (d[minIndex] > d[3])
		{
			minIndex = 3;
		}
		switch (minIndex)
		{
		case 0:
			near = Math::Coord2DDbl(tl.x, pt.y);
			break;
		case 1:
			near = Math::Coord2DDbl(pt.x, tl.y);
			break;
		case 2:
			near = Math::Coord2DDbl(br.x, pt.y);
			break;
		case 3:
		default:
			near = Math::Coord2DDbl(pt.x, br.y);
			break;
		}
	}
	nearPt.Set(near);
	near = pt - near;
	near = near * near;
	return near.x + near.y;
}

Double Math::Geometry::VectorImage::CalSqrDistance(Math::Coord2DDbl pt, OutParam<Math::Coord2DDbl> nearPt) const
{
	Math::Coord2DDbl near;
	if (pt.x > br.x)
	{
		near.x = br.x;
	}
	else if (pt.x < tl.x)
	{
		near.x = tl.x;
	}
	else
	{
		near.x = pt.x;
	}
	if (pt.y > br.y)
	{
		near.y = br.y;
	}
	else if (pt.y < tl.y)
	{
		near.y = tl.y;
	}
	else
	{
		near.y = pt.y;
	}
	nearPt.Set(near);
	near = pt - near;
	near = near * near;
	return near.x + near.y;
}

Double Math::Geometry::VectorImage::CalArea() const
{
	return 0;
}

Bool Math::Geometry::VectorImage::JoinVector(NN<const Math::Geometry::Vector2D> vec)
{
	return false;
}

Bool Math::Geometry::VectorImage::HasZ() const
{
	return this->hasHeight;
}

Bool Math::Geometry::VectorImage::GetZBounds(OutParam<Double> min, OutParam<Double> max) const
{
	if (hasHeight)
	{
		min.Set(this->height);
		max.Set(this->height);
		return true;
	}
	return false;
}

Bool Math::Geometry::VectorImage::GetMBounds(OutParam<Double> min, OutParam<Double> max) const
{
	return false;
}

void Math::Geometry::VectorImage::Convert(NN<Math::CoordinateConverter> converter)
{
	if (this->scnCoord)
	{
/*		if (converter->ConvertScreen())
		{
			this->srid = destCSys->GetSRID();
		}*/
	}
	else
	{
		tl = converter->Convert2D(tl);
		tr = converter->Convert2D(tr);
		br = converter->Convert2D(br);
		bl = converter->Convert2D(bl);
		this->srid = converter->GetOutputSRID();
	}
}

Bool Math::Geometry::VectorImage::Equals(NN<const Vector2D> vec, Bool sameTypeOnly, Bool nearlyVal, Bool no3DGeometry) const
{
	if (vec->GetVectorType() != VectorType::Image)
	{
		return false;
	}
//	Math::VectorImage *img = (Math::VectorImage*)vec;
	return false;
}

UIntOS Math::Geometry::VectorImage::GetCoordinates(NN<Data::ArrayListA<Math::Coord2DDbl>> coordList) const
{
	if (this->scnCoord)
	{
		coordList->Add(this->tl);
		coordList->Add(Math::Coord2DDbl(this->tl.x + this->size.x, this->tl.y));
		coordList->Add(this->tl + this->size);
		coordList->Add(Math::Coord2DDbl(this->tl.x, this->tl.y + this->size.y));
	}
	else
	{
		coordList->Add(this->tl);
		coordList->Add(this->tr);
		coordList->Add(this->br);
		coordList->Add(this->bl);
	}
	return 4;
}

Bool Math::Geometry::VectorImage::InsideOrTouch(Math::Coord2DDbl coord) const
{
	return this->tl.x <= coord.x && this->tl.y <= coord.y && this->br.x >= coord.x && this->br.y >= coord.y;
}

void Math::Geometry::VectorImage::SwapXY()
{
	this->tl = this->tl.SwapXY();
	this->br = this->br.SwapXY();
	this->size = this->size.SwapXY();
}

void Math::Geometry::VectorImage::MultiplyCoordinatesXY(Double v)
{
	this->tl = this->tl * v;
	this->br = this->br * v;
	this->size = this->size * v;
}

UIntOS Math::Geometry::VectorImage::GetPointCount() const
{
	return 4;
}

Bool Math::Geometry::VectorImage::HasArea() const
{
	return true;
}

UIntOS Math::Geometry::VectorImage::CalcHIntersacts(Double y, NN<Data::ArrayListNative<Double>> xList) const
{
	if (y >= this->tl.y && y < this->br.y)
	{
		xList->Add(this->tl.x);
		xList->Add(this->br.x);
		return 2;
	}
	return 0;
}

Math::Coord2DDbl Math::Geometry::VectorImage::GetDisplayCenter() const
{
	return this->GetCenter();
}

Bool Math::Geometry::VectorImage::IsValid() const
{
	return Vector2D::IsValid() &&
		!Math::IsNAN(this->size.x) && !Math::IsInfinity(this->size.x) &&
		!Math::IsNAN(this->size.y) && !Math::IsInfinity(this->size.y) &&
		(!this->scnCoord || (!Math::IsNAN(this->br.x) && !Math::IsInfinity(this->br.x) &&
			!Math::IsNAN(this->br.y) && !Math::IsInfinity(this->br.y))) &&
		!Math::IsNAN(this->srcRect.min.x) && !Math::IsInfinity(this->srcRect.min.x) &&
		!Math::IsNAN(this->srcRect.min.y) && !Math::IsInfinity(this->srcRect.min.y) &&
		!Math::IsNAN(this->srcRect.max.x) && !Math::IsInfinity(this->srcRect.max.x) &&
		!Math::IsNAN(this->srcRect.max.y) && !Math::IsInfinity(this->srcRect.max.y) &&
		!Math::IsNAN(this->srcAlpha) && !Math::IsInfinity(this->srcAlpha) &&
		(!this->hasHeight || (!Math::IsNAN(this->height) && !Math::IsInfinity(this->height)));
}

Optional<Text::String> Math::Geometry::VectorImage::GetSourceAddr() const
{
	return this->srcAddr;
}

void Math::Geometry::VectorImage::SetHeight(Double height)
{
	this->hasHeight = true;
	this->height = height;
}

Double Math::Geometry::VectorImage::GetHeight() const
{
	return this->height;
}

Int64 Math::Geometry::VectorImage::GetTimeStart() const
{
	return this->timeStart;
}

Int64 Math::Geometry::VectorImage::GetTimeEnd() const
{
	return this->timeEnd;
}

void Math::Geometry::VectorImage::SetSrcAlpha(Double srcAlpha)
{
	this->srcAlpha = srcAlpha;
}

Bool Math::Geometry::VectorImage::HasSrcAlpha() const
{
	return this->srcAlpha >= 0 && this->srcAlpha < 1;
}

Double Math::Geometry::VectorImage::GetSrcAlpha() const
{
	return this->srcAlpha;
}

void Math::Geometry::VectorImage::SetZIndex(Int32 zIndex)
{
	this->zIndex = zIndex;
	this->hasZIndex = true;
}

Bool Math::Geometry::VectorImage::HasZIndex() const
{
	return this->hasZIndex;
}

Int32 Math::Geometry::VectorImage::GetZIndex() const
{
	return this->zIndex;
}

Math::RectAreaDbl Math::Geometry::VectorImage::GetScreenBounds(Double scnWidth, Double scnHeight, Double hdpi, Double vdpi) const
{
	NN<Media::StaticImage> simg;
	if (!this->img->GetImage(0).SetTo(simg))
	{
		return Math::RectAreaDbl(0, 0, 0, 0);
	}
	Double scnX;
	Double scnY;
	Double sizeX;
	Double sizeY;

	if (this->size.x == 0 && this->size.y == 0)
	{
		sizeX = UIntOS2Double(simg->info.dispSize.x) * hdpi / simg->info.hdpi;
		sizeY = UIntOS2Double(simg->info.dispSize.y) * vdpi / simg->info.vdpi;
	}
	else if (this->size.x == 0)
	{
		sizeY = UIntOS2Double(scnHeight) * this->size.y;
		sizeX = UIntOS2Double(scnHeight) * this->size.y * UIntOS2Double(simg->info.dispSize.x) / UIntOS2Double(simg->info.dispSize.y);
	}
	else if (this->size.y == 0)
	{
		sizeX = scnWidth * this->size.x;
		sizeY = scnWidth * this->size.x * UIntOS2Double(simg->info.dispSize.y) / UIntOS2Double(simg->info.dispSize.x);
	}
	else
	{
		sizeX = scnWidth * this->size.x;
		sizeY = scnHeight * this->size.y;
	}

	scnX = scnWidth * this->tl.x - sizeX * this->br.x;
	scnY = scnHeight * (1 - this->tl.y) - sizeY * (1 - this->br.y);
	return Math::RectAreaDbl(scnX, scnY, sizeX, sizeY);
}

Math::Size2DDbl Math::Geometry::VectorImage::GetVectorSize() const
{
	return this->size;
}

Bool Math::Geometry::VectorImage::IsScnCoord() const
{
	return this->scnCoord;
}

void Math::Geometry::VectorImage::SetBounds(Double minX, Double minY, Double maxX, Double maxY)
{
	this->tl.x = minX;
	this->tl.y = minY;
	this->tr.x = maxX;
	this->tr.y = minY;
	this->br.x = maxX;
	this->br.y = maxY;
	this->bl.x = minX;
	this->bl.y = maxY;
}

Optional<Media::StaticImage> Math::Geometry::VectorImage::GetImage(OptOut<UInt32> imgTimeMS) const
{
	return this->img->GetImage(imgTimeMS);
}

Optional<Media::StaticImage> Math::Geometry::VectorImage::GetImage(Double width, Double height, OptOut<UInt32> imgTimeMS) const
{
	if (width < 0)
		width = -width;
	if (height < 0)
		height = -height;
	return this->img->GetPrevImage(width, height, imgTimeMS);
}

void Math::Geometry::VectorImage::SetSrcRect(Math::RectAreaDbl srcRect)
{
	this->srcRect = srcRect;
}

Math::RectAreaDbl Math::Geometry::VectorImage::GetSrcRect() const
{
	return this->srcRect;
}

void Math::Geometry::VectorImage::SetCoordinates(Math::Coord2DDbl tl, Math::Coord2DDbl tr, Math::Coord2DDbl br, Math::Coord2DDbl bl)
{
	this->tl = tl;
	this->tr = tr;
	this->br = br;
	this->bl = bl;
}

NN<Math::Geometry::VectorImage> Math::Geometry::VectorImage::CreateScreenImage(UInt32 srid, NN<Media::SharedImage> img, Math::Coord2DDbl tl, Math::Coord2DDbl size, Text::CString srcAddr)
{
	NN<Math::Geometry::VectorImage> vimg;
	NEW_CLASSNN(vimg, Math::Geometry::VectorImage(srid, img, Math::Coord2DDbl(tl.x, 1 - tl.y - size.y), Math::Coord2DDbl(0, 0), size, true, srcAddr, 0, 0));
	return vimg;
}
