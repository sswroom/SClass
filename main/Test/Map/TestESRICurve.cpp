#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Core/Core.h"
#include "IO/StmData/MemoryDataRef.h"
#include "Map/ESRI/ESRICurve.h"
#include "Map/ESRI/FileGDBReader.h"
#include "Math/Math_C.h"
#include "Math/Geometry/CircularString.h"
#include "Math/Geometry/CompoundCurve.h"
#include "Math/Geometry/CurvePolygon.h"
#include "Math/Geometry/Ellipse.h"
#include "Math/Geometry/GeometryCollection.h"
#include "Math/Geometry/MultiCurve.h"
#include "Math/Geometry/MultiPoint.h"
#include "Math/Geometry/MultiPolygon.h"
#include "Math/Geometry/MultiSurface.h"
#include "Math/Geometry/PieArea.h"
#include "Math/Geometry/Polyline.h"
#include "Math/Geometry/VectorImage.h"
#include "Math/Geometry/VectorString.h"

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

static Bool TestLargeVarUInt()
{
	Data::ArrayListNative<UInt8> data;
	UInt64 expected = ((UInt64)1 << 40) + 123;
	AddUInt(data, expected);
	UInt64 value;
	if (Map::ESRI::FileGDBUtil::ReadVarUInt(UnsafeArray<const UInt8>(data.Arr()), 0, value) != data.GetCount() || value != expected)
		return false;
	return Map::ESRI::FileGDBUtil::ReadVarUInt(Data::ByteArrayR(data.Arr(), data.GetCount()), 0, value) == data.GetCount() && value == expected;
}

static Bool CheckSurface(NN<Math::Geometry::Vector2D> vec, Bool hasM, Bool missingM, Bool negativeM)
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
	if (hasM && (!line->GetMList(count).SetTo(m) ||
		(missingM ? (!Math::IsNAN(m[0]) || !Math::IsNAN(m[1]) || !Math::IsNAN(m[2])) :
			(m[0] != (negativeM ? 1 : 14) || m[1] != (negativeM ? 1.5 : 14.5) || m[2] != (negativeM ? 2 : 15))))) return false;
	if (!surface->GetItem(1).SetTo(polygon) || !NN<Math::Geometry::CurvePolygon>::ConvertFrom(polygon)->GetItem(0).SetTo(ring))
		return false;
	if (ring->GetVectorType() != Math::Geometry::Vector2D::VectorType::CompoundCurve) return false;
	cc = NN<Math::Geometry::CompoundCurve>::ConvertFrom(ring);
	if (cc->GetCount() != 2 || !cc->GetItem(0).SetTo(line) || line->GetVectorType() != Math::Geometry::Vector2D::VectorType::CircularString) return false;
	return cc->GetItem(1).SetTo(line) && line->GetPointCount() == 4 && line->GetPoint(0) == Math::Coord2DDbl(20, 10);
}

static Bool TestReader(Bool hasM, Bool missingM, Bool polyline, Bool negativeM = false)
{
	Int32 x[] = {0, 0, 10, 10, 0, 20, 20, 30, 30, 20};
	Int32 y[] = {0, 10, 10, 0, 0, 0, 10, 10, 0, 0};
	Data::ArrayListNative<UInt8> geometry;
	AddUInt(geometry, (hasM ? 0xe0000000U : 0xa0000000U) | (polyline ? 50U : 51U));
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
		if (missingM)
		{
			geometry.Add(66);
		}
		else
		{
			AddInt(geometry, negativeM ? -2 : 11);
			i = 1;
			while (i++ < 10) AddInt(geometry, 1);
		}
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
			if (polyline)
			{
				NN<Math::Geometry::Vector2D> part;
				NN<Math::Geometry::LineString> arcLine;
				ok = vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiCurve &&
					vec->HasZ() && vec->HasM() == hasM &&
					NN<Math::Geometry::MultiCurve>::ConvertFrom(vec)->GetCount() == 2 &&
					NN<Math::Geometry::MultiCurve>::ConvertFrom(vec)->GetItem(0).SetTo(part) &&
					part->GetVectorType() == Math::Geometry::Vector2D::VectorType::CompoundCurve &&
					NN<Math::Geometry::CompoundCurve>::ConvertFrom(part)->GetItem(1).SetTo(arcLine) &&
					arcLine->GetVectorType() == Math::Geometry::Vector2D::VectorType::CircularString &&
					arcLine->GetPoint(1) == Math::Coord2DDbl(5, -1);
				if (ok && missingM)
				{
					UIntOS count;
					UnsafeArray<Double> ms;
					ok = arcLine->GetMList(count).SetTo(ms) && count == 3 &&
						Math::IsNAN(ms[0]) && Math::IsNAN(ms[1]) && Math::IsNAN(ms[2]);
				}
			}
			else
			{
				ok = CheckSurface(vec, hasM, missingM, negativeM);
			}
			NN<Math::Geometry::Vector2D> simple;
			if (ok && vec->ToSimpleShape().SetTo(simple))
			{
				ok = polyline ? simple->GetVectorType() == Math::Geometry::Vector2D::VectorType::Polyline &&
					NN<Math::Geometry::Polyline>::ConvertFrom(simple)->CalcHLength() > 0 :
					simple->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiPolygon && simple->CalArea() > 0;
				simple.Delete();
			}
			else
				ok = false;
			vec.Delete();
		}
	}
	Map::ESRI::FileGDBUtil::FreeTableInfo(table);
	return ok;
}

