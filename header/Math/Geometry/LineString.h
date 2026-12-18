#ifndef _SM_MATH_GEOMETRY_LINESTRING
#define _SM_MATH_GEOMETRY_LINESTRING
#include "Data/ArrayListA.hpp"
#include "Data/ArrayListNN.hpp"
#include "Math/Coord2DDbl.h"
#include "Math/Geometry/Vector2D.h"

namespace Math
{
	namespace Geometry
	{
		class Polyline;
		class Polygon;
		class LineString : public Vector2D
		{
		protected:
			UnsafeArray<Math::Coord2DDbl> pointArr;
			UIntOS nPoint;
			UnsafeArrayOpt<Double> zArr;
			UnsafeArrayOpt<Double> mArr;
		public:
			LineString(UInt32 srid, UIntOS nPoint, Bool hasZ, Bool hasM);
			LineString(UInt32 srid, UnsafeArray<const Math::Coord2DDbl> pointArr, UIntOS nPoint, UnsafeArrayOpt<Double> zArr, UnsafeArrayOpt<Double> mArr);
			virtual ~LineString();

			virtual VectorType GetVectorType() const;
			virtual Math::Coord2DDbl GetCenter() const;
			virtual NN<Math::Geometry::Vector2D> Clone() const;
			virtual Math::RectAreaDbl GetBounds() const;
			virtual Double CalBoundarySqrDistance(Math::Coord2DDbl pt, OutParam<Math::Coord2DDbl> nearPt) const;
			virtual Double CalArea() const;
			virtual Bool JoinVector(NN<const Math::Geometry::Vector2D> vec);
			virtual Bool HasZ() const;
			virtual Bool HasM() const;
			virtual Bool GetZBounds(OutParam<Double> min, OutParam<Double> max) const;
			virtual Bool GetMBounds(OutParam<Double> min, OutParam<Double> max) const;
			virtual void Convert(NN<Math::CoordinateConverter> converter);
			virtual Bool Equals(NN<const Vector2D> vec, Bool sameTypeOnly, Bool nearlyVal, Bool no3DGeometry) const;
			virtual UIntOS GetCoordinates(NN<Data::ArrayListA<Math::Coord2DDbl>> coordList) const;
			virtual Bool InsideOrTouch(Math::Coord2DDbl coord) const;
			virtual void SwapXY();
			virtual void MultiplyCoordinatesXY(Double v);
			virtual UIntOS GetPointCount() const;
			virtual Bool HasArea() const;
			virtual UIntOS CalcHIntersacts(Double y, NN<Data::ArrayListNative<Double>> xList) const;
			virtual Math::Coord2DDbl GetDisplayCenter() const;
			virtual Bool IsValid() const;

			UnsafeArray<Math::Coord2DDbl> GetPointList(OutParam<UIntOS> nPoint) { nPoint.Set(this->nPoint); return this->pointArr; }
			UnsafeArray<const Math::Coord2DDbl> GetPointListRead(OutParam<UIntOS> nPoint) const { nPoint.Set(this->nPoint); return this->pointArr; }
			Math::Coord2DDbl GetPoint(UIntOS index) const;
			Double CalcHLength() const;
			Double Calc3DLength() const;
			void Reverse();
			void GetNearEnd(Math::Coord2DDbl coord, OutParam<Math::Coord2DDbl> nearEndPt, OptOut<Double> nearEndZ) const;

			UnsafeArrayOpt<Double> GetZList(OutParam<UIntOS> nPoint) const { nPoint.Set(this->nPoint); return this->zArr; }
			UnsafeArrayOpt<Double> GetMList(OutParam<UIntOS> nPoint) const { nPoint.Set(this->nPoint); return this->mArr; }
			Optional<Math::Geometry::LineString> SplitByPoint(Math::Coord2DDbl pt);
			IntOS GetPointNo(Math::Coord2DDbl pt, OptOut<Bool> isPoint, OptOut<Math::Coord2DDbl> calPt, OptOut<Double> calZ, OptOut<Double> calM);

			Optional<Math::Geometry::Polygon> CreatePolygonByDist(Double dist) const;
			NN<Math::Geometry::Polyline> CreatePolyline() const;
			static Optional<Math::Geometry::LineString> JoinLines(NN<Data::ArrayListNN<LineString>> lines);
		};
	}
}
#endif
