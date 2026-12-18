#include "Stdafx.h"
#include "Data/ArrayListDbl.h"
#include "Data/Sort/ArtificialQuickSort_C.h"
#include "Math/Math_C.h"
#include "Math/Geometry/LinearRing.h"

void Math::Geometry::LinearRing::CollectVertices(UnsafeArray<const Math::Coord2DDbl> points, UIntOS count, NN<Data::ArrayListNative<UIntOS>> indices)
{
	UIntOS i = 0;
	while (i < count)
	{
		if (indices->GetCount() == 0 || points[i] != points[indices->GetItem(indices->GetCount() - 1)])
			indices->Add(i);
		i++;
	}
	if (indices->GetCount() > 1 && points[indices->GetItem(0)] == points[indices->GetItem(indices->GetCount() - 1)])
		indices->RemoveAt(indices->GetCount() - 1);
}

Int32 Math::Geometry::LinearRing::Orientation(Math::Coord2DDbl a, Math::Coord2DDbl b, Math::Coord2DDbl c)
{
	long double abx = (long double)b.x - (long double)a.x;
	long double aby = (long double)b.y - (long double)a.y;
	long double acx = (long double)c.x - (long double)a.x;
	long double acy = (long double)c.y - (long double)a.y;
	long double cross = abx * acy - aby * acx;
	return (cross > 0) - (cross < 0);
}

Bool Math::Geometry::LinearRing::PointOnSegment(Math::Coord2DDbl a, Math::Coord2DDbl b, Math::Coord2DDbl p)
{
	return ((a.x <= p.x && p.x <= b.x) || (b.x <= p.x && p.x <= a.x)) &&
		((a.y <= p.y && p.y <= b.y) || (b.y <= p.y && p.y <= a.y));
}

Bool Math::Geometry::LinearRing::EdgesIntersect(Math::Coord2DDbl a, Math::Coord2DDbl b, Math::Coord2DDbl c, Math::Coord2DDbl d, Bool properOnly)
{
	if ((a.x < c.x && a.x < d.x && b.x < c.x && b.x < d.x) ||
		(a.x > c.x && a.x > d.x && b.x > c.x && b.x > d.x) ||
		(a.y < c.y && a.y < d.y && b.y < c.y && b.y < d.y) ||
		(a.y > c.y && a.y > d.y && b.y > c.y && b.y > d.y))
		return false;
	Int32 abC = Orientation(a, b, c);
	Int32 abD = Orientation(a, b, d);
	Int32 cdA = Orientation(c, d, a);
	Int32 cdB = Orientation(c, d, b);
	if (abC * abD < 0 && cdA * cdB < 0)
		return true;
	return !properOnly && ((abC == 0 && PointOnSegment(a, b, c)) ||
		(abD == 0 && PointOnSegment(a, b, d)) ||
		(cdA == 0 && PointOnSegment(c, d, a)) ||
		(cdB == 0 && PointOnSegment(c, d, b)));
}

Bool Math::Geometry::LinearRing::AdjacentOverlap(Math::Coord2DDbl shared, Math::Coord2DDbl a, Math::Coord2DDbl b)
{
	if (Orientation(shared, a, b) != 0)
		return false;
	long double ax = (long double)a.x - (long double)shared.x;
	long double ay = (long double)a.y - (long double)shared.y;
	long double bx = (long double)b.x - (long double)shared.x;
	long double by = (long double)b.y - (long double)shared.y;
	return ax * bx + ay * by > 0;
}

Bool Math::Geometry::LinearRing::EdgeTouchesOrCrosses(Math::Coord2DDbl lastPt, Math::Coord2DDbl thisPt, Math::Coord2DDbl coord, Int32 &leftCnt)
{
	if ((lastPt.y > coord.y) ^ (thisPt.y > coord.y))
	{
		Math::Coord2DDbl diff = lastPt - thisPt;
		Double tmpX = lastPt.x - diff.x * (lastPt.y - coord.y) / diff.y;
		if (tmpX == coord.x)
			return true;
		else if (tmpX < coord.x)
			leftCnt++;
	}
	else if (thisPt.y == coord.y)
	{
		if (thisPt.x == coord.x)
			return true;
		else if (lastPt.y == coord.y && ((thisPt.x >= coord.x && lastPt.x <= coord.x) || (lastPt.x >= coord.x && thisPt.x <= coord.x)))
			return true;
	}
	return false;
}

