#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Core/Core.h"
#include "IO/StmData/MemoryDataRef.h"
#include "Map/ESRI/ESRICurve.h"
#include "Map/ESRI/FileGDBReader.h"
#include "Math/Math_C.h"
#include "Math/Geometry/CompoundCurve.h"
#include "Math/Geometry/CurvePolygon.h"
#include "Math/Geometry/MultiCurve.h"
#include "Math/Geometry/MultiSurface.h"

static void AddUInt(NN<Data::ArrayListNative<UInt8>> data, UInt64 value)
{
	while (value >= 128)
	{
		data->Add((UInt8)(value | 0x80));
		value >>= 7;
	}
	data->Add((UInt8)value);
}

static void AddInt(NN<Data::ArrayListNative<UInt8>> data, Int32 value)
{
	UInt32 magnitude = (UInt32)(value < 0 ? -value : value);
	UInt8 first = (UInt8)(magnitude & 63);
	if (value < 0) first |= 0x40;
	magnitude >>= 6;
	if (magnitude) first |= 0x80;
	data->Add(first);
	while (magnitude >= 128)
	{
		data->Add((UInt8)(magnitude | 0x80));
		magnitude >>= 7;
	}
	if (first & 0x80) data->Add((UInt8)magnitude);
}

static Bool CheckSurface(NN<Math::Geometry::Vector2D> vec, Bool hasM)
{
	if (vec->GetVectorType() != Math::Geometry::Vector2D::VectorType::MultiSurface || !vec->HasZ() || vec->HasM() != hasM)
		return false;
	NN<Math::Geometry::MultiSurface> surface = NN<Math::Geometry::MultiSurface>::ConvertFrom(vec);
	if (surface->GetCount() != 2) return false;
	NN<Math::Geometry::Vector2D> polygon;
	NN<Math::Geometry::Vector2D> ring;
	if (!surface->GetItem(0).SetTo(polygon) || !NN<Math::Geometry::CurvePolygon>::ConvertFrom(polygon)->GetItem(0).SetTo(ring))
		return false;
	if (ring->GetVectorType() != Math::Geometry::Vector2D::VectorType::CompoundCurve) return false;
	NN<Math::Geometry::CompoundCurve> cc = NN<Math::Geometry::CompoundCurve>::ConvertFrom(ring);
	if (cc->GetCount() != 2) return false;
	NN<Math::Geometry::LineString> line;
	if (!cc->GetItem(0).SetTo(line) || line->GetPointCount() != 4 || !line->HasZ() || line->HasM() != hasM) return false;
	if (!cc->GetItem(1).SetTo(line) || line->GetVectorType() != Math::Geometry::Vector2D::VectorType::CircularString) return false;
	UIntOS count;
	UnsafeArray<Double> z;
	UnsafeArray<Double> m;
	if (!line->GetZList(count).SetTo(z)) return false;
	if (count != 3 || z[0] != 4 || z[1] != 4.5 || z[2] != 5) return false;
	if (hasM && (!line->GetMList(count).SetTo(m) || m[0] != 14 || m[1] != 14.5 || m[2] != 15)) return false;
	if (!surface->GetItem(1).SetTo(polygon) || !NN<Math::Geometry::CurvePolygon>::ConvertFrom(polygon)->GetItem(0).SetTo(ring))
		return false;
	if (ring->GetVectorType() != Math::Geometry::Vector2D::VectorType::CompoundCurve) return false;
	cc = NN<Math::Geometry::CompoundCurve>::ConvertFrom(ring);
	if (cc->GetCount() != 2 || !cc->GetItem(0).SetTo(line) || line->GetVectorType() != Math::Geometry::Vector2D::VectorType::CircularString) return false;
	return cc->GetItem(1).SetTo(line) && line->GetPointCount() == 4 && line->GetPoint(0) == Math::Coord2DDbl(20, 10);
}

