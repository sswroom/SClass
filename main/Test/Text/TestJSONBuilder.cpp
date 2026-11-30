#include "Stdafx.h"
#include "Core/Core.h"
#include "Math/Geometry/MultiPoint.h"
#include "Math/Geometry/PointZ.h"
#include "Text/JSONBuilder.h"

static Bool SameJSON(Text::CStringNN actual, Text::CStringNN expected)
{
	NN<Text::JSONBase> actualJSON;
	NN<Text::JSONBase> expectedJSON;
	if (!Text::JSONBase::ParseJSONStr(actual).SetTo(actualJSON))
		return false;
	if (!Text::JSONBase::ParseJSONStr(expected).SetTo(expectedJSON))
	{
		actualJSON->EndUse();
		return false;
	}
	Text::StringBuilderUTF8 actualText;
	Text::StringBuilderUTF8 expectedText;
	actualJSON->ToJSONString(actualText);
	expectedJSON->ToJSONString(expectedText);
	Bool same = actualText.ToCString().Equals(expectedText.ToCString());
	actualJSON->EndUse();
	expectedJSON->EndUse();
	return same;
}

static Bool CheckMultiPoint(NN<Math::Geometry::MultiPoint> points, Text::CStringNN geometry)
{
	Text::JSONBuilder object(Text::JSONBuilder::OT_OBJECT);
	Text::JSONBuilder array(Text::JSONBuilder::OT_ARRAY);
	if (!object.ObjectAddGeometry(CSTR("geometry"), points) || !array.ArrayAddGeometry(points))
		return false;
	Text::StringBuilderUTF8 expectedObject;
	expectedObject.Append(CSTR("{\"geometry\":"));
	expectedObject.Append(geometry);
	expectedObject.AppendUTF8Char('}');
	Text::StringBuilderUTF8 expectedArray;
	expectedArray.AppendUTF8Char('[');
	expectedArray.Append(geometry);
	expectedArray.AppendUTF8Char(']');
	return SameJSON(object.Build(), expectedObject.ToCString()) && SameJSON(array.Build(), expectedArray.ToCString());
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Math::Geometry::MultiPoint points(4326);
	if (!CheckMultiPoint(points, CSTR("{\"type\":\"MultiPoint\",\"coordinates\":[]}")))
		return 1;
	NN<Math::Geometry::PointZ> pointZ;
	NEW_CLASSNN(pointZ, Math::Geometry::PointZ(4326, 1.25, -2.5, 100));
	points.AddGeometry(pointZ);
	if (!CheckMultiPoint(points, CSTR("{\"type\":\"MultiPoint\",\"coordinates\":[[1.25,-2.5]]}")))
		return 1;
	NN<Math::Geometry::Point> point;
	NEW_CLASSNN(point, Math::Geometry::Point(4326, -3.5, 4.25));
	points.AddGeometry(point);
	NEW_CLASSNN(point, Math::Geometry::Point(4326, 1.25, -2.5));
	points.AddGeometry(point);
	if (!CheckMultiPoint(points, CSTR("{\"type\":\"MultiPoint\",\"coordinates\":[[1.25,-2.5],[-3.5,4.25],[1.25,-2.5]]}")))
		return 1;
	return 0;
}