Bool Math::Geometry::LinearRing::InsideOrTouchEdges(UnsafeArray<const Math::Coord2DDbl> points, UIntOS pointCount, UnsafeArray<const UIntOS> edges, UIntOS edgeCount, Math::Coord2DDbl coord)
{
	Int32 leftCnt = 0;
	while (edgeCount-- > 0)
	{
		UIntOS index = edges[edgeCount];
		if (EdgeTouchesOrCrosses(points[(index + 1) % pointCount], points[index], coord, leftCnt))
			return true;
	}
	return (leftCnt & 1) != 0;
}

Math::Geometry::LinearRing::LinearRing(UInt32 srid, UIntOS nPoint, Bool hasZ, Bool hasM) : LineString(srid, nPoint, hasZ, hasM)
{
}

Math::Geometry::LinearRing::LinearRing(UInt32 srid, UnsafeArray<const Math::Coord2DDbl> pointArr, UIntOS nPoint, UnsafeArrayOpt<Double> zArr, UnsafeArrayOpt<Double> mArr) : LineString(srid, pointArr, nPoint, zArr, mArr)
{
}

Math::Geometry::LinearRing::~LinearRing()
{
}

Math::Geometry::Vector2D::VectorType Math::Geometry::LinearRing::GetVectorType() const
{
	return Math::Geometry::Vector2D::VectorType::LinearRing;
}

NN<Math::Geometry::Vector2D> Math::Geometry::LinearRing::Clone() const
{
	NN<Math::Geometry::LinearRing> lr;
	UnsafeArray<Double> thisArr;
	UnsafeArray<Double> lrArr;
	NEW_CLASSNN(lr, Math::Geometry::LinearRing(this->srid, this->nPoint, this->zArr.NotNull(), this->mArr.NotNull()));
	MemCopyNO(lr->pointArr.Ptr(), this->pointArr.Ptr(), sizeof(Math::Coord2DDbl) * this->nPoint);
	if (this->zArr.SetTo(thisArr) && lr->zArr.SetTo(lrArr))
	{
		MemCopyNO(lrArr.Ptr(), thisArr.Ptr(), sizeof(Double) * this->nPoint);
	}
	if (this->mArr.SetTo(thisArr) && lr->mArr.SetTo(lrArr))
	{
		MemCopyNO(lrArr.Ptr(), thisArr.Ptr(), sizeof(Double) * this->nPoint);
	}
	return lr;
}

Bool Math::Geometry::LinearRing::InsideOrTouch(Math::Coord2DDbl coord) const
{
	Int32 leftCnt = 0;
	UIntOS l = this->nPoint;
	Math::Coord2DDbl lastPt = this->pointArr[0];
	while (l-- > 0)
	{
		Math::Coord2DDbl thisPt = this->pointArr[l];
		if (EdgeTouchesOrCrosses(lastPt, thisPt, coord, leftCnt))
		{
			return true;
		}
		lastPt = thisPt;
	}
	return (leftCnt & 1) != 0;
}

