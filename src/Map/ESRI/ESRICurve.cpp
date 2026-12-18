#include "Stdafx.h"
#include "Map/ESRI/ESRICurve.h"
#include "Math/GeometryTool.h"
#include "Math/Math_C.h"
#include "Math/Geometry/CircularString.h"
#include "Math/Geometry/CompoundCurve.h"
#include "Math/Geometry/CurvePolygon.h"
#include "Math/Geometry/MultiCurve.h"
#include "Math/Geometry/MultiPolygon.h"
#include "Math/Geometry/MultiSurface.h"
#include "Math/Geometry/Polygon.h"
#include "Math/Geometry/Polyline.h"

static void ESRICurve_GetRingPoints(NN<Math::Geometry::CompoundCurve> curve, NN<Data::ArrayListA<Math::Coord2DDbl>> points)
{
	Data::ArrayIterator<NN<Math::Geometry::LineString>> it = curve->Iterator();
	while (it.HasNext())
	{
		NN<Math::Geometry::LineString> line = it.Next();
		UIntOS count;
		UnsafeArray<const Math::Coord2DDbl> p = line->GetPointListRead(count);
		if (points->GetCount() > 0)
			points->RemoveAt(points->GetCount() - 1);
		if (line->GetVectorType() == Math::Geometry::Vector2D::VectorType::CircularString && count == 3 && p[0] != p[1] && p[1] != p[2])
		{
			Math::Coord2DDbl a = p[1] - p[0];
			Math::Coord2DDbl b = p[2] - p[0];
			Double cross = a.x * b.y - a.y * b.x;
			if (cross < 0) cross = -cross;
			Double minDist = 1;
			if (cross > 0)
			{
				Double radius = p[0].CalcLengTo(p[1]) * p[1].CalcLengTo(p[2]) * p[2].CalcLengTo(p[0]) / (2 * cross);
				// Bound the number of samples regardless of coordinate units.
				minDist = radius * 0.05;
			}
			Math::GeometryTool::ArcToLine(p[0], p[1], p[2], minDist, points);
		}
		else
		{
			points->AddRange(p, count);
		}
	}
}

