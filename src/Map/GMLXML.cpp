#include "Stdafx.h"
#include "Data/ArrayListDbl.h"
#include "Map/GMLXML.h"
#include "Map/VectorLayer.h"
#include "Math/CSys/CoordinateSystemManager.h"
#include "Math/Geometry/LineString.h"
#include "Math/Geometry/MultiPolygon.h"
#include "Math/Geometry/Point.h"
#include "Math/Geometry/PointZ.h"

Optional<Map::MapDrawLayer> Map::GMLXML::ParseFeatureCollection(NN<Text::XMLReader> reader, Text::CStringNN fileName)
{
	if (reader->GetNodeType() != Text::XMLNode::NodeType::Element || !reader->GetNodeTextNN()->EndsWith(UTF8STRC(":FeatureCollection")))
		return nullptr;
	
	NN<Text::String> nodeText;
	ParseEnv env;
	env.csys = nullptr;
	env.srid = 0;
	UIntOS colCnt = 0;
	Data::ArrayListArr<const UTF8Char> nameList;
	Data::ArrayListObj<Optional<Text::String>> valList;
	Text::StringBuilderUTF8 sb;
	Optional<Map::VectorLayer> lyr = nullptr;
	NN<Map::VectorLayer> nnlyr;
	Map::DrawLayerType layerType = Map::DRAW_LAYER_UNKNOWN;
	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> ccols;
	UIntOS i;
	NN<Math::Geometry::Vector2D> newVec;
	while (reader->NextElementName().SetTo(nodeText))
	{
		if (nodeText->EndsWith(UTF8STRC(":featureMember")) || nodeText->EndsWith(UTF8STRC(":featureMembers")))
		{
			while (reader->NextElementName().SetTo(nodeText))
			{
				Optional<Text::String> tableName = nullptr;
				i = nodeText->IndexOf(':');
				if (i != INVALID_INDEX)
				{
					tableName = Text::String::New(nodeText->ToCString().Substring(i + 1)).Ptr();
				}
				Optional<Math::Geometry::Vector2D> vec = nullptr;
				NN<Math::Geometry::Vector2D> nnvec;
				if (!reader->IsElementEmpty())
				{
					while (reader->NextElementName().SetTo(nodeText))
					{
						if (nodeText->Equals(UTF8STRC("gml:pointProperty")))
						{
							if (layerType == Map::DRAW_LAYER_UNKNOWN || layerType == Map::DRAW_LAYER_POINT3D || layerType == Map::DRAW_LAYER_POINT)
							{
								while (!reader->NextElementName().IsNull())
								{
									if (ParseGeometry(reader, env).SetTo(newVec))
									{
										vec.Delete();
										vec = newVec;
										if (newVec->HasZ())
											layerType = Map::DRAW_LAYER_POINT3D;
										else
											layerType = Map::DRAW_LAYER_POINT;
									}
								}
							}
							else
							{
								reader->SkipElement();
							}
						}
						else if (nodeText->Equals(UTF8STRC("gml:surfaceProperty")))
						{
							if (layerType == Map::DRAW_LAYER_UNKNOWN || layerType == Map::DRAW_LAYER_POLYGON)
							{
								layerType = Map::DRAW_LAYER_POLYGON;
								while (!reader->NextElementName().IsNull())
								{
									if (ParseGeometry(reader, env).SetTo(newVec))
									{
										vec.Delete();
										vec = newVec;
									}
								}
							}
						}
						else if (nodeText->Equals(UTF8STRC("gml:curveProperty")))
						{
							if (layerType == Map::DRAW_LAYER_UNKNOWN || layerType == Map::DRAW_LAYER_POLYLINE3D || layerType == Map::DRAW_LAYER_POLYLINE)
							{
								while (!reader->NextElementName().IsNull())
								{
									if (ParseGeometry(reader, env).SetTo(newVec))
									{
										vec.Delete();
										vec = newVec;
										if (newVec->HasZ())
											layerType = Map::DRAW_LAYER_POLYLINE3D;
										else
											layerType = Map::DRAW_LAYER_POLYLINE;
									}
								}
							}
						}
						else if (nodeText->EndsWith(UTF8STRC(":geometryProperty")) || nodeText->EndsWith(UTF8STRC(":geom")) || nodeText->EndsWith(UTF8STRC(":geometry")))
						{
							if (layerType == Map::DRAW_LAYER_UNKNOWN || layerType == Map::DRAW_LAYER_MIXED)
							{
								layerType = Map::DRAW_LAYER_MIXED;
								while (!reader->NextElementName().IsNull())
								{
									if (ParseGeometry(reader, env).SetTo(newVec))
									{
										vec.Delete();
										vec = newVec;
									}
								}
							}
						}
						else if (nodeText->Equals(UTF8STRC("gml:boundedBy")))
						{
							reader->SkipElement();
						}
						else
						{
							UIntOS i = nodeText->IndexOf(':');
							if (i != INVALID_INDEX)
							{
								UnsafeArray<const UTF8Char> fieldName = Text::StrCopyNew(nodeText->v + i + 1);
								NN<Text::String> value;
								Bool found = false;
								Bool isEmpty = reader->IsElementEmpty();
								while (!isEmpty && reader->ReadNext())
								{
									if (reader->GetNodeType() == Text::XMLNode::NodeType::Text)
									{
										value = reader->GetNodeTextNN();
										if (value->IsWhitespace() || found)
										{

										}
										else
										{
											nameList.Add(fieldName);
											valList.Add(value->Clone().Ptr());
											found = true;
										}
									}
									else if (reader->GetNodeType() == Text::XMLNode::NodeType::ElementEnd)
									{
										break;
									}
									else if (reader->GetNodeType() == Text::XMLNode::NodeType::Element)
									{
										nodeText = reader->GetNodeTextNN();
										if (nodeText->StartsWith(UTF8STRC("gml:")))
										{
											if (layerType == Map::DRAW_LAYER_UNKNOWN)
											{
												layerType = Map::DRAW_LAYER_MIXED;
											}
											if (ParseGeometry(reader, env).SetTo(newVec))
											{
												vec.Delete();
												vec = newVec;
												Text::StrDelNew(fieldName);
												found = true;
											}
										}
										else
										{
											reader->SkipElement();
										}
									}
								}
								if (!found)
								{
									nameList.Add(fieldName);
									valList.Add(nullptr);
								}
							}
							else 
							{
								reader->SkipElement();
							}
						}
					}
				}
				if (vec.SetTo(nnvec))
				{
					if (!lyr.SetTo(nnlyr))
					{
						colCnt = nameList.GetCount();
						ccols = UnsafeArray<UnsafeArrayOpt<const UTF8Char>>::ConvertFrom(nameList.Arr());
						NN<Math::CSys::CoordinateSystem> csys;
						if (!env.csys.SetTo(csys))
						{
							csys = Math::CSys::CoordinateSystemManager::CreateWGS84Csys();
						}
						NEW_CLASSNN(nnlyr, Map::VectorLayer(layerType, fileName, colCnt, ccols, csys, 0, nullptr));
						lyr = nnlyr;
					}

					if (colCnt == valList.GetCount())
					{
						UnsafeArray<Optional<Text::String>> scols;
						scols = valList.Arr();
						nnlyr->AddVector2(nnvec, scols.Ptr());
					}
					else
					{
						printf("GMLXML: Invalid column count: %d, %d\r\n", (UInt32)colCnt, (UInt32)valList.GetCount());
						vec.Delete();
					}
				}

				i = nameList.GetCount();
				while (i-- > 0)
				{
					Text::StrDelNew(nameList.GetItemNoCheck(i));
				}
				nameList.Clear();
				i = valList.GetCount();
				while (i-- > 0)
				{
					NN<Text::String> s;
					if (valList.GetItem(i).SetTo(s))
					{
						s->Release();
					}
				}
				valList.Clear();

				NN<Text::String> nntableName;
				if (lyr.SetTo(nnlyr) && tableName.SetTo(nntableName))
				{
					nnlyr->SetTableName(nntableName);
				}
				OPTSTR_DEL(tableName);
			}
		}
		else
		{
			reader->SkipElement();
		}
	}
	return lyr;
}