Bool Math::Geometry::LinearRing::ContainsRing(NN<const LinearRing> ring) const
{
	UIntOS count;
	UnsafeArray<const Math::Coord2DDbl> points = ring->GetPointListRead(count);
	if (count < 2 || this->nPoint < 3)
		return false;
	Math::RectAreaDbl outerBounds = this->GetBounds();
	Math::RectAreaDbl innerBounds = ring->GetBounds();
	if (!outerBounds.InsideOrTouch(innerBounds.min) || !outerBounds.InsideOrTouch(innerBounds.max))
		return false;
	// Only these edges can cross the inner ring or its horizontal test rays.
	Data::ArrayListNative<UIntOS> edges;
	UIntOS j = 0;
	while (j < this->nPoint)
	{
		Math::Coord2DDbl a = this->pointArr[j];
		Math::Coord2DDbl b = this->pointArr[(j + 1) % this->nPoint];
		if (!((a.y < innerBounds.min.y && b.y < innerBounds.min.y) ||
			(a.y > innerBounds.max.y && b.y > innerBounds.max.y)))
			edges.Add(j);
		j++;
	}
	Bool hasInterior = false;
	Math::Coord2DDbl nearPt;
	UIntOS i = 0;
	while (i < count)
	{
		Math::Coord2DDbl pt = points[i];
		Math::Coord2DDbl next = points[(i + 1) % count];
		Math::Coord2DDbl midpoint = (pt + next) * 0.5;
		if (!InsideOrTouchEdges(this->pointArr, this->nPoint, edges.Arr(), edges.GetCount(), pt) ||
			!(midpoint.y >= innerBounds.min.y && midpoint.y <= innerBounds.max.y ?
				InsideOrTouchEdges(this->pointArr, this->nPoint, edges.Arr(), edges.GetCount(), midpoint) :
				this->InsideOrTouch(midpoint)))
			return false;
		if (!hasInterior && (this->CalBoundarySqrDistance(pt, nearPt) > 0 || this->CalBoundarySqrDistance(midpoint, nearPt) > 0))
			hasInterior = true;
		Math::Coord2DDbl edge = next - pt;
		j = 0;
		while (j < edges.GetCount())
		{
			UIntOS edgeIndex = edges.GetItem(j);
			Math::Coord2DDbl outerStart = this->pointArr[edgeIndex];
			Math::Coord2DDbl outerEnd = this->pointArr[(edgeIndex + 1) % this->nPoint];
			Math::Coord2DDbl outerEdge = outerEnd - outerStart;
			Math::Coord2DDbl startDiff = outerStart - pt;
			Math::Coord2DDbl endDiff = outerEnd - pt;
			Double side1 = edge.x * startDiff.y - edge.y * startDiff.x;
			Double side2 = edge.x * endDiff.y - edge.y * endDiff.x;
			if ((side1 > 0 && side2 < 0) || (side1 < 0 && side2 > 0))
			{
				startDiff = pt - outerStart;
				endDiff = next - outerStart;
				side1 = outerEdge.x * startDiff.y - outerEdge.y * startDiff.x;
				side2 = outerEdge.x * endDiff.y - outerEdge.y * endDiff.x;
				if ((side1 > 0 && side2 < 0) || (side1 < 0 && side2 > 0))
					return false;
			}
			j++;
		}
		i++;
	}
	return hasInterior;
}

Double Math::Geometry::LinearRing::CalArea() const
{
	Math::Coord2DDbl lastPt = this->pointArr[0];
	Double total = 0;
	UIntOS i = this->nPoint;
	while (i-- > 0)
	{
		total = total + (lastPt.x * this->pointArr[i].y - lastPt.y * this->pointArr[i].x);
		lastPt = this->pointArr[i];
	}
	if (total < 0)
		return total * -0.5;
	else
		return total * 0.5;
}

Bool Math::Geometry::LinearRing::HasArea() const
{
	return true;
}

Math::Coord2DDbl Math::Geometry::LinearRing::GetDisplayCenter() const
{
	Math::RectAreaDbl bounds = this->GetBounds();
	Math::Coord2DDbl pt = bounds.GetCenter();
	Data::ArrayListDbl xList;
	this->CalcHIntersacts(pt.y, xList);
	if (xList.GetCount() == 0)
	{
		return Math::Coord2DDbl(0, 0);
	}
	ArtificialQuickSort_SortDouble(xList.Arr().Ptr(), 0, (IntOS)xList.GetCount() - 1);
	Double x = LinearRing::GetIntersactsCenter(xList);
	return Math::Coord2DDbl(x, pt.y);
}

Bool Math::Geometry::LinearRing::FixError()
{
	if (this->pointArr[0] != this->pointArr[this->nPoint - 1])
	{
		UnsafeArray<Math::Coord2DDbl> newArr = MemAllocAArr(Math::Coord2DDbl, this->nPoint + 1);
		MemCopyNO(newArr.Ptr(), this->pointArr.Ptr(), sizeof(Math::Coord2DDbl) * this->nPoint);
		newArr[this->nPoint] = newArr[0];
		MemFreeAArr(this->pointArr);
		this->pointArr = newArr;
		UnsafeArray<Double> nnArr;
		UnsafeArray<Double> nnNewArr;
		if (this->zArr.SetTo(nnArr))
		{
			nnNewArr = MemAllocArr(Double, this->nPoint + 1);
			MemCopyNO(nnNewArr.Ptr(), nnArr.Ptr(), sizeof(Double) * this->nPoint);
			nnNewArr[this->nPoint] = nnNewArr[0];
			MemFreeArr(nnArr);
			this->zArr = nnNewArr;
		}
		if (this->mArr.SetTo(nnArr))
		{
			nnNewArr = MemAllocArr(Double, this->nPoint + 1);
			MemCopyNO(nnNewArr.Ptr(), nnArr.Ptr(), sizeof(Double) * this->nPoint);
			nnNewArr[this->nPoint] = nnNewArr[0];
			MemFreeArr(nnArr);
			this->mArr = nnNewArr;
		}
		this->nPoint++;
		return true;
	}
	return false;
}