NN<Math::Geometry::Vector2D> Map::ESRI::ESRICurve::CreatePart(UIntOS start, UIntOS end, Bool ring) const
{
	Data::ArrayListA<Math::Coord2DDbl> points;
	Data::ArrayListNative<Double> zs;
	Data::ArrayListNative<Double> ms;
	Bool hasZ = this->zList.GetCount() == this->ptList.GetCount();
	Bool hasM = this->mList.GetCount() == this->ptList.GetCount();
	NN<Math::Geometry::CompoundCurve> cc;
	NEW_CLASSNN(cc, Math::Geometry::CompoundCurve(this->srid));
	points.Add(this->ptList.GetItem(start));
	if (hasZ) zs.Add(this->zList.GetItem(start));
	if (hasM) ms.Add(this->mList.GetItem(start));

	UIntOS curveIndex = 0;
	while (curveIndex < this->curveList.GetCount() && this->curveList.GetItemNoCheck(curveIndex)->startIndex < start)
	{
		curveIndex++;
	}
	UIntOS i = start;
	while (i + 1 < end)
	{
		NN<CurveInfo> curve;
		if (curveIndex < this->curveList.GetCount() && (curve = this->curveList.GetItemNoCheck(curveIndex))->startIndex == i)
		{
			curveIndex++;
			if (curve->type == 1 &&
				(NN<ArcInfo>::ConvertFrom(curve)->bits & 0x20) == 0 &&
				((NN<ArcInfo>::ConvertFrom(curve)->bits & 0x80) != 0 ||
					(NN<ArcInfo>::ConvertFrom(curve)->bits & 0x41) == 0))
			{
				NN<Math::Geometry::LineString> ls;
				if (points.GetCount() > 1)
				{
					UnsafeArrayOpt<Double> zArr = hasZ ? UnsafeArrayOpt<Double>(zs.Arr()) : nullptr;
					UnsafeArrayOpt<Double> mArr = hasM ? UnsafeArrayOpt<Double>(ms.Arr()) : nullptr;
					NEW_CLASSNN(ls, Math::Geometry::LineString(this->srid, points.Arr(), points.GetCount(), zArr, mArr));
					cc->AddGeometry(ls);
				}
				Math::Coord2DDbl arcPts[3];
				Double arcZ[3];
				Double arcM[3];
				arcPts[0] = this->ptList.GetItem(i);
				arcPts[1] = NN<ArcInfo>::ConvertFrom(curve)->center;
				arcPts[2] = this->ptList.GetItem(i + 1);
				// FileGDB stores ordinates only for endpoints; interpolate the intermediate point.
				if (hasZ)
				{
					arcZ[0] = this->zList.GetItem(i);
					arcZ[2] = this->zList.GetItem(i + 1);
					arcZ[1] = (arcZ[0] + arcZ[2]) * 0.5;
				}
				if (hasM)
				{
					arcM[0] = this->mList.GetItem(i);
					arcM[2] = this->mList.GetItem(i + 1);
					arcM[1] = (arcM[0] + arcM[2]) * 0.5;
				}
				NEW_CLASSNN(ls, Math::Geometry::CircularString(this->srid, arcPts, 3, hasZ ? UnsafeArrayOpt<Double>(arcZ) : nullptr, hasM ? UnsafeArrayOpt<Double>(arcM) : nullptr));
				cc->AddGeometry(ls);
				points.Clear();
				zs.Clear();
				ms.Clear();
			}
			else if (curve->type == 5)
			{
				NN<BezierCurveInfo> bezier = NN<BezierCurveInfo>::ConvertFrom(curve);
				Data::ArrayListA<Math::Coord2DDbl> bezierPts;
				Math::GeometryTool::BezierCurveToLine(this->ptList.GetItem(i), bezier->point1, bezier->point2, this->ptList.GetItem(i + 1), ring ? 100 : 10, bezierPts);
				UIntOS j = 1;
				while (j + 1 < bezierPts.GetCount())
				{
					Double t = (Double)j / (Double)(bezierPts.GetCount() - 1);
					points.Add(bezierPts.GetItem(j));
					if (hasZ) zs.Add(this->zList.GetItem(i) * (1 - t) + this->zList.GetItem(i + 1) * t);
					if (hasM) ms.Add(this->mList.GetItem(i) * (1 - t) + this->mList.GetItem(i + 1) * t);
					j++;
				}
			}
			else if (curve->type == 4)
			{
				NN<EllipticArcInfo> ellipse = NN<EllipticArcInfo>::ConvertFrom(curve);
				if ((ellipse->bits & 0x40) != 0)
				{
					// A degenerate ellipse explicitly marked as a line needs no samples.
				}
				else if ((ellipse->bits & 0x681) != 0 || !(ellipse->semiMajor > 0) || !(ellipse->minorMajorRatio > 0) ||
					Math::IsInfinity(ellipse->semiMajor) || Math::IsInfinity(ellipse->minorMajorRatio) ||
					Math::IsNAN(ellipse->rotation) || Math::IsInfinity(ellipse->rotation) ||
					Math::IsNAN(ellipse->center.x) || Math::IsInfinity(ellipse->center.x) ||
					Math::IsNAN(ellipse->center.y) || Math::IsInfinity(ellipse->center.y))
				{
					printf("ESRICurve: Unsupported or invalid elliptic arc (bits: 0x%x)\r\n", ellipse->bits);
				}
				else
				{
					Double minor = ellipse->semiMajor * ellipse->minorMajorRatio;
					Double c = Math_Cos(ellipse->rotation);
					Double s = Math_Sin(ellipse->rotation);
					Math::Coord2DDbl from = this->ptList.GetItem(i) - ellipse->center;
					Math::Coord2DDbl to = this->ptList.GetItem(i + 1) - ellipse->center;
					Double fromX = (from.x * c + from.y * s) / ellipse->semiMajor;
					Double fromY = (from.y * c - from.x * s) / minor;
					Double toX = (to.x * c + to.y * s) / ellipse->semiMajor;
					Double toY = (to.y * c - to.x * s) / minor;
					if (!(minor > 0) || Math::IsInfinity(minor) ||
						Math::IsNAN(fromX) || Math::IsInfinity(fromX) || Math::IsNAN(fromY) || Math::IsInfinity(fromY) ||
						Math::IsNAN(toX) || Math::IsInfinity(toX) || Math::IsNAN(toY) || Math::IsInfinity(toY) ||
						(fromX == 0 && fromY == 0) || (toX == 0 && toY == 0))
					{
						printf("ESRICurve: Invalid elliptic arc coordinates\r\n");
					}
					else
					{
						Double angle = Math_ArcTan2(fromY, fromX);
						Double sweep = Math_ArcTan2(toY, toX) - angle;
						Bool ccw = (ellipse->bits & 0x800) != 0;
						if (ellipse->bits & 0x2000)
							sweep = ccw ? 2 * Math::PI : -2 * Math::PI;
						else if (ccw && sweep < 0)
							sweep += 2 * Math::PI;
						else if (!ccw && sweep > 0)
							sweep -= 2 * Math::PI;
						if (sweep == 0)
						{
							printf("ESRICurve: Elliptic arc has zero sweep\r\n");
						}
						else
						{
							// Polygon areas need finer chords than line geometries.
							UIntOS steps = (UIntOS)Math_Ceil(ring ? Math_Abs(sweep) / 0.001 : Math_Abs(sweep) * 36 / Math::PI);
							if (steps < 2) steps = 2;
							UIntOS j = 1;
							while (j < steps)
							{
								Double t = (Double)j / (Double)steps;
								Double a = angle + sweep * t;
								Double x = ellipse->semiMajor * Math_Cos(a);
								Double y = minor * Math_Sin(a);
								points.Add(Math::Coord2DDbl(ellipse->center.x + x * c - y * s, ellipse->center.y + x * s + y * c));
								if (hasZ) zs.Add(this->zList.GetItem(i) * (1 - t) + this->zList.GetItem(i + 1) * t);
								if (hasM) ms.Add(this->mList.GetItem(i) * (1 - t) + this->mList.GetItem(i + 1) * t);
								j++;
							}
						}
					}
				}
			}
		}
		points.Add(this->ptList.GetItem(i + 1));
		if (hasZ) zs.Add(this->zList.GetItem(i + 1));
		if (hasM) ms.Add(this->mList.GetItem(i + 1));
		i++;
	}
	UnsafeArrayOpt<Double> zArr = hasZ ? UnsafeArrayOpt<Double>(zs.Arr()) : nullptr;
	UnsafeArrayOpt<Double> mArr = hasM ? UnsafeArrayOpt<Double>(ms.Arr()) : nullptr;
	NN<Math::Geometry::LineString> ls;
	if (cc->GetCount() == 0)
	{
		cc.Delete();
		if (ring)
		{
			NEW_CLASSNN(ls, Math::Geometry::LinearRing(this->srid, points.Arr(), points.GetCount(), zArr, mArr));
		}
		else
		{
			NEW_CLASSNN(ls, Math::Geometry::LineString(this->srid, points.Arr(), points.GetCount(), zArr, mArr));
		}
		return ls;
	}
	if (points.GetCount() > 1)
	{
		NEW_CLASSNN(ls, Math::Geometry::LineString(this->srid, points.Arr(), points.GetCount(), zArr, mArr));
		cc->AddGeometry(ls);
	}
	return cc;
}