static Bool TestPolylineReader(Bool multipart, Bool hasZ, Bool hasM, Bool general, Bool mismatch, Bool missingM = false)
{
	Int32 x[] = {100, 103, 50, 54};
	Int32 y[] = {200, 204, 205, 208};
	Int32 z[] = {10, 12, 9, 15};
	Int32 m[] = {7, 10, 5, 8};
	Data::ArrayListNative<UInt8> geometry;
	AddUInt(geometry, general ? (50U | (hasZ ? 0x80000000U : 0U) | (hasM ? 0x40000000U : 0U)) : (UInt64)(hasZ ? (hasM ? 13 : 10) : (hasM ? 23 : 3)));
	AddUInt(geometry, 4);
	AddUInt(geometry, multipart ? 2 : 1);
	AddUInt(geometry, 0);
	AddUInt(geometry, 0);
	AddUInt(geometry, 0);
	AddUInt(geometry, 0);
	if (multipart) AddUInt(geometry, 2);
	Int32 lastX = 0;
	Int32 lastY = 0;
	Int32 lastZ = 0;
	Int32 lastM = 0;
	UIntOS i = 0;
	while (i < 4)
	{
		AddInt(geometry, x[i] - lastX);
		AddInt(geometry, y[i] - lastY);
		lastX = x[i];
		lastY = y[i];
		i++;
	}
	i = 0;
	while (hasZ && i < 4)
	{
		AddInt(geometry, z[i] - lastZ);
		lastZ = z[i++];
	}
	i = 0;
	if (hasM && missingM) geometry.Add(66);
	while (hasM && !missingM && i < 4)
	{
		AddInt(geometry, m[i] - lastM);
		lastM = m[i++];
	}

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
	table->geometryFlags = (hasZ ? 0x80 : 0) | (hasM ? 0x40 : 0);
	if (mismatch) table->geometryFlags ^= 0xc0;
	table->xyScale = 2;
	table->xOrigin = 10;
	table->yOrigin = -10;
	table->zScale = 2;
	table->zOrigin = 5;
	table->mScale = 2;
	table->mOrigin = -5;
	Bool ok = false;
	{
		Map::ESRI::FileGDBReader reader(data, 0, table, nullptr, 0, 0, nullptr, 1024, 0);
		NN<Math::Geometry::Vector2D> vec;
		if (reader.ReadNext() && reader.GetVector(0).SetTo(vec))
		{
			if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::Polyline && vec->HasZ() == hasZ && vec->HasM() == hasM)
			{
				NN<Math::Geometry::Polyline> polyline = NN<Math::Geometry::Polyline>::ConvertFrom(vec);
				UIntOS partCount = multipart ? 2 : 1;
				ok = polyline->GetCount() == partCount;
				i = 0;
				while (ok && i < partCount)
				{
					NN<Math::Geometry::LineString> line;
					if (!polyline->GetItem(i).SetTo(line))
					{
						ok = false;
						break;
					}
					UIntOS count;
					UnsafeArray<const Math::Coord2DDbl> points = line->GetPointListRead(count);
					Double dummy[1];
					UnsafeArray<Double> zs(dummy);
					UnsafeArray<Double> ms(dummy);
					if (count != (multipart ? 2 : 4) || (hasZ && !line->GetZList(count).SetTo(zs)) || (hasM && !line->GetMList(count).SetTo(ms)))
					{
						ok = false;
						break;
					}
					UIntOS j = 0;
					while (ok && j < count)
					{
						UIntOS index = multipart ? i * 2 + j : j;
						ok = points[j] == Math::Coord2DDbl(10 + x[index] / 2.0, -10 + y[index] / 2.0) &&
							(!hasZ || zs[j] == 5 + z[index] / 2.0) &&
							(!hasM || (missingM ? Math::IsNAN(ms[j]) : ms[j] == -5 + m[index] / 2.0));
						j++;
					}
					i++;
				}
			}
			vec.Delete();
		}
	}
	Map::ESRI::FileGDBUtil::FreeTableInfo(table);
	return ok;
}

static Optional<Math::Geometry::Vector2D> ReadGeometry(NN<Data::ArrayListNative<UInt8>> geometry, UInt8 tableFlags)
{
	Data::ArrayListNative<UInt8> payload;
	AddUInt(payload, geometry->GetCount());
	payload.AddRange(geometry->Arr(), geometry->GetCount());
	Data::ArrayListNative<UInt8> row;
	UInt8 size[4];
	WriteLUInt32(size, (UInt32)payload.GetCount());
	row.AddRange(size, 4);
	row.AddRange(payload.Arr(), payload.GetCount());
	IO::StmData::MemoryDataRef data(row.Arr(), row.GetCount());
	NN<Map::ESRI::FileGDBTableInfo> table = MemAllocNN(Map::ESRI::FileGDBTableInfo);
	table.ZeroContent();
	NEW_CLASSNN(table->fields, Data::ArrayListNN<Map::ESRI::FileGDBFieldInfo>());
	NN<Map::ESRI::FileGDBFieldInfo> field = MemAllocNN(Map::ESRI::FileGDBFieldInfo);
	field.ZeroContent();
	field->name = Text::String::New(UTF8STRC("shape"));
	field->fieldType = 7;
	table->fields->Add(field);
	table->geometryFlags = tableFlags;
	table->xyScale = 2;
	table->xOrigin = 10;
	table->yOrigin = -10;
	table->zScale = 2;
	table->zOrigin = 5;
	table->mScale = 2;
	table->mOrigin = -5;
	Optional<Math::Geometry::Vector2D> result = nullptr;
	{
		Map::ESRI::FileGDBReader reader(data, 0, table, nullptr, 0, 0, nullptr, 1024, 0);
		if (reader.ReadNext()) result = reader.GetVector(0);
	}
	Map::ESRI::FileGDBUtil::FreeTableInfo(table);
	return result;
}