Bool Math::Geometry::LinearRing::IsOpen() const
{
	return this->pointArr[0] != this->pointArr[this->nPoint - 1];
}

Bool Math::Geometry::LinearRing::IsClose() const
{
	return this->pointArr[0] == this->pointArr[this->nPoint - 1];
}

Bool Math::Geometry::LinearRing::HasSelfCross() const
{
	Data::ArrayListNative<UIntOS> indices;
	CollectVertices(this->pointArr, this->nPoint, indices);
	UIntOS count = indices.GetCount();
	UIntOS i = 0;
	while (i < count)
	{
		Math::Coord2DDbl a = this->pointArr[indices.GetItem(i)];
		Math::Coord2DDbl b = this->pointArr[indices.GetItem((i + 1) % count)];
		UIntOS j = i + 1;
		while (j < count)
		{
			if (j != i + 1 && !(i == 0 && j == count - 1) &&
				EdgesIntersect(a, b, this->pointArr[indices.GetItem(j)],
					this->pointArr[indices.GetItem((j + 1) % count)], true))
				return true;
			j++;
		}
		i++;
	}
	return false;
}

Bool Math::Geometry::LinearRing::IsValid() const
{
	if (this->nPoint < 4 || this->pointArr[0] != this->pointArr[this->nPoint - 1])
		return false;
	UIntOS i = 0;
	while (i < this->nPoint)
	{
		Math::Coord2DDbl pt = this->pointArr[i];
		if (Math::IsNAN(pt.x) || Math::IsInfinity(pt.x) || Math::IsNAN(pt.y) || Math::IsInfinity(pt.y))
			return false;
		i++;
	}
	Data::ArrayListNative<UIntOS> indices;
	CollectVertices(this->pointArr, this->nPoint, indices);
	UIntOS count = indices.GetCount();
	if (count < 3)
		return false;
	i = 0;
	while (i < count)
	{
		Math::Coord2DDbl a = this->pointArr[indices.GetItem(i)];
		Math::Coord2DDbl b = this->pointArr[indices.GetItem((i + 1) % count)];
		UIntOS j = i + 1;
		while (j < count)
		{
			Math::Coord2DDbl c = this->pointArr[indices.GetItem(j)];
			Math::Coord2DDbl d = this->pointArr[indices.GetItem((j + 1) % count)];
			if (j == i + 1)
			{
				if (AdjacentOverlap(b, a, d))
					return false;
			}
			else if (i == 0 && j == count - 1)
			{
				if (AdjacentOverlap(a, b, c))
					return false;
			}
			else if (EdgesIntersect(a, b, c, d, false))
				return false;
			j++;
		}
		i++;
	}
	return true;
}

Double Math::Geometry::LinearRing::GetIntersactsCenter(NN<Data::ArrayListNative<Double>> vals)
{
	if (vals->GetCount() == 0)
	{
		return 0;
	}
	UIntOS i = vals->GetCount();
	if ((i & 1) != 0)
	{
		return 0;
	}
	Double totalLength = 0;
	Double leng;
	while (i > 0)
	{
		i -= 2;
		totalLength += vals->GetItem(i + 1) - vals->GetItem(i);
	}
	totalLength = totalLength * 0.5;
	i = vals->GetCount();
	while (i > 0)
	{
		i -= 2;
		leng = vals->GetItem(i + 1) - vals->GetItem(i);
		if (totalLength <= leng)
			return vals->GetItem(i + 1) - totalLength;
		totalLength -= leng;
	}
	return vals->GetItem(0);
}

NN<Math::Geometry::LinearRing> Math::Geometry::LinearRing::CreateFromCircle(UInt32 srid, Math::Coord2DDbl center, Double radiusX, Double radiusY, UIntOS nPoints)
{
	NN<Math::Geometry::LinearRing> lr;
	NEW_CLASSNN(lr, Math::Geometry::LinearRing(srid, nPoints + 1, false, false));
	Double ratio = 2 * Math::PI / UIntOS2Double(nPoints);
	UIntOS i;
	UIntOS j;
	Double angle;
	UnsafeArray<Math::Coord2DDbl> pointList = lr->GetPointList(j);
	i = 0;
	while (i < j)
	{
		angle = UIntOS2Double(i) * ratio;
		pointList[i] = center + Math::Coord2DDbl(radiusX * Math_Cos(angle), radiusY * Math_Sin(angle));
		i++;
	}
	return lr;
}
