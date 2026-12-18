#include "Stdafx.h"
#include "Data/ArrayListA.hpp"
#include "Core/ByteTool_C.h"
#include "Math/WKBReader.h"
#include "Math/Geometry/CircularString.h"
#include "Math/Geometry/CurvePolygon.h"
#include "Math/Geometry/CompoundCurve.h"
#include "Math/Geometry/GeometryCollection.h"
#include "Math/Geometry/LineString.h"
#include "Math/Geometry/MultiCurve.h"
#include "Math/Geometry/MultiPoint.h"
#include "Math/Geometry/MultiPolygon.h"
#include "Math/Geometry/MultiSurface.h"
#include "Math/Geometry/PointZ.h"
#include "Math/Geometry/Polyline.h"
#include "Math/Geometry/Polygon.h"

#include "Text/StringBuilderUTF8.h"
#include <stdio.h>

Double Math::WKBReader::NDRReadDouble(const UInt8 *buff)
{
	return ReadLDouble(buff);
}

UInt32 Math::WKBReader::NDRReadUInt32(const UInt8 *buff)
{
	return ReadLUInt32(buff);
}

Double Math::WKBReader::XDRReadDouble(const UInt8 *buff)
{
	return ReadMDouble(buff);
}

UInt32 Math::WKBReader::XDRReadUInt32(const UInt8 *buff)
{
	return ReadMUInt32(buff);
}

Math::WKBReader::WKBReader(UInt32 srid)
{
	this->srid = srid;
}

Math::WKBReader::~WKBReader()
{

}

