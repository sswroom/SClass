#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Core/Core.h"
#include "Math/Geometry/CompoundCurve.h"
#include "Math/Geometry/GeometryCollection.h"
#include "Math/Geometry/MultiCurve.h"
#include "Math/Geometry/MultiPoint.h"
#include "Math/Geometry/Polyline.h"
#include "Math/WKBReader.h"

static void WriteUInt(UnsafeArray<UInt8> buff, UInt32 value, Bool littleEndian)
{
	if (littleEndian)
	{
		WriteLUInt32(buff.Ptr(), value);
	}
	else
	{
		WriteMUInt32(buff.Ptr(), value);
	}
}

static void WriteDouble(UnsafeArray<UInt8> buff, Double value, Bool littleEndian)
{
	UInt8 bytes[8];
	WriteLDouble(bytes, value);
	for (UIntOS i = 0; i < 8; i++)
	{
		buff[i] = bytes[littleEndian ? i : 7 - i];
	}
}

static Bool TestSample()
{
	const UInt8 data[] = {
		0x01, 0x05, 0x00, 0x00, 0xa0, 0x16, 0x09, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00, 0x01, 0x02, 0x00,
		0x00, 0x80, 0x02, 0x00, 0x00, 0x00, 0x07, 0x5b, 0x25, 0xc8, 0xdb, 0xb6, 0x28, 0x41, 0x60, 0x3c,
		0xa0, 0x1c, 0x4e, 0x4d, 0x29, 0x41, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xaf, 0x3d, 0x6f, 0x05,
		0x86, 0xbc, 0xe7, 0xb6, 0x28, 0x41, 0x0f, 0xa4, 0x36, 0x31, 0x4d, 0x4d, 0x29, 0x41, 0xff, 0xff,
		0xff, 0xff, 0xff, 0xff, 0xaf, 0x3d
	};
	Math::WKBReader reader(0);
	NN<Math::Geometry::Vector2D> vec;
	UIntOS sizeUsed = 0;
	if (!reader.ParseWKB(data, sizeof(data), sizeUsed).SetTo(vec))
		return false;
	Bool ok = false;
	if (sizeUsed == sizeof(data) && vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::Polyline && vec->GetSRID() == 2326)
	{
		NN<Math::Geometry::Polyline> polyline = NN<Math::Geometry::Polyline>::ConvertFrom(vec);
		NN<Math::Geometry::LineString> line;
		UIntOS count;
		UnsafeArray<Double> z;
		if (polyline->GetCount() == 1 && polyline->GetItem(0).SetTo(line) && line->GetSRID() == 2326 &&
			line->GetPointCount() == 2 && line->GetZList(count).SetTo(z))
		{
			ok = count == 2 && line->GetPoint(0) == Math::Coord2DDbl(809837.8909100004, 829095.0559100024) &&
				line->GetPoint(1) == Math::Coord2DDbl(809843.8682100008, 829094.5961200016) &&
				z[0] == 1.455191522836685e-11 && z[1] == z[0];
		}
	}
	vec.Delete();
	if (!ok)
		return false;
	for (UIntOS i = 0; i < sizeof(data); i++)
	{
		if (reader.ParseWKB(data, i, 0).SetTo(vec))
		{
			vec.Delete();
			return false;
		}
	}
	UInt8 nested[9 + sizeof(data)];
	nested[0] = 1;
	WriteLUInt32(&nested[1], 7);
	WriteLUInt32(&nested[5], 1);
	MemCopyNO(&nested[9], data, sizeof(data));
	Math::WKBReader nestedReader(4326);
	if (!nestedReader.ParseWKB(nested, sizeof(nested), sizeUsed).SetTo(vec))
		return false;
	ok = false;
	if (sizeUsed == sizeof(nested) && vec->GetSRID() == 4326 && vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::GeometryCollection)
	{
		NN<Math::Geometry::GeometryCollection> collection = NN<Math::Geometry::GeometryCollection>::ConvertFrom(vec);
		NN<Math::Geometry::Vector2D> child;
		NN<Math::Geometry::LineString> line;
		if (collection->GetCount() == 1 && collection->GetItem(0).SetTo(child) &&
			child->GetVectorType() == Math::Geometry::Vector2D::VectorType::Polyline && child->GetSRID() == 2326)
		{
			NN<Math::Geometry::Polyline> polyline = NN<Math::Geometry::Polyline>::ConvertFrom(child);
			ok = polyline->GetCount() == 1 && polyline->GetItem(0).SetTo(line) && line->GetSRID() == 2326;
		}
	}
	vec.Delete();
	return ok;
}