Map::ESRI::ESRICurve::ESRICurve(UInt32 srid, UnsafeArray<UInt32> ptOfstList, UIntOS nParts, UnsafeArray<Math::Coord2DDbl> ptArr, UIntOS nPoint, UnsafeArrayOpt<Double> zArr, UnsafeArrayOpt<Double> mArr)
{
	this->srid = srid;
	this->ptList.AddAll(Data::DataArray<Math::Coord2DDbl>(ptArr, nPoint));
	this->partList.AddAll(Data::DataArray<UInt32>(ptOfstList, nParts));
	UnsafeArray<Double> nnArr;
	if (zArr.SetTo(nnArr))
		this->zList.AddAll(Data::DataArray<Double>(nnArr, nPoint));
	if (mArr.SetTo(nnArr))
		this->mList.AddAll(Data::DataArray<Double>(nnArr, nPoint));
}

Map::ESRI::ESRICurve::~ESRICurve()
{
	UIntOS i = this->curveList.GetCount();
	while (i-- > 0)
		MemFreeANN(this->curveList.GetItemNoCheck(i));
}

void Map::ESRI::ESRICurve::AddArc(UIntOS index, Math::Coord2DDbl center, UInt32 bits)
{
	if (index >= ptList.GetCount())
	{
		printf("ESRICurve: Arc index out of range: %d\r\n", (UInt32)index);
		return;
	}
	NN<ArcInfo> arc = MemAllocANN(ArcInfo);
	arc->type = 1;
	arc->startIndex = index;
	arc->center = center;
	arc->bits = bits;
	this->curveList.Add(arc);
}