Optional<Math::Geometry::Vector2D> Math::WKBReader::ParseWKB(UnsafeArray<const UInt8> wkb, UIntOS wkbLen, OptOut<UIntOS> sizeUsed)
{
	if (wkbLen < 5)
	{
		return nullptr;
	}
	UInt8 byteOrder = wkb[0];
	FReadDouble readDouble;
	FReadUInt32 readUInt32;
	if (byteOrder == 1)
	{
		readDouble = NDRReadDouble;
		readUInt32 = NDRReadUInt32;
	}
	else
	{
		readDouble = XDRReadDouble;
		readUInt32 = XDRReadUInt32;
	}
	UIntOS ofst = 5;
	UInt32 geomType = readUInt32(&wkb[1]);
	UInt32 srid = this->srid;
	if (geomType & 0x20000000)
	{
		if (wkbLen - ofst < 4)
			return nullptr;
		geomType = geomType & 0xDFFFFFFF;
		srid = readUInt32(&wkb[ofst]);
		ofst += 4;
	}
	Math::WKBReader childReader(srid);
/*
	0x80000000 = Z
	0x40000000 = M

#define WKB_POINT_TYPE 1
#define WKB_LINESTRING_TYPE 2
#define WKB_POLYGON_TYPE 3
#define WKB_MULTIPOINT_TYPE 4
#define WKB_MULTILINESTRING_TYPE 5
#define WKB_MULTIPOLYGON_TYPE 6
#define WKB_GEOMETRYCOLLECTION_TYPE 7
#define WKB_CIRCULARSTRING_TYPE 8
#define WKB_COMPOUNDCURVE_TYPE 9
#define WKB_CURVEPOLYGON_TYPE 10
#define WKB_MULTICURVE_TYPE 11
#define WKB_MULTISURFACE_TYPE 12
#define WKB_CURVE_TYPE 13
#define WKB_SURFACE_TYPE 14
#define WKB_POLYHEDRALSURFACE_TYPE 15
#define WKB_TIN_TYPE 16
#define WKB_TRIANGLE_TYPE 17
*/
	switch (geomType)
	{
	case 1: //Point
		if (wkbLen < ofst + 16)
			return nullptr;
		else
		{
			NN<Math::Geometry::Point> pt;
			NEW_CLASSNN(pt, Math::Geometry::Point(srid, readDouble(&wkb[ofst]), readDouble(&wkb[ofst + 8])));
			sizeUsed.Set(ofst + 16);
			return pt;
		}
	case 1001: //PointZ
	case 0x80000001:
		if (wkbLen < ofst + 24)
			return nullptr;
		else
		{
			NN<Math::Geometry::PointZ> pt;
			NEW_CLASSNN(pt, Math::Geometry::PointZ(srid, readDouble(&wkb[ofst]), readDouble(&wkb[ofst + 8]), readDouble(&wkb[ofst + 16])));
			sizeUsed.Set(ofst + 24);
			return pt;
		}
	case 2001: //PointM
	case 0x40000001:
		if (wkbLen < ofst + 24)
			return nullptr;
		else
		{
			NN<Math::Geometry::Point> pt;
			NEW_CLASSNN(pt, Math::Geometry::Point(srid, readDouble(&wkb[ofst]), readDouble(&wkb[ofst + 8])));
			sizeUsed.Set(ofst + 24);
			return pt;
		}
	case 3001: //PointZM
	case 0xC0000001:
		if (wkbLen < ofst + 32)
			return nullptr;
		else
		{
			NN<Math::Geometry::PointZ> pt;
			NEW_CLASSNN(pt, Math::Geometry::PointZ(srid, readDouble(&wkb[ofst]), readDouble(&wkb[ofst + 8]), readDouble(&wkb[ofst + 16])));
			sizeUsed.Set(ofst + 32);
			return pt;
		}
	case 2: //LineString
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 numPoints = readUInt32(&wkb[ofst]);
			ofst += 4;
			if (numPoints < 2 || numPoints > (wkbLen - ofst) / 16)
				return nullptr;
			NN<Math::Geometry::LineString> pl;
			UIntOS i;
			NEW_CLASSNN(pl, Math::Geometry::LineString(srid, numPoints, false, false));
			UnsafeArray<Math::Coord2DDbl> points = pl->GetPointList(i);
			i = 0;
			while (i < numPoints)
			{
				points[i] = Math::Coord2DDbl(readDouble(&wkb[ofst + 0]), readDouble(&wkb[ofst + 8]));
				ofst += 16;
				i++;
			}
			sizeUsed.Set(ofst);
			return pl;
		}
	case 1002: //LineStringZ
	case 0x80000002:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 numPoints = readUInt32(&wkb[ofst]);
			ofst += 4;
			if (numPoints < 2 || numPoints > (wkbLen - ofst) / 24)
				return nullptr;
			NN<Math::Geometry::LineString> pl;
			UIntOS i;
			NEW_CLASSNN(pl, Math::Geometry::LineString(srid, numPoints, true, false));
			UnsafeArray<Math::Coord2DDbl> points = pl->GetPointList(i);
			UnsafeArray<Double> zArr;
			if (pl->GetZList(i).SetTo(zArr))
			{
				i = 0;
				while (i < numPoints)
				{
					points[i] = Math::Coord2DDbl(readDouble(&wkb[ofst + 0]), readDouble(&wkb[ofst + 8]));
					zArr[i] = readDouble(&wkb[ofst + 16]);
					ofst += 24;
					i++;
				}
				sizeUsed.Set(ofst);
				return pl;
			}
			else
			{
				pl.Delete();
				return nullptr;
			}
		}
	case 2002: //LineStringM
	case 0x40000002:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 numPoints = readUInt32(&wkb[ofst]);
			ofst += 4;
			if (numPoints < 2 || numPoints > (wkbLen - ofst) / 24)
				return nullptr;
			NN<Math::Geometry::LineString> pl;
			UIntOS i;
			NEW_CLASSNN(pl, Math::Geometry::LineString(srid, numPoints, false, true));
			UnsafeArray<Math::Coord2DDbl> points = pl->GetPointList(i);
			UnsafeArray<Double> mArr;
			if (pl->GetMList(i).SetTo(mArr))
			{
				i = 0;
				while (i < numPoints)
				{
					points[i] = Math::Coord2DDbl(readDouble(&wkb[ofst + 0]), readDouble(&wkb[ofst + 8]));
					mArr[i] = readDouble(&wkb[ofst + 16]);
					ofst += 24;
					i++;
				}
				sizeUsed.Set(ofst);
				return pl;
			}
			else
			{
				pl.Delete();
				return nullptr;
			}
		}
	case 3002: //LineStringZM
	case 0xC0000002:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 numPoints = readUInt32(&wkb[ofst]);
			ofst += 4;
			if (numPoints < 2 || numPoints > (wkbLen - ofst) / 32)
				return nullptr;
			NN<Math::Geometry::LineString> pl;
			UIntOS i;
			NEW_CLASSNN(pl, Math::Geometry::LineString(srid, numPoints, true, true));
			UnsafeArray<Math::Coord2DDbl> points = pl->GetPointList(i);
			UnsafeArray<Double> zArr;
			UnsafeArray<Double> mArr;
			if (pl->GetZList(i).SetTo(zArr) && pl->GetMList(i).SetTo(mArr))
			{
				i = 0;
				while (i < numPoints)
				{
					points[i] = Math::Coord2DDbl(readDouble(&wkb[ofst + 0]), readDouble(&wkb[ofst + 8]));
					zArr[i] = readDouble(&wkb[ofst + 16]);
					mArr[i] = readDouble(&wkb[ofst + 24]);
					ofst += 32;
					i++;
				}
				sizeUsed.Set(ofst);
				return pl;
			}
			else
			{
				pl.Delete();
				return nullptr;
			}
		}
	case 3: //Polygon
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 numParts = readUInt32(&wkb[ofst]);
			ofst += 4;
			UIntOS i;
			UIntOS j;
			if (numParts < 1)
			{
				return nullptr;
			}
			NN<Math::Geometry::Polygon> pg;
			NEW_CLASSNN(pg, Math::Geometry::Polygon(srid));
			i = 0;
			while (i < numParts)
			{
				if (ofst + 4 > wkbLen)
				{
					pg.Delete();
					return nullptr;
				}
				UInt32 numPoints = readUInt32(&wkb[ofst]);
				ofst += 4;
				if (ofst + numPoints * 16 > wkbLen)
				{
					pg.Delete();
					return nullptr;
				}
				UIntOS tmp;
				NN<Math::Geometry::LinearRing> lr;
				NEW_CLASSNN(lr, Math::Geometry::LinearRing(srid, numPoints, false, false));
				UnsafeArray<Math::Coord2DDbl> points = lr->GetPointList(tmp);
				j = 0;
				while (j < numPoints)
				{
					points[j] = Math::Coord2DDbl(readDouble(&wkb[ofst]), readDouble(&wkb[ofst + 8]));
					ofst += 16;
					j++;
				}
				pg->AddGeometry(lr);
				i++;
			}
			sizeUsed.Set(ofst);
			return pg;
		}
	case 1003: //PolygonZ
	case 0x80000003:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 numParts = readUInt32(&wkb[ofst]);
			ofst += 4;
			UIntOS i;
			UIntOS j;
			if (numParts < 1)
			{
				return nullptr;
			}
			NN<Math::Geometry::Polygon> pg;
			NEW_CLASSNN(pg, Math::Geometry::Polygon(srid));
			i = 0;
			while (i < numParts)
			{
				if (ofst + 4 > wkbLen)
				{
					pg.Delete();
					return nullptr;
				}
				UInt32 numPoints = readUInt32(&wkb[ofst]);
				ofst += 4;
				if (ofst + numPoints * 24 > wkbLen)
				{
					pg.Delete();
					return nullptr;
				}
				UIntOS tmp;
				NN<Math::Geometry::LinearRing> lr;
				NEW_CLASSNN(lr, Math::Geometry::LinearRing(srid, numPoints, true, false));
				UnsafeArray<Math::Coord2DDbl> points = lr->GetPointList(tmp);
				UnsafeArray<Double> zList;
				if (lr->GetZList(tmp).SetTo(zList))
				{
					j = 0;
					while (j < numPoints)
					{
						points[j] = Math::Coord2DDbl(readDouble(&wkb[ofst]), readDouble(&wkb[ofst + 8]));
						zList[j] = readDouble(&wkb[ofst + 16]);
						ofst += 24;
						j++;
					}
					pg->AddGeometry(lr);
				}
				else
				{
					lr.Delete();
				}
				i++;
			}
			sizeUsed.Set(ofst);
			return pg;
		}
	case 2003: //PolygonM
	case 0x40000003:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 numParts = readUInt32(&wkb[ofst]);
			ofst += 4;
			UIntOS i;
			UIntOS j;
			if (numParts < 1)
			{
				return nullptr;
			}
			NN<Math::Geometry::Polygon> pg;
			NEW_CLASSNN(pg, Math::Geometry::Polygon(srid));
			i = 0;
			while (i < numParts)
			{
				if (ofst + 4 > wkbLen)
				{
					pg.Delete();
					return nullptr;
				}
				UInt32 numPoints = readUInt32(&wkb[ofst]);
				ofst += 4;
				if (ofst + numPoints * 24 > wkbLen)
				{
					pg.Delete();
					return nullptr;
				}
				UIntOS tmp;
				NN<Math::Geometry::LinearRing> lr;
				NEW_CLASSNN(lr, Math::Geometry::LinearRing(srid, numPoints, false, true));
				UnsafeArray<Math::Coord2DDbl> points = lr->GetPointList(tmp);
				UnsafeArray<Double> mList;
				if (lr->GetMList(tmp).SetTo(mList))
				{
					j = 0;
					while (j < numPoints)
					{
						points[j] = Math::Coord2DDbl(readDouble(&wkb[ofst]), readDouble(&wkb[ofst + 8]));
						mList[j] = readDouble(&wkb[ofst + 16]);
						ofst += 24;
						j++;
					}
					pg->AddGeometry(lr);
				}
				else
				{
					lr.Delete();
				}
				i++;
			}
			sizeUsed.Set(ofst);
			return pg;
		}
	case 3003: //PolygonZM
	case 0xC0000003:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 numParts = readUInt32(&wkb[ofst]);
			ofst += 4;
			UIntOS i;
			UIntOS j;
			if (numParts < 1)
			{
				return nullptr;
			}
			NN<Math::Geometry::Polygon> pg;
			NEW_CLASSNN(pg, Math::Geometry::Polygon(srid));
			i = 0;
			while (i < numParts)
			{
				if (ofst + 4 > wkbLen)
				{
					pg.Delete();
					return nullptr;
				}
				UInt32 numPoints = readUInt32(&wkb[ofst]);
				ofst += 4;
				if (ofst + numPoints * 32 > wkbLen)
				{
					pg.Delete();
					return nullptr;
				}
				UIntOS tmp;
				NN<Math::Geometry::LinearRing> lr;
				NEW_CLASSNN(lr, Math::Geometry::LinearRing(srid, numPoints, true, true))
				UnsafeArray<Math::Coord2DDbl> points = lr->GetPointList(tmp);
				UnsafeArray<Double> zList;
				UnsafeArray<Double> mList;
				if (lr->GetZList(tmp).SetTo(zList) && lr->GetMList(tmp).SetTo(mList))
				{
					j = 0;
					while (j < numPoints)
					{
						points[j] = Math::Coord2DDbl(readDouble(&wkb[ofst]), readDouble(&wkb[ofst + 8]));
						zList[j] = readDouble(&wkb[ofst + 16]);
						mList[j] = readDouble(&wkb[ofst + 24]);
						ofst += 32;
						j++;
					}
					pg->AddGeometry(lr);
				}
				else
				{
					lr.Delete();
				}
				i++;
			}
			sizeUsed.Set(ofst);
			return pg;
		}
	case 4: //MultiPoint
	case 1004: //MultiPointZ
	case 2004: //MultiPointM
	case 3004: //MultiPointZM
	case 0x80000004:
	case 0x40000004:
	case 0xC0000004:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 nPoint = readUInt32(&wkb[ofst]);
			ofst += 4;
			UIntOS thisSize;
			UIntOS i;
			NN<Math::Geometry::Vector2D> vec;
			NN<Math::Geometry::MultiPoint> mpt;
			NEW_CLASSNN(mpt, Math::Geometry::MultiPoint(srid));
			i = 0;
			while (i < nPoint)
			{
				if (!childReader.ParseWKB(&wkb[ofst], wkbLen - ofst, thisSize).SetTo(vec))
				{
					mpt.Delete();
					return nullptr;
				}
				else if (vec->GetVectorType() != Math::Geometry::Vector2D::VectorType::Point)
				{
					printf("WKBMultipoint: wrong type: %d\r\n", (Int32)vec->GetVectorType());
					vec.Delete();
					mpt.Delete();
					return nullptr;
				}
				else
				{
					mpt->AddGeometry(NN<Math::Geometry::Point>::ConvertFrom(vec));
					ofst += thisSize;
				}
				i++;
			}
			sizeUsed.Set(ofst);
			return mpt;
		}
	case 5: //MultiLineString
	case 1005: //MultiLineStringZ
	case 2005: //MultiLineStringM
	case 3005: //MultiLineStringZM
	case 0x80000005:
	case 0x40000005:
	case 0xC0000005:
		{
			if (wkbLen < ofst + 4)
				return nullptr;
			else
			{
				UInt32 nLine = readUInt32(&wkb[ofst]);
				ofst += 4;
				UIntOS thisSize;
				UIntOS i;
				NN<Math::Geometry::Vector2D> vec;
				NN<Math::Geometry::Polyline> pl;
				NEW_CLASSNN(pl, Math::Geometry::Polyline(srid));
				i = 0;
				while (i < nLine)
				{
					if (!childReader.ParseWKB(&wkb[ofst], wkbLen - ofst, thisSize).SetTo(vec))
					{
						pl.Delete();
						return nullptr;
					}
					else if (vec->GetVectorType() != Math::Geometry::Vector2D::VectorType::LineString)
					{
						printf("WKBMultiLineString: wrong type: %d\r\n", (Int32)vec->GetVectorType());
						vec.Delete();
						pl.Delete();
						return nullptr;
					}
					else
					{
						pl->AddGeometry(NN<Math::Geometry::LineString>::ConvertFrom(vec));
						ofst += thisSize;
					}
					i++;
				}
				sizeUsed.Set(ofst);
				return pl;
			}
		}
	case 6: //MultiPolygon
	case 1006: //MultiPolygonZ
	case 2006: //MultiPolygonM
	case 3006: //MultiPolygonZM
	case 0x80000006:
	case 0x40000006:
	case 0xC0000006:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 nPolygon = readUInt32(&wkb[ofst]);
			ofst += 4;
			UIntOS thisSize;
			UIntOS i;
			NN<Math::Geometry::Vector2D> vec;
			NN<Math::Geometry::MultiPolygon> mpg;