Text::CStringNN Map::GMLXML::GeometryType2GMLType(DB::ColDef::GeometryType geomType)
{
	switch (geomType)
	{
	default:
	case DB::ColDef::GeometryType::Unknown:
	case DB::ColDef::GeometryType::Any:
	case DB::ColDef::GeometryType::AnyZ:
	case DB::ColDef::GeometryType::AnyZM:
	case DB::ColDef::GeometryType::AnyM:
		return CSTR("gml:GeometryPropertyType");
	case DB::ColDef::GeometryType::Point:
	case DB::ColDef::GeometryType::PointZ:
	case DB::ColDef::GeometryType::PointZM:
	case DB::ColDef::GeometryType::PointM:
		return CSTR("gml:PointPropertyType");
	case DB::ColDef::GeometryType::Multipoint:
	case DB::ColDef::GeometryType::MultipointZ:
	case DB::ColDef::GeometryType::MultipointZM:
	case DB::ColDef::GeometryType::MultipointM:
		return CSTR("gml:MultiPointPropertyType");
	case DB::ColDef::GeometryType::Polyline:
	case DB::ColDef::GeometryType::PolylineZ:
	case DB::ColDef::GeometryType::PolylineZM:
	case DB::ColDef::GeometryType::PolylineM:
		return CSTR("gml:MultiLineStringPropertyType");
	case DB::ColDef::GeometryType::Polygon:
	case DB::ColDef::GeometryType::PolygonZ:
	case DB::ColDef::GeometryType::PolygonZM:
	case DB::ColDef::GeometryType::PolygonM:
		return CSTR("gml:PolygonPropertyType");
	case DB::ColDef::GeometryType::Rectangle:
	case DB::ColDef::GeometryType::RectangleZ:
	case DB::ColDef::GeometryType::RectangleZM:
	case DB::ColDef::GeometryType::RectangleM:
		return CSTR("gml:PolygonPropertyType");
	case DB::ColDef::GeometryType::Path:
	case DB::ColDef::GeometryType::PathZ:
	case DB::ColDef::GeometryType::PathZM:
	case DB::ColDef::GeometryType::PathM:
		return CSTR("gml:LineStringPropertyType");
	case DB::ColDef::GeometryType::MultiPolygon:
	case DB::ColDef::GeometryType::MultiPolygonZ:
	case DB::ColDef::GeometryType::MultiPolygonZM:
	case DB::ColDef::GeometryType::MultiPolygonM:
		return CSTR("gml:MultiPolygonPropertyType");
	}
}