static Bool TestPointReader(UInt32 shapeType, Bool hasZ, Bool hasM, Bool emptyX)
{
	Data::ArrayListNative<UInt8> geometry;
	AddUInt(geometry, shapeType);
	AddUInt(geometry, emptyX ? 0 : 101);
	AddUInt(geometry, 201);
	if (hasZ) AddUInt(geometry, 21);
	if (hasM) AddUInt(geometry, 15);
	NN<Math::Geometry::Vector2D> vec;
	if (!ReadGeometry(geometry, 0xc0).SetTo(vec)) return false;
	Math::Coord2DDbl pt = vec->GetCenter();
	Double min;
	Double max;
	Bool ok = vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::Point &&
		vec->HasZ() == hasZ && vec->HasM() == hasM &&
		(emptyX ? Math::IsNAN(pt.x) : pt.x == 60) && pt.y == 90;
	if (hasZ) ok = ok && vec->GetZBounds(min, max) && min == 15 && max == 15;
	if (hasM) ok = ok && vec->GetMBounds(min, max) && min == 2 && max == 2;
	vec.Delete();
	return ok;
}

static Bool TestPointMissingOrdinates()
{
	Data::ArrayListNative<UInt8> geometry;
	AddUInt(geometry, 11);
	AddUInt(geometry, 101);
	AddUInt(geometry, 201);
	AddUInt(geometry, 0);
	AddUInt(geometry, 0);
	NN<Math::Geometry::Vector2D> vec;
	if (!ReadGeometry(geometry, 0).SetTo(vec)) return false;
	Double min;
	Double max;
	Bool ok = vec->HasZ() && vec->HasM() && vec->GetZBounds(min, max) && Math::IsNAN(min) &&
		vec->GetMBounds(min, max) && Math::IsNAN(min);
	vec.Delete();
	return ok;
}

static Bool TestPolygonReader(Bool general, Bool hasZ, Bool hasM, Bool missingM = false)
{
	Int32 x[] = {2, 6, 6, 2, 2, 0, 10, 10, 0, 0, 3, 4, 4, 3, 3, 20, 30, 30, 20, 20};
	Int32 y[] = {2, 2, 6, 6, 2, 0, 0, 10, 10, 0, 3, 3, 4, 4, 3, 0, 0, 10, 10, 0};
	Data::ArrayListNative<UInt8> geometry;
	AddUInt(geometry, general ? (51U | (hasZ ? 0x80000000U : 0U) | (hasM ? 0x40000000U : 0U)) : (UInt64)(hasZ ? (hasM ? 15 : 19) : (hasM ? 25 : 5)));
	AddUInt(geometry, 20);
	AddUInt(geometry, 4);
	AddUInt(geometry, 0);
	AddUInt(geometry, 0);
	AddUInt(geometry, 30);
	AddUInt(geometry, 10);
	AddUInt(geometry, 5);
	AddUInt(geometry, 5);
	AddUInt(geometry, 5);
	Int32 lastX = 0;
	Int32 lastY = 0;
	UIntOS i = 0;
	while (i < 20)
	{
		AddInt(geometry, x[i] - lastX);
		AddInt(geometry, y[i] - lastY);
		lastX = x[i];
		lastY = y[i];
		i++;
	}
	i = 0;
	while (hasZ && i++ < 20) AddInt(geometry, 1);
	i = 0;
	if (hasM && missingM) geometry.Add(66);
	while (hasM && !missingM && i++ < 20) AddInt(geometry, 2);
	NN<Math::Geometry::Vector2D> vec;
	if (!ReadGeometry(geometry, 0xc0).SetTo(vec)) return false;
	Bool ok = false;
	if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiPolygon && vec->HasZ() == hasZ && vec->HasM() == hasM)
	{
		NN<Math::Geometry::MultiPolygon> multi = NN<Math::Geometry::MultiPolygon>::ConvertFrom(vec);
		NN<Math::Geometry::Polygon> first;
		NN<Math::Geometry::Polygon> second;
		NN<Math::Geometry::Polygon> third;
		if (multi->GetCount() == 3 && multi->GetItem(0).SetTo(first) && multi->GetItem(1).SetTo(second) && multi->GetItem(2).SetTo(third))
		{
			NN<Math::Geometry::LinearRing> outer;
			NN<Math::Geometry::LinearRing> hole;
			if (first->GetCount() == 2 && second->GetCount() == 1 && third->GetCount() == 1 && first->GetItem(0).SetTo(outer) && first->GetItem(1).SetTo(hole))
			{
				Double dummy[1];
				UnsafeArray<Double> zs(dummy);
				UnsafeArray<Double> ms(dummy);
				UIntOS count;
				ok = multi->CalArea() == 46.25 && outer->GetPoint(0) == Math::Coord2DDbl(10, -10) && hole->GetPoint(0) == Math::Coord2DDbl(11, -9) &&
					(!hasZ || (outer->GetZList(count).SetTo(zs) && zs[0] == 8)) &&
					(!hasM || (hole->GetMList(count).SetTo(ms) && (missingM ? Math::IsNAN(ms[0]) : ms[0] == -4)));
			}
		}
	}
	vec.Delete();
	return ok;
}

static void AddDouble(NN<Data::ArrayListNative<UInt8>> data, Double value)
{
	UInt8 buff[8];
	WriteLDouble(buff, value);
	data->AddRange(buff, 8);
}