/*			Bool hasZ;
			Bool hasM;
			if (geomType & 0xC0000000)
			{
				hasZ = (geomType & 0x80000000) != 0;
				hasM = (geomType & 0x40000000) != 0;
			}
			else
			{
				UInt32 t = geomType / 1000;
				hasZ = (t & 1) != 0;
				hasM = (t & 2) != 0;
			}*/
			NEW_CLASSNN(mpg, Math::Geometry::MultiPolygon(srid));
			i = 0;
			while (i < nPolygon)
			{
				if (!childReader.ParseWKB(&wkb[ofst], wkbLen - ofst, thisSize).SetTo(vec))
				{
					mpg.Delete();
					return nullptr;
				}
				else if (vec->GetVectorType() != Math::Geometry::Vector2D::VectorType::Polygon)
				{
					printf("WKBMultipolygon: wrong type: %d\r\n", (Int32)vec->GetVectorType());
					vec.Delete();
					mpg.Delete();
					return nullptr;
				}
				else
				{
					mpg->AddGeometry(NN<Math::Geometry::Polygon>::ConvertFrom(vec));
					ofst += thisSize;
				}
				i++;
			}
			sizeUsed.Set(ofst);
			return mpg;
		}
	case 7: //GeometryCollection
	case 1007: //GeometryCollectionZ
	case 2007: //GeometryCollectionM
	case 3007: //GeometryCollectionZM
	case 0x80000007:
	case 0x40000007:
	case 0xC0000007:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 nGeometry = readUInt32(&wkb[ofst]);
			ofst += 4;
			UIntOS thisSize;
			UIntOS i;
			NN<Math::Geometry::Vector2D> vec;
			NN<Math::Geometry::GeometryCollection> mpg;