void Map::GMLXML::AppendGeometry(NN<Text::StringBuilderUTF8> sb, NN<Math::Geometry::Vector2D> vec, SRSType srsType)
{
	Bool invert = false;
	if (srsType == SRSType::OGC || srsType == SRSType::XOGC)
	{
		invert = Math::CSys::CoordinateSystemManager::SRAxisReversed(vec->GetSRID());
	}
	if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::Point)
	{
		sb->Append(CSTR("<gml:Point srsName=\""));
		sb->Append(GetSRSPrefix(srsType));
		sb->AppendU32(vec->GetSRID())->Append(CSTR("\">"));
		Math::Coord2DDbl pt = vec->GetCenter();
		sb->Append(CSTR("<gml:coordinates decimal=\".\" cs=\",\" ts=\" \">"));
		if (invert)
		{
			sb->AppendDouble(pt.y)->AppendUTF8Char(',')->AppendDouble(pt.x)->Append(CSTR("</gml:coordinates>"));
		}
		else
		{
			sb->AppendDouble(pt.x)->AppendUTF8Char(',')->AppendDouble(pt.y)->Append(CSTR("</gml:coordinates>"));
		}
		sb->Append(CSTR("</gml:Point>"));
	}
}

Text::CStringNN Map::GMLXML::GetSRSPrefix(SRSType srsType)
{
	switch (srsType)
	{
	default:
	case SRSType::EPSG:
		return CSTR("EPSG:");
	case SRSType::URI:
		return CSTR("http://www.opengis.net/gml/srs/epsg.xml#");
	case SRSType::OGC:
		return CSTR("urn:ogc:def:crs:EPSG::");
	case SRSType::XOGC:
		return CSTR("urn:x-ogc:def:crs:EPSG:");
	}
}