void Map::ESRI::ESRICurve::AddBezier3Curve(UIntOS index, Math::Coord2DDbl point1, Math::Coord2DDbl point2)
{
	if (index >= ptList.GetCount())
	{
		printf("ESRICurve: Bezier3Curve index out of range: %d\r\n", (UInt32)index);
		return;
	}
	NN<BezierCurveInfo> curve = MemAllocANN(BezierCurveInfo);
	curve->type = 5;
	curve->startIndex = index;
	curve->point1 = point1;
	curve->point2 = point2;
	this->curveList.Add(curve);
}

void Map::ESRI::ESRICurve::AddEllipticArc(UIntOS index, Math::Coord2DDbl center, Double rotation, Double semiMajor, Double minorMajorRatio, UInt32 bits)
{
	if (index >= ptList.GetCount())
	{
		printf("ESRICurve: EllipticArc index out of range: %d\r\n", (UInt32)index);
		return;
	}
	NN<EllipticArcInfo> curve = MemAllocANN(EllipticArcInfo);
	curve->type = 4;
	curve->startIndex = index;
	curve->center = center;
	curve->rotation = rotation;
	curve->semiMajor = semiMajor;
	curve->minorMajorRatio = minorMajorRatio;
	curve->bits = bits;
	this->curveList.Add(curve);
}

