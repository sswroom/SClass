#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/ArrayListNative.hpp"
#include "Math/Geometry/CompoundCurve.h"
#include "Math/Geometry/CurvePolygon.h"
#include "Math/Geometry/Polygon.h"

Math::Geometry::CurvePolygon::CurvePolygon(UInt32 srid) : Math::Geometry::MultiGeometry<Math::Geometry::Vector2D>(srid)
{
}

Math::Geometry::CurvePolygon::~CurvePolygon()
{
}

void Math::Geometry::CurvePolygon::AddGeometry(NN<Vector2D> geometry)
{
	VectorType t = geometry->GetVectorType();
	if (t == VectorType::CircularString || t == VectorType::CompoundCurve || t == VectorType::LineString || t == VectorType::LinearRing)
	{
		this->geometries.Add(geometry);
	}
	else
	{
		printf("Error: Adding %s to CurvePolygon\r\n", Math::Geometry::Vector2D::VectorTypeGetName(t).v.Ptr());
		geometry.Delete();
	}
}

Math::Geometry::Vector2D::VectorType Math::Geometry::CurvePolygon::GetVectorType() const
{
	return Math::Geometry::Vector2D::VectorType::CurvePolygon;
}

NN<Math::Geometry::Vector2D> Math::Geometry::CurvePolygon::Clone() const
{
	NN<Math::Geometry::CurvePolygon> newObj;
	NEW_CLASSNN(newObj, Math::Geometry::CurvePolygon(this->srid));
	Data::ArrayIterator<NN<Math::Geometry::Vector2D>> it = this->geometries.Iterator();
	while (it.HasNext())
	{
		newObj->AddGeometry(it.Next()->Clone());
	}
	return newObj;
}

Optional<Math::Geometry::Vector2D> Math::Geometry::CurvePolygon::ToSimpleShape() const
{
	Data::ArrayIterator<NN<Math::Geometry::Vector2D>> it = this->Iterator();
	while (it.HasNext())
	{
		NN<Math::Geometry::Vector2D> vec = it.Next();
		if (vec->GetVectorType() == VectorType::CircularString &&
			(vec->GetPointCount() < 3 || (vec->GetPointCount() & 1) == 0))
			return nullptr;
	}
	return this->CurveToLine();
}

NN<Math::Geometry::Vector2D> Math::Geometry::CurvePolygon::CurveToLine() const
{
	NN<Math::Geometry::Polygon> pg;
	NEW_CLASSNN(pg, Math::Geometry::Polygon(this->srid));
	NN<Math::Geometry::LinearRing> lr;
	Data::ArrayListNative<UInt32> ptOfst;
	Data::ArrayListA<Math::Coord2DDbl> ptList;
	UIntOS nPoint;
	NN<Math::Geometry::Vector2D> vec;
	Data::ArrayIterator<NN<Math::Geometry::Vector2D>> it = this->Iterator();
	while (it.HasNext())
	{
		vec = it.Next();
		if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::CompoundCurve)
		{
			ptList.Clear();
			NN<Math::Geometry::CompoundCurve>::ConvertFrom(vec)->GetDrawPoints(ptList);
			if (ptList.GetCount() > 0 && ptList.GetItem(ptList.GetCount() - 1) != ptList.GetItem(0))
			{
				ptList.Add(ptList.GetItem(0));
			}
			NEW_CLASSNN(lr, LinearRing(this->srid, ptList.Arr(), ptList.GetCount(), nullptr, nullptr));
			pg->AddGeometry(lr);
		}
		else if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::LineString)
		{
			UnsafeArray<const Math::Coord2DDbl> ptArr = NN<Math::Geometry::LineString>::ConvertFrom(vec)->GetPointListRead(nPoint);
			NEW_CLASSNN(lr, LinearRing(this->srid, ptArr, nPoint, nullptr, nullptr));
			pg->AddGeometry(lr);
		}
		else if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::LinearRing)
		{
			pg->AddGeometry(NN<LinearRing>::ConvertFrom(vec->Clone()));
		}
		else if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::CircularString)
		{
			NN<Math::Geometry::Vector2D> simple;
			if (vec->ToSimpleShape().SetTo(simple))
			{
				UnsafeArray<const Math::Coord2DDbl> ptArr = NN<Math::Geometry::LineString>::ConvertFrom(simple)->GetPointListRead(nPoint);
				NEW_CLASSNN(lr, LinearRing(this->srid, ptArr, nPoint, nullptr, nullptr));
				pg->AddGeometry(lr);
				simple.Delete();
			}
		}
		else
		{
			printf("CurvePolygon: CurveToLine unexpected type: %s\r\n", Math::Geometry::Vector2D::VectorTypeGetName(vec->GetVectorType()).v.Ptr());
		}
	}
	return pg;
}

Bool Math::Geometry::CurvePolygon::InsideOrTouch(Math::Coord2DDbl coord) const
{
	NN<Vector2D> vec = this->CurveToLine();
	Bool inside = vec->InsideOrTouch(coord);
	vec.Delete();
	return inside;
}

Bool Math::Geometry::CurvePolygon::IsValid() const
{
	Data::ArrayIterator<NN<Vector2D>> it = this->Iterator();
	while (it.HasNext())
	{
		NN<Vector2D> ring = it.Next();
		if (!ring->IsValid())
			return false;
		VectorType type = ring->GetVectorType();
		if (type == VectorType::CompoundCurve)
		{
			NN<CompoundCurve> curve = NN<CompoundCurve>::ConvertFrom(ring);
			NN<LineString> first;
			NN<LineString> last;
			if (curve->GetCount() == 0 || !curve->GetItem(0).SetTo(first) ||
				!curve->GetItem(curve->GetCount() - 1).SetTo(last) ||
				first->GetPoint(0) != last->GetPoint(last->GetPointCount() - 1))
				return false;
			Bool hasArc = false;
			Data::ArrayIterator<NN<LineString>> parts = curve->Iterator();
			while (parts.HasNext())
			{
				if (parts.Next()->HasCurve())
					hasArc = true;
			}
			if (!hasArc)
			{
				Data::ArrayListA<Math::Coord2DDbl> points;
				curve->GetCoordinates(points);
				LinearRing linearRing(this->srid, points.Arr(), points.GetCount(), nullptr, nullptr);
				if (!linearRing.IsValid())
					return false;
			}
		}
		else if (type == VectorType::LineString || type == VectorType::CircularString)
		{
			NN<LineString> line = NN<LineString>::ConvertFrom(ring);
			UIntOS count;
			UnsafeArray<const Math::Coord2DDbl> points = line->GetPointListRead(count);
			if (count == 0 || points[0] != points[count - 1])
				return false;
			if (type == VectorType::LineString)
			{
				LinearRing linearRing(this->srid, points, count, nullptr, nullptr);
				if (!linearRing.IsValid())
					return false;
			}
		}
		else if (type != VectorType::LinearRing)
			return false;
	}
	return true;
}
