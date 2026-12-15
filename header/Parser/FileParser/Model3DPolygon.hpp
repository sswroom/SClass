#ifndef _SM_PARSER_FILEPARSER_MODEL3DPOLYGON
#define _SM_PARSER_FILEPARSER_MODEL3DPOLYGON
#include "Data/ArrayListNative.hpp"
#include "Math/Math_C.h"
#include "Math/Model3D.h"

namespace Parser
{
	namespace FileParser
	{
		namespace Model3DPolygon
		{
			struct Vertex
			{
				Math::Vector3D point;
				Math::Coord2DDbl uv;
			};

			inline void AddTriangle(NN<Math::Model3D> model, const Vertex &a, const Vertex &b, const Vertex &c, UInt32 element, UIntOS texture, Bool hasUV)
			{
				Math::Model3D::TriangleTexture info = {};
				info.uv[0] = a.uv;
				info.uv[1] = b.uv;
				info.uv[2] = c.uv;
				info.textureIndex = texture;
				info.hasUV = hasUV;
				model->AddTriangle(a.point, b.point, c.point, element, info);
			}

			inline Double Cross(const Vertex &a, const Vertex &b, const Vertex &c, UIntOS axis)
			{
				Double ax, ay, bx, by, cx, cy;
				if (axis == 0)
				{
					ax = a.point.GetY(); ay = a.point.GetZ(); bx = b.point.GetY(); by = b.point.GetZ(); cx = c.point.GetY(); cy = c.point.GetZ();
				}
				else if (axis == 1)
				{
					ax = a.point.GetX(); ay = a.point.GetZ(); bx = b.point.GetX(); by = b.point.GetZ(); cx = c.point.GetX(); cy = c.point.GetZ();
				}
				else
				{
					ax = a.point.GetX(); ay = a.point.GetY(); bx = b.point.GetX(); by = b.point.GetY(); cx = c.point.GetX(); cy = c.point.GetY();
				}
				return (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
			}

			inline Bool Add(NN<Math::Model3D> model, UnsafeArray<Vertex> v, UIntOS count, UInt32 element, UIntOS texture, Bool hasUV)
			{
				if (count < 3 || count > 1024) return false;
				if (count == 3)
				{
					AddTriangle(model, v[0], v[1], v[2], element, texture, hasUV);
					return true;
				}
				Double nx = 0, ny = 0, nz = 0;
				for (UIntOS i = 0; i < count; i++)
				{
					const Math::Vector3D &a = v[i].point;
					const Math::Vector3D &b = v[(i + 1) % count].point;
					nx += (a.GetY() - b.GetY()) * (a.GetZ() + b.GetZ());
					ny += (a.GetZ() - b.GetZ()) * (a.GetX() + b.GetX());
					nz += (a.GetX() - b.GetX()) * (a.GetY() + b.GetY());
				}
				UIntOS axis = Math_Abs(nx) >= Math_Abs(ny) && Math_Abs(nx) >= Math_Abs(nz) ? 0 : (Math_Abs(ny) >= Math_Abs(nz) ? 1 : 2);
				Double area = 0;
				for (UIntOS i = 1; i + 1 < count; i++) area += Cross(v[0], v[i], v[i + 1], axis);
				if (area == 0 || Math::IsNAN(area) || Math::IsInfinity(area)) return false;
				Double sign = area > 0 ? 1 : -1;
				Data::ArrayListNative<UIntOS> remaining;
				for (UIntOS i = 0; i < count; i++) remaining.Add(i);
				while (remaining.GetCount() > 3)
				{
					Bool found = false;
					UIntOS n = remaining.GetCount();
					for (UIntOS i = 0; i < n; i++)
					{
						UIntOS a = remaining.GetItem((i + n - 1) % n), b = remaining.GetItem(i), c = remaining.GetItem((i + 1) % n);
						if (Cross(v[a], v[b], v[c], axis) * sign <= 0) continue;
						Bool contains = false;
						for (UIntOS j = 0; j < n; j++)
						{
							UIntOS p = remaining.GetItem(j);
							if (p == a || p == b || p == c) continue;
							if (Cross(v[a], v[b], v[p], axis) * sign >= 0 &&
								Cross(v[b], v[c], v[p], axis) * sign >= 0 &&
								Cross(v[c], v[a], v[p], axis) * sign >= 0)
							{
								contains = true;
								break;
							}
						}
						if (contains) continue;
						AddTriangle(model, v[a], v[b], v[c], element, texture, hasUV);
						remaining.RemoveAt(i);
						found = true;
						break;
					}
					if (!found) return false;
				}
				AddTriangle(model, v[remaining.GetItem(0)], v[remaining.GetItem(1)], v[remaining.GetItem(2)], element, texture, hasUV);
				return true;
			}
		}
	}
}
#endif