static Bool TestGeometryMetadata(Bool hasZ, Bool hasM)
{
	Data::ArrayListNative<UInt8> desc;
	UInt8 header[14] = {};
	header[11] = (hasZ ? 0x80 : 0) | (hasM ? 0x40 : 0);
	header[12] = 1;
	desc.AddRange(header, 14);
	UInt8 field[] = {1, 's', 0, 0, 7, 0, 0, 0, 0, (UInt8)((hasZ ? 4 : 0) | (hasM ? 2 : 0))};
	desc.AddRange(field, sizeof(field));
	AddDouble(desc, 10);
	AddDouble(desc, 20);
	AddDouble(desc, 100);
	if (hasM) { AddDouble(desc, 30); AddDouble(desc, 300); }
	if (hasZ) { AddDouble(desc, 40); AddDouble(desc, 400); }
	AddDouble(desc, 0.1);
	if (hasM) AddDouble(desc, 0.3);
	if (hasZ) AddDouble(desc, 0.4);
	AddDouble(desc, 1);
	AddDouble(desc, 2);
	AddDouble(desc, 3);
	AddDouble(desc, 4);
	if (hasZ) { AddDouble(desc, 5); AddDouble(desc, 6); }
	if (hasM) { AddDouble(desc, 7); AddDouble(desc, 8); }
	UInt8 grids[5] = {};
	desc.AddRange(grids, 5);
	WriteLUInt32(desc.Arr().Ptr(), (UInt32)(desc.GetCount() - 4));
	Math::ArcGISPRJParser parser;
	NN<Map::ESRI::FileGDBTableInfo> table;
	if (!Map::ESRI::FileGDBUtil::ParseFieldDesc(Data::ByteArray(desc.Arr(), desc.GetCount()), parser).SetTo(table)) return false;
	Bool ok = table->xyScale == 100 && table->xOrigin == 10 && table->yOrigin == 20 &&
		(!hasZ || (table->zOrigin == 40 && table->zScale == 400 && table->zTolerance == 0.4)) &&
		(!hasM || (table->mOrigin == 30 && table->mScale == 300 && table->mTolerance == 0.3));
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
			if (cc->GetItem(0).SetTo(line) && line->GetPointCount() == 102 && line->GetZList(count).SetTo(zs) && zs[0] == 1 && zs[99] == 2 && zs[101] == 4)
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

static Bool TestTouchingPolygonParts()
{
	UInt32 parts[] = {0, 5, 10};
	Math::Coord2DDbl points[] = {
		Math::Coord2DDbl(0, 0), Math::Coord2DDbl(0, 10), Math::Coord2DDbl(10, 10), Math::Coord2DDbl(10, 0), Math::Coord2DDbl(0, 0),
		Math::Coord2DDbl(10, 10), Math::Coord2DDbl(10, 15), Math::Coord2DDbl(15, 15), Math::Coord2DDbl(15, 10), Math::Coord2DDbl(10, 10),
		Math::Coord2DDbl(0, 0), Math::Coord2DDbl(2, 1), Math::Coord2DDbl(2, 2), Math::Coord2DDbl(1, 2), Math::Coord2DDbl(0, 0)
	};
	Map::ESRI::ESRICurve curve(0, parts, 3, points, 15, nullptr, nullptr);
	NN<Math::Geometry::Vector2D> vec = curve.CreatePolygon();
	Bool ok = false;
	NN<Math::Geometry::Polygon> first;
	NN<Math::Geometry::Polygon> second;
	if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiPolygon)
	{
		NN<Math::Geometry::MultiPolygon> multi = NN<Math::Geometry::MultiPolygon>::ConvertFrom(vec);
		ok = multi->GetCount() == 2 && multi->GetItem(0).SetTo(first) && multi->GetItem(1).SetTo(second) &&
			first->GetCount() == 2 && second->GetCount() == 1 && multi->CalArea() == 123;
	}
	vec.Delete();
	if (!ok) return false;
	curve.AddArc(5, Math::Coord2DDbl(9.8, 12.5), 0);
	vec = curve.CreatePolygon();
	ok = false;
	if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiSurface)
	{
		NN<Math::Geometry::MultiSurface> surface = NN<Math::Geometry::MultiSurface>::ConvertFrom(vec);
		NN<Math::Geometry::Vector2D> firstSurface;
		NN<Math::Geometry::Vector2D> secondSurface;
		ok = surface->GetCount() == 2 && surface->GetItem(0).SetTo(firstSurface) && surface->GetItem(1).SetTo(secondSurface) &&
			NN<Math::Geometry::CurvePolygon>::ConvertFrom(firstSurface)->GetCount() == 2 &&
			NN<Math::Geometry::CurvePolygon>::ConvertFrom(secondSurface)->GetCount() == 1;
	}
	vec.Delete();
	return ok;
}

static Bool TestConcaveRingContainment()
{
	Math::Coord2DDbl outerPoints[] = {
		Math::Coord2DDbl(0, 0), Math::Coord2DDbl(10, 0), Math::Coord2DDbl(10, 10),
		Math::Coord2DDbl(2, 10), Math::Coord2DDbl(2, 3), Math::Coord2DDbl(1, 3),
		Math::Coord2DDbl(1, 10), Math::Coord2DDbl(0, 10), Math::Coord2DDbl(0, 0)
	};
	Math::Coord2DDbl crossingPoints[] = {
		Math::Coord2DDbl(0.5, 8), Math::Coord2DDbl(8, 8), Math::Coord2DDbl(8, 7.5), Math::Coord2DDbl(0.5, 8)
	};
	Math::Coord2DDbl holePoints[] = {
		Math::Coord2DDbl(0, 0), Math::Coord2DDbl(2, 1), Math::Coord2DDbl(1, 2), Math::Coord2DDbl(0, 0)
	};
	Math::Geometry::LinearRing outer(0, outerPoints, 9, nullptr, nullptr);
	Math::Geometry::LinearRing crossing(0, crossingPoints, 4, nullptr, nullptr);
	Math::Geometry::LinearRing hole(0, holePoints, 4, nullptr, nullptr);
	return !outer.ContainsRing(crossing) && outer.ContainsRing(hole);
}