/*			Bool hasZ;
			Bool hasM;
			if (geomType & 0xC0000000)
			{
				hasZ = (geomType & 0x80000000) != 0;
				hasM = (geomType & 0x40000000) != 0;
			}
			else
			{
				UInt32 t = geomType / 1000;
				hasZ = (t & 1) != 0;
				hasM = (t & 2) != 0;
			}*/
			NEW_CLASSNN(mpg, Math::Geometry::GeometryCollection(srid));
			i = 0;
			while (i < nGeometry)
			{
				if (!childReader.ParseWKB(&wkb[ofst], wkbLen - ofst, thisSize).SetTo(vec))
				{
					mpg.Delete();
					return nullptr;
				}
				else
				{
					mpg->AddGeometry(vec);
					ofst += thisSize;
				}
				i++;
			}
			sizeUsed.Set(ofst);
			return mpg;
		}
	case 8: //CircularString
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 numPoints = readUInt32(&wkb[ofst]);
			ofst += 4;
			if (numPoints < 2 || (ofst + numPoints * 16 > wkbLen))
				return nullptr;
			NN<Math::Geometry::CircularString> pl;
			UIntOS i;
			NEW_CLASSNN(pl, Math::Geometry::CircularString(srid, numPoints, false, false));
			UnsafeArray<Math::Coord2DDbl> points = pl->GetPointList(i);
			i = 0;
			while (i < numPoints)
			{
				points[i] = Math::Coord2DDbl(readDouble(&wkb[ofst + 0]), readDouble(&wkb[ofst + 8]));
				ofst += 16;
				i++;
			}
			sizeUsed.Set(ofst);
			return pl;
		}
	case 1008: //CircularStringZ
	case 0x80000008:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 numPoints = readUInt32(&wkb[ofst]);
			ofst += 4;
			if (numPoints < 2 || (ofst + numPoints * 24 > wkbLen))
				return nullptr;
			NN<Math::Geometry::CircularString> pl;
			UIntOS i;
			NEW_CLASSNN(pl, Math::Geometry::CircularString(srid, numPoints, true, false));
			UnsafeArray<Math::Coord2DDbl> points = pl->GetPointList(i);
			UnsafeArray<Double> zArr;
			if (pl->GetZList(i).SetTo(zArr))
			{
				i = 0;
				while (i < numPoints)
				{
					points[i] = Math::Coord2DDbl(readDouble(&wkb[ofst + 0]), readDouble(&wkb[ofst + 8]));
					zArr[i] = readDouble(&wkb[ofst + 16]);
					ofst += 24;
					i++;
				}
				sizeUsed.Set(ofst);
				return pl;
			}
			else
			{
				pl.Delete();
				return nullptr;
			}
		}
	case 2008: //CircularStringM
	case 0x40000008:
		if (wkbLen < 9)
			return nullptr;
		else
		{
			UInt32 numPoints = readUInt32(&wkb[ofst]);
			ofst += 4;
			if (numPoints < 2 || (ofst + numPoints * 24 > wkbLen))
				return nullptr;
			NN<Math::Geometry::CircularString> pl;
			UIntOS i;
			NEW_CLASSNN(pl, Math::Geometry::CircularString(srid, numPoints, false, true));
			UnsafeArray<Math::Coord2DDbl> points = pl->GetPointList(i);
			UnsafeArray<Double> mArr;
			if (pl->GetMList(i).SetTo(mArr))
			{
				i = 0;
				while (i < numPoints)
				{
					points[i] = Math::Coord2DDbl(readDouble(&wkb[ofst + 0]), readDouble(&wkb[ofst + 8]));
					mArr[i] = readDouble(&wkb[ofst + 16]);
					ofst += 24;
					i++;
				}
				sizeUsed.Set(ofst);
				return pl;
			}
			else
			{
				pl.Delete();
				return nullptr;
			}
		}
	case 3008: //CircularStringZM
	case 0xC0000008:
		if (wkbLen < 9)
			return nullptr;
		else
		{
			UInt32 numPoints = readUInt32(&wkb[ofst]);
			ofst += 4;
			if (numPoints < 2 || (ofst + numPoints * 32 > wkbLen))
				return nullptr;
			NN<Math::Geometry::CircularString> pl;
			UIntOS i;
			NEW_CLASSNN(pl, Math::Geometry::CircularString(srid, numPoints, true, true));
			UnsafeArray<Math::Coord2DDbl> points = pl->GetPointList(i);
			UnsafeArray<Double> zArr;
			UnsafeArray<Double> mArr;
			if (pl->GetZList(i).SetTo(zArr) && pl->GetMList(i).SetTo(mArr))
			{
				i = 0;
				while (i < numPoints)
				{
					points[i] = Math::Coord2DDbl(readDouble(&wkb[ofst + 0]), readDouble(&wkb[ofst + 8]));
					zArr[i] = readDouble(&wkb[ofst + 16]);
					mArr[i] = readDouble(&wkb[ofst + 24]);
					ofst += 32;
					i++;
				}
				sizeUsed.Set(ofst);
				return pl;
			}
			else
			{
				pl.Delete();
				return nullptr;
			}
		}
	case 9: //CompoundCurve
	case 1009: //CompoundCurveZ
	case 2009: //CompoundCurveM
	case 3009: //CompoundCurveZM
	case 0x80000009:
	case 0x40000009:
	case 0xC0000009:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 nPolyline = readUInt32(&wkb[ofst]);
			ofst += 4;
			UIntOS thisSize;
			UIntOS i;
			NN<Math::Geometry::Vector2D> vec;
			NN<Math::Geometry::CompoundCurve> cpl;