NN<Math::Geometry::Vector2D> Map::ESRI::ESRICurve::CreatePolygon() const
{
	if (this->curveList.GetCount() > 0)
	{
		NN<Math::Geometry::MultiSurface> surface;
		NEW_CLASSNN(surface, Math::Geometry::MultiSurface(this->srid));
		Data::ArrayListNN<Math::Geometry::Vector2D> rings;
		Data::ArrayListNN<Math::Geometry::LinearRing> linearRings;
		Data::ArrayListNative<Double> areas;
		Data::ArrayListNative<IntOS> parents;
		Data::ArrayListNative<IntOS> surfaceIndices;
		UIntOS i = 0;
		while (i < this->partList.GetCount())
		{
			UIntOS start = this->partList.GetItem(i);
			UIntOS end = i + 1 < this->partList.GetCount() ? this->partList.GetItem(i + 1) : this->ptList.GetCount();
			NN<Math::Geometry::Vector2D> ring = this->CreatePart(start, end, true);
			rings.Add(ring);
			NN<Math::Geometry::LinearRing> linearRing;
			if (ring->GetVectorType() == Math::Geometry::Vector2D::VectorType::CompoundCurve)
			{
				Data::ArrayListA<Math::Coord2DDbl> points;
				ESRICurve_GetRingPoints(NN<Math::Geometry::CompoundCurve>::ConvertFrom(ring), points);
				NEW_CLASSNN(linearRing, Math::Geometry::LinearRing(this->srid, points.Arr(), points.GetCount(), nullptr, nullptr));
			}
			else
			{
				linearRing = NN<Math::Geometry::LinearRing>::ConvertFrom(ring->Clone());
			}
			linearRings.Add(linearRing);
			areas.Add(linearRing->CalArea());
			parents.Add(-1);
			surfaceIndices.Add(-1);
			i++;
		}
		i = 0;
		while (i < rings.GetCount())
		{
			NN<Math::Geometry::LinearRing> ring = linearRings.GetItemNoCheck(i);
			Double area = areas.GetItem(i);
			Double parentArea = 0;
			IntOS parent = -1;
			UIntOS j = 0;
			while (j < rings.GetCount())
			{
				NN<Math::Geometry::LinearRing> candidate = linearRings.GetItemNoCheck(j);
				Double candidateArea = areas.GetItem(j);
				if (candidateArea > area && (parent < 0 || candidateArea < parentArea) && candidate->ContainsRing(ring))
				{
					parent = (IntOS)j;
					parentArea = candidateArea;
				}
				j++;
			}
			parents.SetItem(i, parent);
			i++;
		}
		i = 0;
		while (i < rings.GetCount())
		{
			UIntOS depth = 0;
			IntOS parent = parents.GetItem(i);
			while (parent >= 0)
			{
				depth++;
				parent = parents.GetItem((UIntOS)parent);
			}
			if ((depth & 1) == 0)
			{
				NN<Math::Geometry::CurvePolygon> polygon;
				NEW_CLASSNN(polygon, Math::Geometry::CurvePolygon(this->srid));
				polygon->AddGeometry(rings.GetItemNoCheck(i));
				surfaceIndices.SetItem(i, (IntOS)surface->GetCount());
				surface->AddGeometry(polygon);
			}
			i++;
		}
		i = 0;
		while (i < rings.GetCount())
		{
			if (surfaceIndices.GetItem(i) < 0)
			{
				IntOS parent = parents.GetItem(i);
				NN<Math::Geometry::Vector2D> polygon;
				if (parent >= 0 && surface->GetItem((UIntOS)surfaceIndices.GetItem((UIntOS)parent)).SetTo(polygon))
					NN<Math::Geometry::CurvePolygon>::ConvertFrom(polygon)->AddGeometry(rings.GetItemNoCheck(i));
			}
			linearRings.GetItemNoCheck(i).Delete();
			i++;
		}
		return surface;
	}
	UnsafeArrayOpt<Double> zArr = nullptr;
	UnsafeArrayOpt<Double> mArr = nullptr;
	if (this->ptList.GetCount() == this->zList.GetCount()) zArr = this->zList.Arr();
	if (this->ptList.GetCount() == this->mList.GetCount()) mArr = this->mList.Arr();
	NN<Math::Geometry::Polygon> pg;
	NN<Math::Geometry::MultiPolygon> mpg;
	NEW_CLASSNN(pg, Math::Geometry::Polygon(this->srid));
	pg->AddFromPtOfst(this->partList.Arr(), this->partList.GetCount(), this->ptList.Arr(), this->ptList.GetCount(), zArr, mArr);
	mpg = pg->CreateMultiPolygon();
	pg.Delete();
	return mpg;
}

NN<Math::Geometry::Vector2D> Map::ESRI::ESRICurve::CreatePolyline() const
{
	if (this->curveList.GetCount() > 0)
	{
		NN<Math::Geometry::MultiCurve> mc;
		NEW_CLASSNN(mc, Math::Geometry::MultiCurve(this->srid));
		UIntOS i = 0;
		while (i < this->partList.GetCount())
		{
			UIntOS start = this->partList.GetItem(i);
			UIntOS end = i + 1 < this->partList.GetCount() ? this->partList.GetItem(i + 1) : this->ptList.GetCount();
			mc->AddGeometry(this->CreatePart(start, end, false));
			i++;
		}
		return mc;
	}
	UnsafeArrayOpt<Double> zArr = nullptr;
	UnsafeArrayOpt<Double> mArr = nullptr;
	if (this->ptList.GetCount() == this->zList.GetCount()) zArr = this->zList.Arr();
	if (this->ptList.GetCount() == this->mList.GetCount()) mArr = this->mList.Arr();
	NN<Math::Geometry::Polyline> pl;
	NEW_CLASSNN(pl, Math::Geometry::Polyline(this->srid));
	pl->AddFromPtOfst(this->partList.Arr(), this->partList.GetCount(), this->ptList.Arr(), this->ptList.GetCount(), zArr, mArr);
	return pl;
}
