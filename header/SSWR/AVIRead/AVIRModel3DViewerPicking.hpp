#ifndef _SM_SSWR_AVIREAD_AVIRMODEL3DVIEWERPICKING
#define _SM_SSWR_AVIREAD_AVIRMODEL3DVIEWERPICKING
#include "Math/Coord2DDbl.h"
#include "Math/Vector3D.h"

namespace SSWR
{
	namespace AVIRead
	{
		class AVIRModel3DViewerPicking
		{
		public:
			static Bool ScreenTriangle(Math::Coord2DDbl pos, UnsafeArray<const Math::Coord2DDbl> points, const Math::Vector3D &pt1, const Math::Vector3D &pt2, const Math::Vector3D &pt3, OutParam<Math::Vector3D> result)
			{
				Double ax = points[1].x - points[0].x;
				Double ay = points[1].y - points[0].y;
				Double bx = points[2].x - points[0].x;
				Double by = points[2].y - points[0].y;
				Double det = ax * by - ay * bx;
				if (!(Math_Abs(det) >= 1e-20))
					return false;
				Double px = pos.x - points[0].x;
				Double py = pos.y - points[0].y;
				Double u = (px * by - py * bx) / det;
				Double v = (ax * py - ay * px) / det;
				if (!(u >= 0 && v >= 0 && u + v <= 1))
					return false;
				result.Set(pt1 + (pt2 - pt1) * u + (pt3 - pt1) * v);
				return true;
			}

			static Bool RayTriangle(const Math::Vector3D &origin, const Math::Vector3D &direction, const Math::Vector3D &pt1, const Math::Vector3D &pt2, const Math::Vector3D &pt3, OutParam<Double> distance)
			{
				Math::Vector3D edge1 = pt2 - pt1;
				Math::Vector3D edge2 = pt3 - pt1;
				Math::Vector3D p = direction.CrossProduct(edge2);
				Double det = edge1.DotProduct(p);
				Double scale = edge1.GetLength() * p.GetLength();
				if (!(Math_Abs(det) > scale * 1e-12))
					return false;
				Math::Vector3D offset = origin - pt1;
				Double u = offset.DotProduct(p) / det;
				if (!(u >= 0 && u <= 1))
					return false;
				Math::Vector3D q = offset.CrossProduct(edge1);
				Double v = direction.DotProduct(q) / det;
				if (!(v >= 0 && u + v <= 1))
					return false;
				Double t = edge2.DotProduct(q) / det;
				if (!(t >= 0))
					return false;
				distance.Set(t);
				return true;
			}
		};
	}
}
#endif