/*			Bool hasZ;
			Bool hasM;
			if (geomType & 0xC0000000)
			{
				hasZ = (geomType & 0x80000000) != 0;
				hasM = (geomType & 0x40000000) != 0;
			}
			else
			{
				UInt32 t = geomType / 1000;
				hasZ = (t & 1) != 0;
				hasM = (t & 2) != 0;
			}*/
			NEW_CLASSNN(cpl, Math::Geometry::CompoundCurve(srid));
			i = 0;
			while (i < nPolyline)
			{
				if (!childReader.ParseWKB(&wkb[ofst], wkbLen - ofst, thisSize).SetTo(vec))
				{
					cpl.Delete();
					return nullptr;
				}
				else
				{
					Math::Geometry::Vector2D::VectorType t = vec->GetVectorType();
					if (t == Math::Geometry::Vector2D::VectorType::CircularString || t == Math::Geometry::Vector2D::VectorType::LineString)
					{
						cpl->AddGeometry(NN<Math::Geometry::LineString>::ConvertFrom(vec));
						ofst += thisSize;
					}
					else
					{
						printf("WKBCurvePolyline: wrong type: %d\r\n", (Int32)vec->GetVectorType());
						vec.Delete();
						cpl.Delete();
						return nullptr;
					}
				}
				i++;
			}
			sizeUsed.Set(ofst);
			return cpl;
		}
	case 10: //CurvePolygon
	case 1010: //CurvePolygonZ
	case 2010: //CurvePolygonM
	case 3010: //CurvePolygonZM
	case 0x8000000A:
	case 0x4000000A:
	case 0xC000000A:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 nCPolyline = readUInt32(&wkb[ofst]);
			ofst += 4;
			UIntOS thisSize;
			UIntOS i;
			NN<Math::Geometry::Vector2D> vec;
			NN<Math::Geometry::CurvePolygon> cpg;