static Bool TestRingContainmentFilteredEdges()
{
	Data::ArrayListA<Math::Coord2DDbl> outerPoints;
	Int32 y = 0;
	while (y <= 10000)
	{
		outerPoints.Add(Math::Coord2DDbl(0, y));
		y++;
	}
	while (y-- > 0)
	{
		outerPoints.Add(Math::Coord2DDbl(10, y));
	}
	outerPoints.Add(Math::Coord2DDbl(0, 0));
	Math::Geometry::LinearRing outer(0, outerPoints.Arr(), outerPoints.GetCount(), nullptr, nullptr);
	Math::Coord2DDbl insidePoints[] = {{1, 5000}, {9, 5000}, {9, 5001}, {1, 5001}, {1, 5000}};
	Math::Coord2DDbl touchingPoints[] = {{0, 5000}, {1, 5000}, {1, 5001}, {0, 5001}, {0, 5000}};
	Math::Coord2DDbl outsidePoints[] = {{-1, 5000}, {1, 5000}, {1, 5001}, {-1, 5001}, {-1, 5000}};
	Math::Coord2DDbl boundaryPoints[] = {{0, 5000}, {0, 5001}, {0, 5000}};
	Math::Geometry::LinearRing inside(0, insidePoints, 5, nullptr, nullptr);
	Math::Geometry::LinearRing touching(0, touchingPoints, 5, nullptr, nullptr);
	Math::Geometry::LinearRing outside(0, outsidePoints, 5, nullptr, nullptr);
	Math::Geometry::LinearRing boundary(0, boundaryPoints, 3, nullptr, nullptr);
	return outer.ContainsRing(inside) && outer.ContainsRing(touching) &&
		!outer.ContainsRing(outside) && !outer.ContainsRing(boundary);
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

static Bool TestArcFlags(UInt32 bits, Bool point, Bool circular)
{
	UInt32 parts[] = {0};
	Math::Coord2DDbl pts[] = {{0, 0}, {point ? 0.0 : 2.0, 0}, {3, 1}};
	Math::Coord2DDbl intermediate(-2.0713506467336416, 6.283185307179586);
	Map::ESRI::ESRICurve curve(0, parts, 1, pts, 3, nullptr, nullptr);
	curve.AddArc(0, intermediate, bits);
	NN<Math::Geometry::Vector2D> vec = curve.CreatePolyline();
	NN<Math::Geometry::Vector2D> part;
	Bool ok = vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiCurve &&
		NN<Math::Geometry::MultiCurve>::ConvertFrom(vec)->GetItem(0).SetTo(part);
	if (ok && circular)
	{
		NN<Math::Geometry::LineString> arc;
		ok = part->GetVectorType() == Math::Geometry::Vector2D::VectorType::CompoundCurve &&
			NN<Math::Geometry::CompoundCurve>::ConvertFrom(part)->GetItem(0).SetTo(arc) &&
			arc->GetVectorType() == Math::Geometry::Vector2D::VectorType::CircularString &&
			arc->GetPointCount() == 3 && arc->GetPoint(1) == intermediate;
	}
	else if (ok && part->GetVectorType() == Math::Geometry::Vector2D::VectorType::LineString)
	{
		NN<Math::Geometry::LineString> line = NN<Math::Geometry::LineString>::ConvertFrom(part);
		ok = line->GetPointCount() == 3 && line->GetPoint(0) == pts[0] &&
			line->GetPoint(1) == pts[1] && line->GetPoint(2) == pts[2];
	}
	else
	{
		ok = false;
	}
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

static Bool TestCurvedPolygonArea(Bool ellipse)
{
	UInt32 parts[] = {0};
	Double angle = 0.1;
	Math::Coord2DDbl points[] = {
		ellipse ? Math::Coord2DDbl(1, 0) : Math::Coord2DDbl(0, 0),
		ellipse ? Math::Coord2DDbl(Math_Cos(angle), Math_Sin(angle)) : Math::Coord2DDbl(1, 0),
		ellipse ? Math::Coord2DDbl(1, 0) : Math::Coord2DDbl(0, 0)
	};
	Map::ESRI::ESRICurve curve(0, parts, 1, points, 3, nullptr, nullptr);
	if (ellipse)
		curve.AddEllipticArc(0, Math::Coord2DDbl(0, 0), 0, 1, 1, 0x1800);
	else
		curve.AddBezier3Curve(0, Math::Coord2DDbl(1.0 / 3, 1), Math::Coord2DDbl(2.0 / 3, 1));
	NN<Math::Geometry::Vector2D> vec = curve.CreatePolygon();
	NN<Math::Geometry::Vector2D> polygon;
	NN<Math::Geometry::Vector2D> ring;
	Double expected = ellipse ? (angle - Math_Sin(angle)) * 0.5 : 0.5;
	Bool ok = vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiSurface &&
		NN<Math::Geometry::MultiSurface>::ConvertFrom(vec)->GetItem(0).SetTo(polygon) &&
		NN<Math::Geometry::CurvePolygon>::ConvertFrom(polygon)->GetItem(0).SetTo(ring) &&
		ring->GetVectorType() == Math::Geometry::Vector2D::VectorType::LinearRing &&
		Math_Abs(NN<Math::Geometry::LinearRing>::ConvertFrom(ring)->CalArea() - expected) < expected * 0.0002;
	vec.Delete();
	return ok;
}

static Bool TestSimpleCurves()
{
	Math::Coord2DDbl points[] = {
		Math::Coord2DDbl(10, 0), Math::Coord2DDbl(0, 10), Math::Coord2DDbl(-10, 0),
		Math::Coord2DDbl(0, -10), Math::Coord2DDbl(10, 0)
	};
	Math::Geometry::CircularString arc(0, points, 5, nullptr, nullptr);
	NN<Math::Geometry::Vector2D> simple;
	if (!arc.ToSimpleShape().SetTo(simple))
		return false;
	Double length = NN<Math::Geometry::LineString>::ConvertFrom(simple)->CalcHLength();
	simple.Delete();
	if (length < 60 || length > 64)
		return false;

	Math::Geometry::CompoundCurve compound(0);
	NN<Math::Geometry::CircularString> part;
	NEW_CLASSNN(part, Math::Geometry::CircularString(0, points, 5, nullptr, nullptr));
	compound.AddGeometry(part);
	if (!compound.ToSimpleShape().SetTo(simple))
		return false;
	length = NN<Math::Geometry::LineString>::ConvertFrom(simple)->CalcHLength();
	simple.Delete();
	if (length < 60 || length > 64)
		return false;

	Math::Coord2DDbl circle[] = {points[0], points[2], points[4]};
	Math::Geometry::CurvePolygon polygon(0);
	NEW_CLASSNN(part, Math::Geometry::CircularString(0, circle, 3, nullptr, nullptr));
	polygon.AddGeometry(part);
	if (!polygon.ToSimpleShape().SetTo(simple))
		return false;
	NN<Math::Geometry::LinearRing> ring;
	Bool ok = NN<Math::Geometry::Polygon>::ConvertFrom(simple)->GetItem(0).SetTo(ring) &&
		ring->GetPoint(0).CalcLengTo(points[0]) < 0.000001 &&
		simple->CalArea() > 300 && simple->CalArea() < 315;
	simple.Delete();
	if (!ok)
		return false;

	Math::Geometry::CurvePolygon invalid(0);
	NEW_CLASSNN(part, Math::Geometry::CircularString(0, points, 2, nullptr, nullptr));
	invalid.AddGeometry(part);
	if (invalid.ToSimpleShape().SetTo(simple))
	{
		simple.Delete();
		return false;
	}
	return true;
}

static Bool TestRingValidity()
{
	Math::Coord2DDbl square[] = {
		{0, 0}, {4, 0}, {4, 4}, {0, 4}, {0, 0}
	};
	Math::Coord2DDbl repeated[] = {
		{0, 0}, {4, 0}, {4, 0}, {4, 4}, {0, 4}, {0, 0}, {0, 0}
	};
	Math::Coord2DDbl crossing[] = {
		{0, 0}, {4, 4}, {0, 4}, {4, 0}, {0, 0}
	};
	Math::Coord2DDbl closingCross[] = {
		{0, 0}, {4, 0}, {0, 4}, {4, 4}
	};
	Math::Coord2DDbl touching[] = {
		{0, 0}, {4, 0}, {4, 4}, {2, 0}, {0, 4}, {0, 0}
	};
	Math::Coord2DDbl repeatedVertex[] = {
		{0, 0}, {2, 0}, {2, 2}, {0, 0}, {-2, 0}, {-2, 2}, {0, 0}
	};
	Math::Coord2DDbl overlapping[] = {
		{0, 0}, {4, 0}, {5, 1}, {3, 0}, {1, 0}, {-1, 1}, {0, 0}
	};
	Math::Coord2DDbl backtracking[] = {
		{0, 0}, {4, 0}, {2, 0}, {0, 0}
	};
	Math::Coord2DDbl twoVertices[] = {
		{0, 0}, {1, 0}, {0, 0}, {0, 0}
	};
	Math::Coord2DDbl closingOverlap[] = {
		{0, 0}, {4, 0}, {4, 4}, {2, 0}, {0, 0}
	};
	Math::Coord2DDbl collinear[] = {
		{0, 0}, {2, 0}, {4, 0}, {4, 4}, {0, 4}, {0, 0}
	};
	Math::Coord2DDbl nonfinite[] = {
		{0, 0}, {4, 0}, {Math::GetNAN(), 4}, {0, 0}
	};
	Math::Geometry::LinearRing valid(0, square, 5, nullptr, nullptr);
	Math::Geometry::LinearRing duplicates(0, repeated, 7, nullptr, nullptr);
	Math::Geometry::LinearRing open(0, square, 4, nullptr, nullptr);
	Math::Geometry::LinearRing empty(0, square, 0, nullptr, nullptr);
	Math::Geometry::LinearRing shortRing(0, backtracking, 4, nullptr, nullptr);
	Math::Geometry::LinearRing tooFew(0, twoVertices, 4, nullptr, nullptr);
	Math::Geometry::LinearRing bowtie(0, crossing, 5, nullptr, nullptr);
	Math::Geometry::LinearRing openBowtie(0, crossing, 4, nullptr, nullptr);
	Math::Geometry::LinearRing closingBowtie(0, closingCross, 4, nullptr, nullptr);
	Math::Geometry::LinearRing selfTouch(0, touching, 6, nullptr, nullptr);
	Math::Geometry::LinearRing repeatedPoint(0, repeatedVertex, 7, nullptr, nullptr);
	Math::Geometry::LinearRing overlap(0, overlapping, 7, nullptr, nullptr);
	Math::Geometry::LinearRing lastOverlap(0, closingOverlap, 5, nullptr, nullptr);
	Math::Geometry::LinearRing straightEdge(0, collinear, 6, nullptr, nullptr);
	Math::Geometry::LinearRing nanRing(0, nonfinite, 4, nullptr, nullptr);
	nonfinite[2].x = Math::GetInfinity();
	Math::Geometry::LinearRing infRing(0, nonfinite, 4, nullptr, nullptr);
	return valid.IsValid() && !valid.HasSelfCross() &&
		duplicates.IsValid() && !duplicates.HasSelfCross() &&
		straightEdge.IsValid() && !straightEdge.HasSelfCross() &&
		!open.IsValid() && !empty.IsValid() && !empty.HasSelfCross() &&
		!shortRing.IsValid() && !shortRing.HasSelfCross() && !tooFew.IsValid() &&
		!bowtie.IsValid() && bowtie.HasSelfCross() &&
		!openBowtie.IsValid() && openBowtie.HasSelfCross() && closingBowtie.HasSelfCross() &&
		!selfTouch.IsValid() && !selfTouch.HasSelfCross() && !repeatedPoint.IsValid() && !repeatedPoint.HasSelfCross() &&
		!overlap.IsValid() && !overlap.HasSelfCross() && !lastOverlap.IsValid() && !lastOverlap.HasSelfCross() &&
		!nanRing.IsValid() && !infRing.IsValid();
}

static Bool TestVectorValidity()
{
	Double nan = Math::GetNAN();
	Double inf = Math::GetInfinity();
	Math::Geometry::Point point(0, 1, 2);
	Math::Geometry::Point emptyPoint(0, nan, nan);
	Math::Geometry::Point partialPoint(0, nan, 2);
	Math::Geometry::Point infinitePoint(0, inf, 2);
	const Math::Geometry::Vector2D &pointBase = point;
	if (!pointBase.IsValid() || !emptyPoint.IsValid() || partialPoint.IsValid() || infinitePoint.IsValid())
		return false;

	Math::Coord2DDbl points[] = {{0, 0}, {2, 0}, {2, 2}, {0, 2}, {0, 0}};
	Math::Coord2DDbl badPoints[] = {{0, 0}, {nan, 1}};
	Math::Coord2DDbl repeated[] = {{1, 1}, {1, 1}};
	Math::Geometry::LineString emptyLine(0, points, 0, nullptr, nullptr);
	Math::Geometry::LineString onePoint(0, points, 1, nullptr, nullptr);
	Math::Geometry::LineString line(0, points, 2, nullptr, nullptr);
	Math::Geometry::LineString badLine(0, badPoints, 2, nullptr, nullptr);
	Math::Geometry::LineString zeroLine(0, repeated, 2, nullptr, nullptr);
	if (!emptyLine.IsValid() || onePoint.IsValid() || !line.IsValid() || badLine.IsValid() || zeroLine.IsValid())
		return false;
	Math::Geometry::LinearRing ring(0, points, 5, nullptr, nullptr);
	const Math::Geometry::Vector2D &ringBase = ring;
	if (!ringBase.IsValid())
		return false;

	Math::Geometry::Polygon polygon(0);
	Math::Geometry::MultiPolygon multiPolygon(0);
	Math::Geometry::Polyline polyline(0);
	Math::Geometry::MultiPoint multiPoint(0);
	Math::Geometry::GeometryCollection collection(0);
	if (!polygon.IsValid() || !multiPolygon.IsValid() || !polyline.IsValid() || !multiPoint.IsValid() || !collection.IsValid())
		return false;
	polygon.AddGeometry(NN<Math::Geometry::LinearRing>::ConvertFrom(ring.Clone()));
	if (!polygon.IsValid())
		return false;
	Math::Coord2DDbl outside[] = {{10, 10}, {12, 10}, {12, 12}, {10, 12}, {10, 10}};
	NN<Math::Geometry::LinearRing> outsideRing;
	NEW_CLASSNN(outsideRing, Math::Geometry::LinearRing(0, outside, 5, nullptr, nullptr));
	polygon.AddGeometry(outsideRing);
	if (!polygon.IsValid())
		return false;
	NN<Math::Geometry::LineString> newLine;
	NEW_CLASSNN(newLine, Math::Geometry::LineString(0, badPoints, 2, nullptr, nullptr));
	polyline.AddGeometry(newLine);
	if (polyline.IsValid())
		return false;
	NN<Math::Geometry::Point> newPoint;
	NEW_CLASSNN(newPoint, Math::Geometry::Point(0, nan, 1));
	multiPoint.AddGeometry(newPoint);
	if (multiPoint.IsValid())
		return false;
	collection.AddGeometry(polygon.Clone());
	collection.AddGeometry(polyline.Clone());
	if (collection.IsValid())
		return false;
	NN<Math::Geometry::Polygon> newPolygon;
	NEW_CLASSNN(newPolygon, Math::Geometry::Polygon(0));
	NN<Math::Geometry::LinearRing> badRing;
	NEW_CLASSNN(badRing, Math::Geometry::LinearRing(0, points, 4, nullptr, nullptr));
	newPolygon->AddGeometry(badRing);
	multiPolygon.AddGeometry(newPolygon);
	if (multiPolygon.IsValid())
		return false;

	Math::Coord2DDbl arcPoints[] = {{1, 0}, {0, 1}, {-1, 0}};
	Math::Coord2DDbl circlePoints[] = {{1, 0}, {-1, 0}, {1, 0}};
	Math::Coord2DDbl badArcPoints[] = {{1, 0}, {1, 0}, {-1, 0}};
	Math::Geometry::CircularString arc(0, arcPoints, 3, nullptr, nullptr);
	Math::Geometry::CircularString emptyArc(0, arcPoints, 0, nullptr, nullptr);
	Math::Geometry::CircularString badArc(0, badArcPoints, 3, nullptr, nullptr);
	Math::Geometry::CircularString evenArc(0, points, 4, nullptr, nullptr);
	if (!arc.IsValid() || !emptyArc.IsValid() || badArc.IsValid() || evenArc.IsValid())
		return false;
	Math::Geometry::CompoundCurve compound(0);
	if (!compound.IsValid())
		return false;
	NEW_CLASSNN(newLine, Math::Geometry::LineString(0, points, 2, nullptr, nullptr));
	compound.AddGeometry(newLine);
	if (!compound.IsValid())
		return false;
	NEW_CLASSNN(newLine, Math::Geometry::LineString(0, points + 2, 2, nullptr, nullptr));
	compound.AddGeometry(newLine);
	if (compound.IsValid())
		return false;
	Math::Geometry::CompoundCurve connected(0);
	NEW_CLASSNN(newLine, Math::Geometry::LineString(0, points, 2, nullptr, nullptr));
	connected.AddGeometry(newLine);
	NEW_CLASSNN(newLine, Math::Geometry::LineString(0, points + 1, 4, nullptr, nullptr));
	connected.AddGeometry(newLine);
	if (!connected.IsValid())
		return false;
	Math::Geometry::CurvePolygon curvedPolygon(0);
	Math::Geometry::MultiSurface surface(0);
	Math::Geometry::MultiCurve curves(0);
	if (!curvedPolygon.IsValid() || !surface.IsValid() || !curves.IsValid())
		return false;
	NN<Math::Geometry::CircularString> circle;
	NEW_CLASSNN(circle, Math::Geometry::CircularString(0, circlePoints, 3, nullptr, nullptr));
	curvedPolygon.AddGeometry(circle);
	if (!curvedPolygon.IsValid())
		return false;
	Math::Geometry::CurvePolygon linearPolygon(0);
	NEW_CLASSNN(newLine, Math::Geometry::LineString(0, points, 5, nullptr, nullptr));
	linearPolygon.AddGeometry(newLine);
	if (!linearPolygon.IsValid())
		return false;
	Math::Geometry::CurvePolygon compoundPolygon(0);
	compoundPolygon.AddGeometry(connected.Clone());
	if (!compoundPolygon.IsValid())
		return false;
	Math::Geometry::CurvePolygon degeneratePolygon(0);
	NN<Math::Geometry::CompoundCurve> backtrack;
	NEW_CLASSNN(backtrack, Math::Geometry::CompoundCurve(0));
	NEW_CLASSNN(newLine, Math::Geometry::LineString(0, points, 2, nullptr, nullptr));
	backtrack->AddGeometry(newLine);
	Math::Coord2DDbl reverse[] = {{2, 0}, {0, 0}};
	NEW_CLASSNN(newLine, Math::Geometry::LineString(0, reverse, 2, nullptr, nullptr));
	backtrack->AddGeometry(newLine);
	degeneratePolygon.AddGeometry(backtrack);
	if (degeneratePolygon.IsValid())
		return false;
	curves.AddGeometry(compound.Clone());
	if (curves.IsValid())
		return false;
	NN<Math::Geometry::CurvePolygon> openPolygon;
	NEW_CLASSNN(openPolygon, Math::Geometry::CurvePolygon(0));
	openPolygon->AddGeometry(arc.Clone());
	surface.AddGeometry(openPolygon);
	if (surface.IsValid())
		return false;

	Math::Geometry::Ellipse ellipse(0, Math::Coord2DDbl(0, 0), Math::Size2DDbl(1, 2));
	Math::Geometry::Ellipse badEllipse(0, Math::Coord2DDbl(0, 0), Math::Size2DDbl(0, 2));
	Math::Geometry::PieArea pie(0, Math::Coord2DDbl(0, 0), 1, 0, 1);
	Math::Geometry::PieArea badPie(0, Math::Coord2DDbl(0, 0), -1, 0, 1);
	Math::Geometry::VectorString text(0, CSTR("text"), Math::Coord2DDbl(0, 0), 0, 0, Media::DrawEngine::DRAW_POS_TOPLEFT);
	Math::Geometry::VectorString badText(0, CSTR("text"), Math::Coord2DDbl(0, 0), nan, 0, Media::DrawEngine::DRAW_POS_TOPLEFT);
	if (!ellipse.IsValid() || badEllipse.IsValid() || !pie.IsValid() || badPie.IsValid() || !text.IsValid() || badText.IsValid())
		return false;
	NN<Media::ImageList> images;
	NN<Media::SharedImage> image;
	NEW_CLASSNN(images, Media::ImageList(CSTR("test")));
	NEW_CLASSNN(image, Media::SharedImage(images, nullptr));
	Bool imageOK;
	{
		Math::Geometry::VectorImage vectorImage(0, image, Math::Coord2DDbl(0, 0), Math::Coord2DDbl(1, 1), Math::Coord2DDbl(1, 1), false, CSTR(""), 0, 0);
		imageOK = vectorImage.IsValid();
		vectorImage.SetHeight(inf);
		imageOK = imageOK && !vectorImage.IsValid();
		Math::Geometry::VectorImage badAnchor(0, image, Math::Coord2DDbl(0, 0), Math::Coord2DDbl(nan, 1), Math::Coord2DDbl(1, 1), true, CSTR(""), 0, 0);
		imageOK = imageOK && !badAnchor.IsValid();
	}
	image.Delete();
	return imageOK;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	return TestLargeVarUInt() && TestReader(false, false, false) && TestReader(true, false, false) &&
		TestReader(true, true, false) && TestReader(true, true, true) && TestReader(true, false, false, true) &&
		TestPolylineReader(false, true, true, false, false) && TestPolylineReader(true, false, false, false, false) &&
		TestPolylineReader(true, true, false, false, false) && TestPolylineReader(true, false, true, false, false) &&
		TestPolylineReader(true, true, true, false, false) && TestPolylineReader(true, true, false, false, true) &&
		TestPolylineReader(true, false, true, true, true) && TestPolylineReader(true, true, false, true, true) &&
		TestPolylineReader(true, true, true, false, false, true) && TestPolylineReader(true, true, true, true, false, true) &&
		TestPointReader(1, false, false, false) && TestPointReader(9, true, false, false) &&
		TestPointReader(21, false, true, false) && TestPointReader(11, true, true, true) &&
		TestPointReader(52, false, false, false) && TestPointReader(0xc0000034, true, true, false) && TestPointMissingOrdinates() &&
		TestPolygonReader(false, true, false) && TestPolygonReader(false, false, true) &&
		TestPolygonReader(true, false, false) && TestPolygonReader(true, true, true) &&
		TestPolygonReader(false, true, true, true) && TestPolygonReader(true, true, true, true) &&
		TestGeometryMetadata(false, false) && TestGeometryMetadata(true, false) && TestGeometryMetadata(false, true) && TestGeometryMetadata(true, true) && TestParts() && TestTouchingPolygonParts() && TestConcaveRingContainment() && TestRingContainmentFilteredEdges() &&
		TestEllipse(0x1800, false, false, true, true) &&
		TestEllipse(0, false, true, false, true) &&
		TestEllipse(0x2800, true, false, true, false) &&
		TestEllipse(0x2000, true, false, false, false) && TestEllipseLine() &&
		TestArcFlags(0x40, true, false) && TestArcFlags(0x20, false, false) &&
		TestArcFlags(0x01, true, false) && TestArcFlags(0xc0, false, true) &&
		TestArcFlags(0x81, false, true) && TestArcFlags(0xa0, false, false) &&
		TestEllipsePolygon() && TestCurvedPolygonArea(false) && TestCurvedPolygonArea(true) && TestSimpleCurves() && TestRingValidity() && TestVectorValidity() ? 0 : 1;
}
