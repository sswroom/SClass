#include "Stdafx.h"
#include "Core/Core.h"
#include "Math/Math_C.h"
#include "SSWR/AVIRead/AVIRModel3DViewerPicking.hpp"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Math::Vector3D a(0, 0, 2);
	Math::Vector3D b(4, 0, 4);
	Math::Vector3D c(0, 4, 6);
	Math::Coord2DDbl points[3] = {Math::Coord2DDbl(0, 0), Math::Coord2DDbl(4, 0), Math::Coord2DDbl(0, 4)};
	Math::Vector3D hit;
	if (!SSWR::AVIRead::AVIRModel3DViewerPicking::ScreenTriangle(Math::Coord2DDbl(1, 1), points, a, b, c, hit) ||
		hit != Math::Vector3D(1, 1, 3.5))
		return 1;
	if (SSWR::AVIRead::AVIRModel3DViewerPicking::ScreenTriangle(Math::Coord2DDbl(3, 3), points, a, b, c, hit))
		return 1;
	if (!SSWR::AVIRead::AVIRModel3DViewerPicking::ScreenTriangle(Math::Coord2DDbl(4, 0), points, a, b, c, hit) || hit != b)
		return 1;
	points[2] = points[1];
	if (SSWR::AVIRead::AVIRModel3DViewerPicking::ScreenTriangle(Math::Coord2DDbl(1, 0), points, a, b, c, hit))
		return 1;

	Double distance;
	Math::Vector3D origin(1, 1, 10);
	Math::Vector3D direction(0, 0, -1);
	if (!SSWR::AVIRead::AVIRModel3DViewerPicking::RayTriangle(origin, direction, a, b, c, distance) ||
		Math_Abs(distance - 6.5) > 1e-10)
		return 1;
	if (!SSWR::AVIRead::AVIRModel3DViewerPicking::RayTriangle(origin, direction, a, c, b, distance) ||
		Math_Abs(distance - 6.5) > 1e-10)
		return 1;
	if (!SSWR::AVIRead::AVIRModel3DViewerPicking::RayTriangle(Math::Vector3D(0, 0, 10), Math::Vector3D(0.2, 0.2, -1), a, b, c, distance) ||
		Math_Abs(distance - 80.0 / 13.0) > 1e-10)
		return 1;
	if (SSWR::AVIRead::AVIRModel3DViewerPicking::RayTriangle(origin, Math::Vector3D(0, 0, 1), a, b, c, distance) ||
		SSWR::AVIRead::AVIRModel3DViewerPicking::RayTriangle(Math::Vector3D(5, 5, 10), direction, a, b, c, distance) ||
		SSWR::AVIRead::AVIRModel3DViewerPicking::RayTriangle(origin, direction, a, b, b, distance))
		return 1;
	return 0;
}