static Bool TestDimension(UInt32 dimension, Bool iso, Bool littleEndian, Bool point, Bool childSrid)
{
	UInt8 data[128];
	UIntOS pos = 0;
	UInt32 parentType = point ? 4 : 5;
	UInt32 childType = point ? 1 : 2;
	UInt32 dimType = iso ? dimension * 1000 : ((dimension & 1 ? 0x80000000U : 0) | (dimension & 2 ? 0x40000000U : 0));
	data[pos++] = littleEndian ? 1 : 0;
	WriteUInt(&data[pos], (parentType + (iso ? dimType : 0)) | (iso ? 0 : dimType) | 0x20000000U, littleEndian);
	pos += 4;
	WriteUInt(&data[pos], 2326, littleEndian);
	pos += 4;
	WriteUInt(&data[pos], 1, littleEndian);
	pos += 4;
	data[pos++] = littleEndian ? 1 : 0;
	WriteUInt(&data[pos], (childType + (iso ? dimType : 0)) | (iso ? 0 : dimType) | (childSrid ? 0x20000000U : 0), littleEndian);
	pos += 4;
	if (childSrid)
	{
		WriteUInt(&data[pos], 3857, littleEndian);
		pos += 4;
	}
	if (!point)
	{
		WriteUInt(&data[pos], 2, littleEndian);
		pos += 4;
	}
	UIntOS n = point ? 1 : 2;
	for (UIntOS i = 0; i < n; i++)
	{
		WriteDouble(&data[pos], 1.0 + (Double)i, littleEndian);
		WriteDouble(&data[pos + 8], 3.0 + (Double)i, littleEndian);
		pos += 16;
		if (dimension & 1)
		{
			WriteDouble(&data[pos], 5.0 + (Double)i, littleEndian);
			pos += 8;
		}
		if (dimension & 2)
		{
			WriteDouble(&data[pos], 7.0 + (Double)i, littleEndian);
			pos += 8;
		}
	}
	Math::WKBReader reader(4326);
	NN<Math::Geometry::Vector2D> vec;
	UIntOS sizeUsed = 0;
	if (!reader.ParseWKB(data, pos, sizeUsed).SetTo(vec))
		return false;
	Bool ok = sizeUsed == pos && vec->GetSRID() == 2326;
	if (ok && point && vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiPoint)
	{
		NN<Math::Geometry::MultiPoint> multi = NN<Math::Geometry::MultiPoint>::ConvertFrom(vec);
		NN<Math::Geometry::Point> child;
		ok = multi->GetCount() == 1 && multi->GetItem(0).SetTo(child) && child->GetSRID() == (childSrid ? 3857U : 2326U) &&
			child->GetCenter() == Math::Coord2DDbl(1, 3) && child->HasZ() == ((dimension & 1) != 0);
	}
	else if (ok && !point && vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::Polyline)
	{
		NN<Math::Geometry::Polyline> multi = NN<Math::Geometry::Polyline>::ConvertFrom(vec);
		NN<Math::Geometry::LineString> child;
		ok = multi->GetCount() == 1 && multi->GetItem(0).SetTo(child) && child->GetSRID() == (childSrid ? 3857U : 2326U) &&
			child->GetPointCount() == 2 && child->GetPoint(1) == Math::Coord2DDbl(2, 4) &&
			child->HasZ() == ((dimension & 1) != 0) && child->HasM() == ((dimension & 2) != 0);
		if (ok && (dimension & 1))
		{
			UIntOS count;
			UnsafeArray<Double> z;
			ok = child->GetZList(count).SetTo(z) && count == 2 && z[0] == 5 && z[1] == 6;
		}
		if (ok && (dimension & 2))
		{
			UIntOS count;
			UnsafeArray<Double> m;
			ok = child->GetMList(count).SetTo(m) && count == 2 && m[0] == 7 && m[1] == 8;
		}
	}
	else
	{
		ok = false;
	}
	vec.Delete();
	for (UIntOS i = 0; ok && i < pos; i++)
	{
		if (reader.ParseWKB(data, i, 0).SetTo(vec))
		{
			vec.Delete();
			ok = false;
		}
	}
	return ok;
}