Optional<Math::Geometry::Vector2D> Map::GMLXML::ParseGeometry(NN<Text::XMLReader> reader, NN<ParseEnv> env)
{
	UnsafeArray<UTF8Char> sarr[4];
	UnsafeArray<UTF8Char> sarr2[4];
	UIntOS sarr2Cnt;
	Optional<Math::Geometry::Vector2D> vec = nullptr;
	UIntOS i;
	UIntOS j;
	NN<Text::XMLAttrib> attr;
	NN<Math::CSys::CoordinateSystem> csys;
	NN<Text::String> aname;
	Bool axisInvert = false;
	UIntOS dimension = 0;
	i = reader->GetAttribCount();
	while (i-- > 0)
	{
		attr = reader->GetAttribNoCheck(i);
		aname = Text::String::OrEmpty(attr->name);
		if (aname->Equals(UTF8STRC("srsName")) && env->csys.IsNull())
		{
			env->csys = Math::CSys::CoordinateSystemManager::CreateFromName(Text::String::OrEmpty(attr->value)->ToCString(), axisInvert);
			if (env->csys.SetTo(csys))
			{
				env->srid = csys->GetSRID();
			}
		}
		else if (aname->Equals(UTF8STRC("srsDimension")))
		{
			dimension = Text::String::OrEmpty(attr->value)->ToUIntOS();
		}
	}

	NN<Text::String> nodeName = reader->GetNodeTextNN();
	if (nodeName->Equals(UTF8STRC("gml:Point")))
	{
		Double x;
		Double y;
		Data::ArrayListDbl xPts;
		Data::ArrayListDbl yPts;
		NN<Math::Geometry::Point> pt;
		Text::StringBuilderUTF8 sb;
		while (reader->NextElementName().SetTo(nodeName))
		{
			if (nodeName->Equals(UTF8STRC("gml:pos")))
			{
				sb.ClearStr();
				reader->ReadNodeText(sb);
				if (dimension == 2)
				{
					sarr[2] = sb.v;
					while (true)
					{
						i = Text::StrSplit(sarr, 3, sarr[2], ' ');
						if (i < 2)
						{
							break;
						}
						x = Text::StrToDoubleOrNAN(sarr[1]);
						y = Text::StrToDoubleOrNAN(sarr[0]);
						if (x > -90 && x < 90 && ((y >= 90 && y < 180) || (y > -180 && y <= -90)))
						{
							xPts.Add(y);
							yPts.Add(x);
						}
						else
						{
							xPts.Add(x);
							yPts.Add(y);
						}
						if (i < 3)
							break;
					}

					if (xPts.GetCount() == 1)
					{
						NEW_CLASSNN(pt, Math::Geometry::Point(env->srid, xPts.GetItem(0), yPts.GetItem(0)));
						vec.Delete();
						vec = pt;
					}
				}
				else
				{
					Data::ArrayListDbl zPts;
					sarr[3] = sb.v;
					while (true)
					{
						i = Text::StrSplit(sarr, 4, sarr[3], ' ');
						if (i < 2)
						{
							break;
						}
						x = Text::StrToDoubleOrNAN(sarr[1]);
						y = Text::StrToDoubleOrNAN(sarr[0]);
						if (x > -90 && x < 90 && ((y >= 90 && y < 180) || (y > -180 && y <= -90)))
						{
							xPts.Add(y);
							yPts.Add(x);
						}
						else
						{
							xPts.Add(x);
							yPts.Add(y);
						}
						if (i < 3)
							break;
						zPts.Add(Text::StrToDoubleOrNAN(sarr[2]));
						if (i < 4)
							break;
					}

					if (xPts.GetCount() == 1)
					{
						if (zPts.GetCount() == 1)
						{
							NEW_CLASSNN(pt, Math::Geometry::PointZ(env->srid, xPts.GetItem(0), yPts.GetItem(0), zPts.GetItem(0)));
						}
						else
						{
							NEW_CLASSNN(pt, Math::Geometry::Point(env->srid, xPts.GetItem(0), yPts.GetItem(0)));
						}
						vec.Delete();
						vec = pt;
					}
				}
			}
			else
			{
				reader->SkipElement();
			}
		}
	}
	else if (nodeName->Equals(UTF8STRC("gml:Surface")))
	{
		Data::ArrayListDbl xPts;
		Data::ArrayListDbl yPts;
		Data::ArrayListDbl zPts;
		NN<Math::Geometry::Polygon> pg;
		NN<Math::Geometry::LinearRing> lr;
		UnsafeArray<Math::Coord2DDbl> ptList;
		Text::StringBuilderUTF8 sb;
		while (reader->NextElementName().SetTo(nodeName))
		{
			if (nodeName->Equals(UTF8STRC("gml:patches")))
			{
				while (reader->NextElementName().SetTo(nodeName))
				{
					if (nodeName->Equals(UTF8STRC("gml:PolygonPatch")))
					{
						NEW_CLASSNN(pg, Math::Geometry::Polygon(env->srid));
						while (reader->NextElementName().SetTo(nodeName))
						{
							if (nodeName->Equals(UTF8STRC("gml:exterior")) || nodeName->Equals(UTF8STRC("gml:interior")))
							{
								xPts.Clear();
								yPts.Clear();
								zPts.Clear();
								while (reader->NextElementName().SetTo(nodeName))
								{
									if (nodeName->Equals(UTF8STRC("gml:LinearRing")))
									{
										while (reader->NextElementName().SetTo(nodeName))
										{
											if (nodeName->Equals(UTF8STRC("gml:posList")))
											{
												sb.ClearStr();
												reader->ReadNodeText(sb);
												if (dimension == 2)
												{
													sarr[2] = sb.v;
													while (true)
													{
														i = Text::StrSplit(sarr, 3, sarr[2], ' ');
														if (i < 2)
														{
															break;
														}
														xPts.Add(Text::StrToDoubleOrNAN(sarr[1]));
														yPts.Add(Text::StrToDoubleOrNAN(sarr[0]));
														if (i < 3)
															break;
													}

													if (xPts.GetCount() > 0)
													{
														NEW_CLASSNN(lr, Math::Geometry::LinearRing(env->srid, xPts.GetCount(), false, false));
														ptList = lr->GetPointList(i);
														while (i-- > 0)
														{
															ptList[i].x = xPts.GetItem(i);
															ptList[i].y = yPts.GetItem(i);
														}
														pg->AddGeometry(lr);
													}
												}
												else
												{
													sarr[3] = sb.v;
													while (true)
													{
														i = Text::StrSplit(sarr, 4, sarr[3], ' ');
														if (i < 3)
														{
															break;
														}
														xPts.Add(Text::StrToDoubleOrNAN(sarr[1]));
														yPts.Add(Text::StrToDoubleOrNAN(sarr[0]));
														zPts.Add(Text::StrToDoubleOrNAN(sarr[2]));
														if (i < 4)
															break;
													}

													if (xPts.GetCount() > 0)
													{
														NEW_CLASSNN(lr, Math::Geometry::LinearRing(env->srid, xPts.GetCount(), false, false));
														ptList = lr->GetPointList(i);
														while (i-- > 0)
														{
															ptList[i].x = xPts.GetItem(i);
															ptList[i].y = yPts.GetItem(i);
														}
														pg->AddGeometry(lr);
													}
												}
											}
											else
											{
												reader->SkipElement();
											}
										}
									}
									else
									{
										reader->SkipElement();
									}
								}
							}
							else
							{
								reader->SkipElement();
							}
						}
						if (pg->GetCount() > 0)
						{
							vec.Delete();
							vec = pg;
						}
						else
						{
							pg.Delete();
						}
					}
					else
					{
						reader->SkipElement();
					}
				}
			}
			else
			{
				reader->SkipElement();
			}
		}
	}
	else if (nodeName->Equals(UTF8STRC("gml:LineString")))
	{
		Data::ArrayListDbl xPts;
		Data::ArrayListDbl yPts;
		NN<Math::Geometry::LineString> pl;
		UnsafeArray<Math::Coord2DDbl> ptList;
		Text::StringBuilderUTF8 sb;
		while (reader->NextElementName().SetTo(nodeName))
		{
			if (nodeName->Equals(UTF8STRC("gml:posList")))
			{
				sb.ClearStr();
				reader->ReadNodeText(sb);
				if (dimension == 2)
				{
					sarr[2] = sb.v;
					while (true)
					{
						i = Text::StrSplit(sarr, 3, sarr[2], ' ');
						if (i < 2)
						{
							break;
						}
						xPts.Add(Text::StrToDoubleOrNAN(sarr[0]));
						yPts.Add(Text::StrToDoubleOrNAN(sarr[1]));
						if (i < 3)
							break;
					}

					if (xPts.GetCount() > 0)
					{
						NEW_CLASSNN(pl, Math::Geometry::LineString(env->srid, xPts.GetCount(), false, false));
						ptList = pl->GetPointList(i);
						while (i-- > 0)
						{
							ptList[i] = Math::Coord2DDbl(yPts.GetItem(i), xPts.GetItem(i));
						}
						vec.Delete();
						vec = pl;
					}
				}
				else
				{
					UnsafeArray<Double> hList;
					Data::ArrayListDbl zPts;
					sarr[3] = sb.v;
					while (true)
					{
						i = Text::StrSplit(sarr, 4, sarr[3], ' ');
						if (i < 3)
						{
							break;
						}
						xPts.Add(Text::StrToDoubleOrNAN(sarr[0]));
						yPts.Add(Text::StrToDoubleOrNAN(sarr[1]));
						zPts.Add(Text::StrToDoubleOrNAN(sarr[2]));
						if (i < 4)
							break;
					}

					if (xPts.GetCount() > 0)
					{
						NEW_CLASSNN(pl, Math::Geometry::LineString(env->srid, xPts.GetCount(), true, false));
						ptList = pl->GetPointList(i);
						if (pl->GetZList(i).SetTo(hList))
						{
							while (i-- > 0)
							{
								hList[i] = zPts.GetItem(i);
								ptList[i].y = xPts.GetItem(i);
								ptList[i].x = yPts.GetItem(i);
							}
							vec.Delete();
							vec = pl;
						}
						else
						{
							pl.Delete();
						}
					}
				}
			}
			else
			{
				reader->SkipElement();
			}
		}
	}
	else if (nodeName->Equals(UTF8STRC("gml:MultiPolygon")))
	{
		Optional<Math::Geometry::MultiPolygon> mpg = nullptr;
		NN<Math::Geometry::MultiPolygon> nnmpg;
		NN<Math::Geometry::Vector2D> newVec;
		while (reader->NextElementName().SetTo(nodeName))
		{
			if (nodeName->Equals(UTF8STRC("gml:polygonMember")))
			{
				while (reader->NextElementName().SetTo(nodeName))
				{
					if (ParseGeometry(reader, env).SetTo(newVec))
					{
						if (newVec->GetVectorType() == Math::Geometry::Vector2D::VectorType::Polygon)
						{
							if (!mpg.SetTo(nnmpg))
							{
								NEW_CLASSNN(nnmpg, Math::Geometry::MultiPolygon(env->srid));
								mpg = nnmpg;
								vec.Delete();
								vec = mpg;
							}
							nnmpg->AddGeometry(NN<Math::Geometry::Polygon>::ConvertFrom(newVec));
						}
						else
						{
							newVec.Delete();
						}
					}
				}
			}
			else
			{
				reader->SkipElement();
			}
		}
	}
	else if (nodeName->Equals(UTF8STRC("gml:Polygon")))
	{
		Data::ArrayListDbl xPts;
		Data::ArrayListDbl yPts;
		Data::ArrayListDbl zPts;
		NN<Math::Geometry::Polygon> pg;
		NN<Math::Geometry::LinearRing> lr;
		UnsafeArray<Math::Coord2DDbl> ptList;
		Text::StringBuilderUTF8 sb;
		NEW_CLASSNN(pg, Math::Geometry::Polygon(env->srid));
		while (reader->NextElementName().SetTo(nodeName))
		{
			if (nodeName->Equals(UTF8STRC("gml:outerBoundaryIs")) || nodeName->Equals(UTF8STRC("gml:exterior")) || nodeName->Equals(UTF8STRC("gml:innerBoundaryIs")))
			{
				xPts.Clear();
				yPts.Clear();
				zPts.Clear();
				while (reader->NextElementName().SetTo(nodeName))
				{
					if (nodeName->Equals(UTF8STRC("gml:LinearRing")))
					{
						while (reader->NextElementName().SetTo(nodeName))
						{
							if (nodeName->Equals(UTF8STRC("gml:coordinates")))
							{
								sb.ClearStr();
								reader->ReadNodeText(sb);
								sarr[1] = sb.v;
								while (true)
								{
									i = Text::StrSplit(sarr, 2, sarr[1], ' ');
									if ((sarr2Cnt = Text::StrSplit(sarr2, 4, sarr[0], ',')) >= 2)
									{
										xPts.Add(Text::StrToDoubleOrNAN(sarr2[0]));
										yPts.Add(Text::StrToDoubleOrNAN(sarr2[1]));
										if (sarr2Cnt >= 3)
										{
											zPts.Add(Text::StrToDoubleOrNAN(sarr2[2]));
										}
									}
									if (i != 2)
										break;
								}
							}
							else if (nodeName->Equals(UTF8STRC("gml:posList")) && dimension != 0)
							{
								Data::ArrayListNative<Double> posList;
								sb.ClearStr();
								reader->ReadNodeText(sb);
								sarr[1] = sb.v;
								while (true)
								{
									i = Text::StrSplit(sarr, 2, sarr[1], ' ');
									posList.Add(Text::StrToDoubleOrNAN(sarr[0]));
									if (i != 2)
										break;
								}
								if (dimension == 2)
								{
									i = 0;
									j = posList.GetCount() - 1;
									while (i < j)
									{
										xPts.Add(posList.GetItem(i));
										yPts.Add(posList.GetItem(i + 1));
										i += 2;
									}
								}
								if (dimension == 3)
								{
									i = 0;
									j = posList.GetCount() - 2;
									while (i < j)
									{
										xPts.Add(posList.GetItem(i));
										yPts.Add(posList.GetItem(i + 1));
										zPts.Add(posList.GetItem(i + 2));
										i += 3;
									}
								}
							}
							else
							{
								reader->SkipElement();
							}
						}
					}
					else
					{
						reader->SkipElement();
					}
				}
				if (xPts.GetCount() > 0)
				{
					NEW_CLASSNN(lr, Math::Geometry::LinearRing(env->srid, xPts.GetCount(), zPts.GetCount() == xPts.GetCount(), false));
					ptList = lr->GetPointList(i);
					while (i-- > 0)
					{
						ptList[i].x = xPts.GetItem(i);
						ptList[i].y = yPts.GetItem(i);
					}
					UnsafeArray<Double> altList;
					if (xPts.GetCount() == zPts.GetCount() && lr->GetZList(i).SetTo(altList))
					{
						while (i-- > 0)
						{
							altList[i] = zPts.GetItem(i);
						}
					}
					pg->AddGeometry(lr);
				}
			}
			else
			{
				reader->SkipElement();
			}
		}
		if (pg->GetCount() > 0)
		{
			vec.Delete();
			vec = pg;
		}
		else
		{
			pg.Delete();
		}
	}
	else
	{
		reader->SkipElement();
	}
	return vec;
}
