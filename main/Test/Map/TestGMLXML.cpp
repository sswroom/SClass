#include "Stdafx.h"
#include "Core/Core.h"
#include "IO/MemoryStream.h"
#include "Map/MapDrawLayer.h"
#include "Math/Geometry/Polygon.h"
#include "Parser/FileParser/XMLParser.h"

class GMLXMLTest
{
private:
	static Bool Check(Text::CStringNN xml, Map::DrawLayerType type, Bool checkRings)
	{
		IO::MemoryStream stream;
		stream.Write(Data::ByteArrayR(xml.v, xml.leng));
		stream.SeekFromBeginning(0);
		NN<IO::ParsedObject> obj;
		if (!Parser::FileParser::XMLParser::ParseStream(nullptr, stream, CSTR("test.gml"), nullptr, nullptr, nullptr, nullptr).SetTo(obj))
			return false;
		Bool ok = false;
		if (obj->GetParserType() == IO::ParserType::MapLayer)
		{
			NN<Map::MapDrawLayer> layer = NN<Map::MapDrawLayer>::ConvertFrom(obj);
			Text::StringBuilderUTF8 sb;
			ok = layer->GetLayerType() == type && layer->GetRecordCnt() == 2 && layer->GetColumnCnt() == 3 &&
				!layer->GetString(sb, nullptr, 0, 1) &&
				layer->GetString(sb, nullptr, 0, 2) && sb.Equals(UTF8STRC("after")) &&
				layer->GetString(sb.ClearStr(), nullptr, 1, 1) && sb.Equals(UTF8STRC("value"));
			if (ok && checkRings)
			{
				NN<Map::GetObjectSess> sess = layer->BeginGetObject();
				NN<Math::Geometry::Vector2D> vec;
				if (layer->GetNewVectorById(sess, 0).SetTo(vec))
				{
					if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::Polygon)
					{
						NN<Math::Geometry::Polygon> polygon = NN<Math::Geometry::Polygon>::ConvertFrom(vec);
						NN<Math::Geometry::LinearRing> ring;
						ok = polygon->GetCount() == 2 && polygon->GetItem(1).SetTo(ring) &&
							ring->GetPointCount() == 4 && ring->GetPoint(0) == Math::Coord2DDbl(1, 1);
					}
					else
					{
						ok = false;
					}
					vec.Delete();
				}
				else
				{
					ok = false;
				}
				layer->EndGetObject(sess);
			}
		}
		obj.Delete();
		return ok;
	}

	static Bool CheckEmptyBeforeGeometry()
	{
		Text::CStringNN xml = CSTR(
			"<gml:FeatureCollection><gml:featureMember><fme:item>"
			"<fme:first/><fme:last/>"
			"<gml:pointProperty><gml:Point srsDimension=\"2\"><gml:pos>1 2</gml:pos></gml:Point></gml:pointProperty>"
			"</fme:item></gml:featureMember></gml:FeatureCollection>");
		IO::MemoryStream stream;
		stream.Write(Data::ByteArrayR(xml.v, xml.leng));
		stream.SeekFromBeginning(0);
		NN<IO::ParsedObject> obj;
		if (!Parser::FileParser::XMLParser::ParseStream(nullptr, stream, CSTR("test.gml"), nullptr, nullptr, nullptr, nullptr).SetTo(obj))
			return false;
		Bool ok = false;
		if (obj->GetParserType() == IO::ParserType::MapLayer)
		{
			NN<Map::MapDrawLayer> layer = NN<Map::MapDrawLayer>::ConvertFrom(obj);
			ok = layer->GetRecordCnt() == 1 && layer->GetColumnCnt() == 2;
		}
		obj.Delete();
		return ok;
	}

public:
	static Bool Run()
	{
		return CheckEmptyBeforeGeometry() && Check(CSTR(
			"<gml:FeatureCollection><gml:featureMember><fme:item>"
			"<fme:id>1</fme:id><fme:empty/><fme:last>after</fme:last>"
			"<gml:pointProperty><gml:Point srsName=\"EPSG:2326\" srsDimension=\"2\"><gml:pos>820000 810000</gml:pos></gml:Point></gml:pointProperty>"
			"</fme:item></gml:featureMember><gml:featureMember><fme:item>"
			"<fme:id>2</fme:id><fme:empty>value</fme:empty><fme:last>after</fme:last>"
			"<gml:pointProperty><gml:Point srsName=\"EPSG:2326\" srsDimension=\"2\"><gml:pos>820001 810001</gml:pos></gml:Point></gml:pointProperty>"
			"</fme:item></gml:featureMember></gml:FeatureCollection>"), Map::DRAW_LAYER_POINT, false) &&
			Check(CSTR(
			"<gml:FeatureCollection><gml:featureMember><fme:item>"
			"<fme:id>1</fme:id><fme:empty/><fme:last>after</fme:last>"
			"<gml:surfaceProperty><gml:Surface srsName=\"EPSG:2326\" srsDimension=\"2\"><gml:patches><gml:PolygonPatch>"
			"<gml:exterior><gml:LinearRing><gml:posList>0 0 0 10 10 10 0 0</gml:posList></gml:LinearRing></gml:exterior>"
			"<gml:interior><gml:LinearRing><gml:posList>1 1 1 2 2 2 1 1</gml:posList></gml:LinearRing></gml:interior>"
			"</gml:PolygonPatch></gml:patches></gml:Surface></gml:surfaceProperty>"
			"</fme:item></gml:featureMember><gml:featureMember><fme:item>"
			"<fme:id>2</fme:id><fme:empty>value</fme:empty><fme:last>after</fme:last>"
			"<gml:surfaceProperty><gml:Surface srsName=\"EPSG:2326\" srsDimension=\"2\"><gml:patches><gml:PolygonPatch>"
			"<gml:exterior><gml:LinearRing><gml:posList>0 0 0 10 10 10 0 0</gml:posList></gml:LinearRing></gml:exterior>"
			"</gml:PolygonPatch></gml:patches></gml:Surface></gml:surfaceProperty>"
			"</fme:item></gml:featureMember></gml:FeatureCollection>"), Map::DRAW_LAYER_POLYGON, true);
	}
};

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	return GMLXMLTest::Run() ? 0 : 1;
}