/*			Bool hasZ;
			Bool hasM;
			if (geomType & 0xC0000000)
			{
				hasZ = (geomType & 0x80000000) != 0;
				hasM = (geomType & 0x40000000) != 0;
			}
			else
			{
				UInt32 t = geomType / 1000;
				hasZ = (t & 1) != 0;
				hasM = (t & 2) != 0;
			}*/
			NEW_CLASSNN(cpg, Math::Geometry::CurvePolygon(srid));
			i = 0;
			while (i < nCPolyline)
			{
				if (!childReader.ParseWKB(&wkb[ofst], wkbLen - ofst, thisSize).SetTo(vec))
				{
					cpg.Delete();
					return nullptr;
				}
				else
				{
					Math::Geometry::Vector2D::VectorType t = vec->GetVectorType();
					if (t == Math::Geometry::Vector2D::VectorType::CircularString || t == Math::Geometry::Vector2D::VectorType::CompoundCurve || t == Math::Geometry::Vector2D::VectorType::LineString)
					{
						cpg->AddGeometry(vec);
						ofst += thisSize;
					}
					else
					{
						printf("WKBCurvePolygon: wrong type: %d\r\n", (Int32)vec->GetVectorType());
						vec.Delete();
						cpg.Delete();
						return nullptr;
					}
				}
				i++;
			}
			sizeUsed.Set(ofst);
			return cpg;
		}
	case 11: //MultiCurve
	case 1011: //MultiCurveZ
	case 2011: //MultiCurveM
	case 3011: //MultiCurveZM
	case 0x8000000B:
	case 0x4000000B:
	case 0xC000000B:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 nCurve = readUInt32(&wkb[ofst]);
			ofst += 4;
			UIntOS thisSize;
			UIntOS i;
			NN<Math::Geometry::Vector2D> vec;
			NN<Math::Geometry::MultiCurve> mc;