static Bool TestReader(Bool hasM)
{
	Int32 x[] = {0, 0, 10, 10, 0, 20, 20, 30, 30, 20};
	Int32 y[] = {0, 10, 10, 0, 0, 0, 10, 10, 0, 0};
	Data::ArrayListNative<UInt8> geometry;
	AddUInt(geometry, hasM ? 0xe0000033 : 0xa0000033);
	AddUInt(geometry, 10);
	AddUInt(geometry, 2);
	AddUInt(geometry, 2);
	AddUInt(geometry, 0);
	AddUInt(geometry, 0);
	AddUInt(geometry, 30);
	AddUInt(geometry, 10);
	AddUInt(geometry, 5);
	Int32 lastX = 0;
	Int32 lastY = 0;
	UIntOS i = 0;
	while (i < 10)
	{
		AddInt(geometry, x[i] - lastX);
		AddInt(geometry, y[i] - lastY);
		lastX = x[i];
		lastY = y[i];
		i++;
	}
	i = 0;
	while (i++ < 10) AddInt(geometry, 1);
	if (hasM)
	{
		AddInt(geometry, 11);
		i = 1;
		while (i++ < 10) AddInt(geometry, 1);
	}
	UInt8 arc[21];
	arc[0] = 1;
	WriteLDouble(&arc[1], 5);
	WriteLDouble(&arc[9], -1);
	WriteLUInt32(&arc[17], 0);
	AddUInt(geometry, 3);
	geometry.AddRange(arc, 21);
	WriteLDouble(&arc[1], 19);
	WriteLDouble(&arc[9], 5);
	AddUInt(geometry, 5);
	geometry.AddRange(arc, 21);

	Data::ArrayListNative<UInt8> row;
	UInt8 size[4];
	WriteLUInt32(size, (UInt32)(geometry.GetCount() + 1));
	row.AddRange(size, 4);
	AddUInt(row, geometry.GetCount());
	row.AddRange(geometry.Arr(), geometry.GetCount());
	IO::StmData::MemoryDataRef data(row.Arr(), row.GetCount());
	NN<Map::ESRI::FileGDBTableInfo> table = MemAllocNN(Map::ESRI::FileGDBTableInfo);
	table.ZeroContent();
	NEW_CLASSNN(table->fields, Data::ArrayListNN<Map::ESRI::FileGDBFieldInfo>());
	NN<Map::ESRI::FileGDBFieldInfo> field = MemAllocNN(Map::ESRI::FileGDBFieldInfo);
	field.ZeroContent();
	field->name = Text::String::New(UTF8STRC("shape"));
	field->fieldType = 7;
	table->fields->Add(field);
	table->geometryFlags = hasM ? 0xc0 : 0x80;
	table->xyScale = 1;
	table->zScale = 1;
	table->mScale = 1;
	Bool ok = false;
	{
		Map::ESRI::FileGDBReader reader(data, 0, table, nullptr, 0, 0, nullptr, 1024, 0);
		NN<Math::Geometry::Vector2D> vec;
		if (reader.ReadNext() && reader.GetVector(0).SetTo(vec))
		{
			ok = CheckSurface(vec, hasM);
			vec.Delete();
		}
	}
	Map::ESRI::FileGDBUtil::FreeTableInfo(table);
	return ok;
}