static Bool TestMultiCurve()
{
	UInt8 data[160];
	UIntOS pos = 0;
	data[pos++] = 1;
	WriteLUInt32(&data[pos], 0xa000000b);
	pos += 4;
	WriteLUInt32(&data[pos], 2326);
	pos += 4;
	WriteLUInt32(&data[pos], 2);
	pos += 4;
	for (UIntOS i = 0; i < 2; i++)
	{
		if (i == 1)
		{
			data[pos++] = 1;
			WriteLUInt32(&data[pos], 0x80000009);
			pos += 4;
			WriteLUInt32(&data[pos], 1);
			pos += 4;
		}
		data[pos++] = 1;
		WriteLUInt32(&data[pos], 0x80000002);
		pos += 4;
		WriteLUInt32(&data[pos], 2);
		pos += 4;
		for (UIntOS j = 0; j < 2; j++)
		{
			WriteDouble(&data[pos], (Double)(i * 2 + j), true);
			WriteDouble(&data[pos + 8], 10.0, true);
			WriteDouble(&data[pos + 16], 20.0 + (Double)j, true);
			pos += 24;
		}
	}
	Math::WKBReader reader(0);
	NN<Math::Geometry::Vector2D> vec;
	UIntOS sizeUsed = 0;
	if (!reader.ParseWKB(data, pos, sizeUsed).SetTo(vec))
		return false;
	Bool ok = false;
	if (sizeUsed == pos && vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::MultiCurve && vec->GetSRID() == 2326)
	{
		NN<Math::Geometry::MultiCurve> multi = NN<Math::Geometry::MultiCurve>::ConvertFrom(vec);
		NN<Math::Geometry::Vector2D> first;
		NN<Math::Geometry::Vector2D> second;
		NN<Math::Geometry::LineString> line;
		if (multi->GetCount() == 2 && multi->GetItem(0).SetTo(first) && multi->GetItem(1).SetTo(second) &&
			first->GetVectorType() == Math::Geometry::Vector2D::VectorType::LineString &&
			second->GetVectorType() == Math::Geometry::Vector2D::VectorType::CompoundCurve)
		{
			NN<Math::Geometry::LineString> firstLine = NN<Math::Geometry::LineString>::ConvertFrom(first);
			NN<Math::Geometry::CompoundCurve> compound = NN<Math::Geometry::CompoundCurve>::ConvertFrom(second);
			UIntOS count;
			UnsafeArray<Double> z;
			ok = firstLine->GetSRID() == 2326 && firstLine->GetPoint(1) == Math::Coord2DDbl(1, 10) &&
				firstLine->GetZList(count).SetTo(z) && count == 2 && z[1] == 21 &&
				compound->GetSRID() == 2326 && compound->GetCount() == 1 &&
				compound->GetItem(0).SetTo(line) && line->GetSRID() == 2326 &&
				line->GetPoint(1) == Math::Coord2DDbl(3, 10);
		}
	}
	vec.Delete();
	return ok;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	if (!TestSample() || !TestMultiCurve())
		return 1;
	for (UInt32 dimension = 1; dimension <= 3; dimension++)
	{
		for (UIntOS flags = 0; flags < 16; flags++)
		{
			if (!TestDimension(dimension, (flags & 1) != 0, (flags & 2) != 0, (flags & 4) != 0, (flags & 8) != 0))
				return 1;
		}
	}
	return 0;
}