/*			Bool hasZ;
			Bool hasM;
			if (geomType & 0xC0000000)
			{
				hasZ = (geomType & 0x80000000) != 0;
				hasM = (geomType & 0x40000000) != 0;
			}
			else
			{
				UInt32 t = geomType / 1000;
				hasZ = (t & 1) != 0;
				hasM = (t & 2) != 0;
			}*/
			NEW_CLASSNN(mc, Math::Geometry::MultiCurve(srid));
			i = 0;
			while (i < nCurve)
			{
				if (!childReader.ParseWKB(&wkb[ofst], wkbLen - ofst, thisSize).SetTo(vec))
				{
					mc.Delete();
					return nullptr;
				}
				else
				{
					Math::Geometry::Vector2D::VectorType t = vec->GetVectorType();
					if (t == Math::Geometry::Vector2D::VectorType::CompoundCurve || t == Math::Geometry::Vector2D::VectorType::LineString)
					{
						mc->AddGeometry(vec);
						ofst += thisSize;
					}
					else
					{
						printf("WKBMultiCurve: wrong type: %d\r\n", (Int32)vec->GetVectorType());
						vec.Delete();
						mc.Delete();
						return nullptr;
					}
				}
				i++;
			}
			sizeUsed.Set(ofst);
			return mc;
		}
	case 12: //MultiSurface
	case 1012: //MultiSurfaceZ
	case 2012: //MultiSurfaceM
	case 3012: //MultiSurfaceZM
	case 0x8000000C:
	case 0x4000000C:
	case 0xC000000C:
		if (wkbLen < ofst + 4)
			return nullptr;
		else
		{
			UInt32 nCPolyline = readUInt32(&wkb[ofst]);
			ofst += 4;
			UIntOS thisSize;
			UIntOS i;
			NN<Math::Geometry::Vector2D> vec;
			NN<Math::Geometry::MultiSurface> cpg;
/*			Bool hasZ;
			Bool hasM;
			if (geomType & 0xC0000000)
			{
				hasZ = (geomType & 0x80000000) != 0;
				hasM = (geomType & 0x40000000) != 0;
			}
			else
			{
				UInt32 t = geomType / 1000;
				hasZ = (t & 1) != 0;
				hasM = (t & 2) != 0;
			}*/
			NEW_CLASSNN(cpg, Math::Geometry::MultiSurface(srid));
			i = 0;
			while (i < nCPolyline)
			{
				if (!childReader.ParseWKB(&wkb[ofst], wkbLen - ofst, thisSize).SetTo(vec))
				{
					cpg.Delete();
					return nullptr;
				}
				else
				{
					Math::Geometry::Vector2D::VectorType t = vec->GetVectorType();
					if (t == Math::Geometry::Vector2D::VectorType::CurvePolygon || t == Math::Geometry::Vector2D::VectorType::Polygon)
					{
						cpg->AddGeometry(vec);
						ofst += thisSize;
					}
					else
					{
						printf("WKBMultiSurface: wrong type: %d\r\n", (Int32)vec->GetVectorType());
						vec.Delete();
						cpg.Delete();
						return nullptr;
					}
				}
				i++;
			}
			sizeUsed.Set(ofst);
			return cpg;
		}
	default:
		{
			Text::StringBuilderUTF8 sb;
			sb.AppendHexBuff(wkb, wkbLen, ' ', Text::LineBreakType::CRLF);
			printf("WKBReader: Unsupported type: %d\r\n%s\r\n", geomType, sb.ToPtr());
		}
		break;
	}
	return nullptr;
}