static Bool TestParts()
{
	UInt32 parts[] = {0, 5, 10};
	Math::Coord2DDbl pts[] = {
		Math::Coord2DDbl(0, 0), Math::Coord2DDbl(0, 10), Math::Coord2DDbl(10, 10), Math::Coord2DDbl(10, 0), Math::Coord2DDbl(0, 0),
		Math::Coord2DDbl(2, 2), Math::Coord2DDbl(2, 4), Math::Coord2DDbl(4, 4), Math::Coord2DDbl(4, 2), Math::Coord2DDbl(2, 2),
		Math::Coord2DDbl(20, 0), Math::Coord2DDbl(20, 10), Math::Coord2DDbl(30, 10), Math::Coord2DDbl(30, 0), Math::Coord2DDbl(20, 0)
	};
	Double z[] = {1,2,3,4,5,6,7,8,9,10,11,12,13,14,15};
	Double m[] = {11,12,13,14,15,16,17,18,19,20,21,22,23,24,25};
	Map::ESRI::ESRICurve curve(0, parts, 3, pts, 15, z, m);
	curve.AddBezier3Curve(0, Math::Coord2DDbl(-1, 3), Math::Coord2DDbl(-1, 7));
	curve.AddArc(3, Math::Coord2DDbl(5, -1), 0);
	curve.AddArc(10, Math::Coord2DDbl(19, 5), 0);
	NN<Math::Geometry::Vector2D> vec = curve.CreatePolygon();
	Bool ok = false;
	if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiSurface && vec->HasZ() && vec->HasM())
	{
		NN<Math::Geometry::MultiSurface> surface = NN<Math::Geometry::MultiSurface>::ConvertFrom(vec);
		NN<Math::Geometry::Vector2D> polygon;
		NN<Math::Geometry::Vector2D> ring;
		if (surface->GetCount() == 2 && surface->GetItem(0).SetTo(polygon) && NN<Math::Geometry::CurvePolygon>::ConvertFrom(polygon)->GetCount() == 2 && NN<Math::Geometry::CurvePolygon>::ConvertFrom(polygon)->GetItem(0).SetTo(ring) && ring->GetVectorType() == Math::Geometry::Vector2D::VectorType::CompoundCurve)
		{
			NN<Math::Geometry::LineString> line;
			NN<Math::Geometry::CompoundCurve> cc = NN<Math::Geometry::CompoundCurve>::ConvertFrom(ring);
			UIntOS count;
			UnsafeArray<Double> zs;
			if (cc->GetItem(0).SetTo(line) && line->GetPointCount() == 12 && line->GetZList(count).SetTo(zs) && zs[0] == 1 && zs[9] == 2 && zs[11] == 4)
				ok = true;
		}
	}
	vec.Delete();
	if (!ok) return false;
	vec = curve.CreatePolyline();
	ok = vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiCurve && NN<Math::Geometry::MultiCurve>::ConvertFrom(vec)->GetCount() == 3 && vec->HasZ() && vec->HasM();
	vec.Delete();
	if (!ok) return false;
	Map::ESRI::ESRICurve twoDimensional(0, parts, 3, pts, 15, nullptr, nullptr);
	twoDimensional.AddArc(3, Math::Coord2DDbl(5, -1), 0);
	vec = twoDimensional.CreatePolyline();
	if (vec->GetVectorType() != Math::Geometry::Vector2D::VectorType::MultiCurve || vec->HasZ() || vec->HasM())
	{
		vec.Delete();
		return false;
	}
	NN<Math::Geometry::MultiCurve> multiCurve = NN<Math::Geometry::MultiCurve>::ConvertFrom(vec);
	NN<Math::Geometry::Vector2D> part;
	ok = multiCurve->GetCount() == 3 && multiCurve->GetItem(0).SetTo(part) && part->GetVectorType() == Math::Geometry::Vector2D::VectorType::CompoundCurve && multiCurve->GetItem(1).SetTo(part) && part->GetVectorType() == Math::Geometry::Vector2D::VectorType::LineString;
	vec.Delete();
	if (!ok) return false;
	Map::ESRI::ESRICurve straight(0, parts, 3, pts, 15, z, m);
	vec = straight.CreatePolygon();
	ok = vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiPolygon && vec->HasZ() && vec->HasM();
	vec.Delete();
	if (!ok) return false;
	vec = straight.CreatePolyline();
	ok = vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::Polyline && vec->HasZ() && vec->HasM();
	vec.Delete();
	return ok;
}

static Bool TestEllipse(UInt32 bits, Bool full, Bool major, Bool hasZ, Bool hasM)
{
	UInt32 parts[] = {0};
	Math::Coord2DDbl pts[] = {Math::Coord2DDbl(10, 24), full ? Math::Coord2DDbl(10, 24) : Math::Coord2DDbl(8, 20)};
	Double z[] = {2, 12};
	Double m[] = {20, 40};
	Map::ESRI::ESRICurve curve(0, parts, 1, pts, 2, hasZ ? UnsafeArrayOpt<Double>(z) : nullptr, hasM ? UnsafeArrayOpt<Double>(m) : nullptr);
	curve.AddEllipticArc(0, Math::Coord2DDbl(10, 20), Math::PI * 0.5, 4, 0.5, bits);
	NN<Math::Geometry::Vector2D> vec = curve.CreatePolyline();
	Bool ok = false;
	NN<Math::Geometry::Vector2D> part;
	if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiCurve &&
		NN<Math::Geometry::MultiCurve>::ConvertFrom(vec)->GetItem(0).SetTo(part) &&
		part->GetVectorType() == Math::Geometry::Vector2D::VectorType::LineString)
	{
		NN<Math::Geometry::LineString> line = NN<Math::Geometry::LineString>::ConvertFrom(part);
		UIntOS count;
		UnsafeArray<const Math::Coord2DDbl> p = line->GetPointListRead(count);
		UnsafeArray<Double> zs(z);
		UnsafeArray<Double> ms(m);
		ok = count > (major ? 40 : 10) && p[0] == pts[0] && p[count - 1] == pts[1] &&
			line->HasZ() == hasZ && line->HasM() == hasM;
		if (hasZ && !line->GetZList(count).SetTo(zs)) ok = false;
		if (hasM && !line->GetMList(count).SetTo(ms)) ok = false;
		UIntOS i = 1;
		Bool reachedRight = false;
		Bool reachedBottom = false;
		Double previousAngle = 0;
		while (ok && i < count)
		{
			Double x = p[i].x - 10;
			Double y = p[i].y - 20;
			Double t = (Double)i / (Double)(count - 1);
			Double angle = Math_ArcTan2(-x / 2, y / 4);
			Double delta = angle - previousAngle;
			if (delta > Math::PI) delta -= 2 * Math::PI;
			if (delta < -Math::PI) delta += 2 * Math::PI;
			if (Math_Abs(x * x / 4 + y * y / 16 - 1) > 1e-10 ||
				Math_Abs(delta) > Math::PI / 36 + 1e-10 ||
				((bits & 0x800) ? delta <= 0 : delta >= 0) ||
				(hasZ && Math_Abs(zs[i] - (2 + 10 * t)) > 1e-10) ||
				(hasM && Math_Abs(ms[i] - (20 + 20 * t)) > 1e-10))
				ok = false;
			if (x > 1) reachedRight = true;
			if (y < -2) reachedBottom = true;
			if (!major && !full && (x > 0.000001 || y < -0.000001)) ok = false;
			previousAngle = angle;
			i++;
		}
		if ((major || full) && (!reachedRight || !reachedBottom)) ok = false;
		if (full && ((bits & 0x800) ? p[1].x >= 10 : p[1].x <= 10)) ok = false;
	}
	vec.Delete();
	return ok;
}

static Bool TestEllipseLine()
{
	UInt32 parts[] = {0};
	Math::Coord2DDbl pts[] = {Math::Coord2DDbl(0, 0), Math::Coord2DDbl(3, 4)};
	Map::ESRI::ESRICurve curve(0, parts, 1, pts, 2, nullptr, nullptr);
	curve.AddEllipticArc(0, Math::Coord2DDbl(0, 0), 0, 0, 0, 0x40);
	NN<Math::Geometry::Vector2D> vec = curve.CreatePolyline();
	NN<Math::Geometry::Vector2D> part;
	Bool ok = NN<Math::Geometry::MultiCurve>::ConvertFrom(vec)->GetItem(0).SetTo(part) &&
		NN<Math::Geometry::LineString>::ConvertFrom(part)->GetPointCount() == 2;
	vec.Delete();
	return ok;
}

static Bool TestEllipsePolygon()
{
	UInt32 parts[] = {0, 4};
	Math::Coord2DDbl pts[] = {
		Math::Coord2DDbl(10, 0), Math::Coord2DDbl(0, 5), Math::Coord2DDbl(0, 0), Math::Coord2DDbl(10, 0),
		Math::Coord2DDbl(2, 1), Math::Coord2DDbl(3, 1), Math::Coord2DDbl(2, 2), Math::Coord2DDbl(2, 1)
	};
	Map::ESRI::ESRICurve curve(0, parts, 2, pts, 8, nullptr, nullptr);
	curve.AddEllipticArc(0, Math::Coord2DDbl(0, 0), 0, 10, 0.5, 0x1800);
	curve.AddArc(1, Math::Coord2DDbl(-0.5, 2.5), 0);
	NN<Math::Geometry::Vector2D> vec = curve.CreatePolygon();
	NN<Math::Geometry::Vector2D> polygon;
	NN<Math::Geometry::Vector2D> ring;
	NN<Math::Geometry::LineString> line;
	Bool ok = vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiSurface &&
		NN<Math::Geometry::MultiSurface>::ConvertFrom(vec)->GetCount() == 1 &&
		NN<Math::Geometry::MultiSurface>::ConvertFrom(vec)->GetItem(0).SetTo(polygon) &&
		NN<Math::Geometry::CurvePolygon>::ConvertFrom(polygon)->GetCount() == 2 &&
		NN<Math::Geometry::CurvePolygon>::ConvertFrom(polygon)->GetItem(0).SetTo(ring) &&
		ring->GetVectorType() == Math::Geometry::Vector2D::VectorType::CompoundCurve &&
		NN<Math::Geometry::CompoundCurve>::ConvertFrom(ring)->GetItem(0).SetTo(line) &&
		line->GetPointCount() > 10;
	vec.Delete();
	return ok;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	return TestReader(false) && TestReader(true) && TestParts() &&
		TestEllipse(0x1800, false, false, true, true) &&
		TestEllipse(0, false, true, false, true) &&
		TestEllipse(0x2800, true, false, true, false) &&
		TestEllipse(0x2000, true, false, false, false) && TestEllipseLine() && TestEllipsePolygon() ? 0 : 1;
}
