#include "Stdafx.h"
#include "AI/AISession.h"
#include "AI/AISheetNoTool.h"
#include "Map/MapLayerCollection.h"
#include "Text/JSONBuilder.h"

Bool AI::AISheetNoTool::ParseSheetNo(Text::CStringNN name, UInt32 maxNumber, OutParam<UInt32> key)
{
	UIntOS i = 0;
	UInt32 nn = 0;
	UInt32 yy = 0;
	UIntOS digits = 0;
	while (i < name.leng && name.v[i] >= '0' && name.v[i] <= '9' && digits < 2)
	{
		nn = nn * 10 + (UInt32)(name.v[i++] - '0');
		digits++;
	}
	if (digits == 0 || nn < 1 || nn > maxNumber || i + 4 >= name.leng || name.v[i++] != '-')
		return false;
	UTF8Char ns = name.v[i++];
	UTF8Char ew = name.v[i++];
	if (ns >= 'a' && ns <= 'z') ns -= 32;
	if (ew >= 'a' && ew <= 'z') ew -= 32;
	if ((ns != 'N' && ns != 'S') || (ew != 'E' && ew != 'W') || name.v[i++] != '-')
		return false;
	digits = 0;
	while (i < name.leng && name.v[i] >= '0' && name.v[i] <= '9' && digits < 2)
	{
		yy = yy * 10 + (UInt32)(name.v[i++] - '0');
		digits++;
	}
	if (digits == 0 || yy < 1 || yy > 25 || i + 1 != name.leng)
		return false;
	UTF8Char z = name.v[i];
	if (z >= 'a' && z <= 'z') z -= 32;
	if (z < 'A' || z > 'D')
		return false;
	key.Set((((nn * 2 + (ns == 'S' ? 1 : 0)) * 2 + (ew == 'E' ? 1 : 0)) * 26 + yy) * 4 + (UInt32)(z - 'A'));
	return true;
}

Bool AI::AISheetNoTool::LoadLayer(NN<Map::MapDrawLayer> layer)
{
	if (layer->GetObjectClass() == Map::MapDrawLayer::OC_MAP_LAYER_COLL)
	{
		NN<Map::MapLayerCollection> coll = NN<Map::MapLayerCollection>::ConvertFrom(layer);
		UIntOS i = 0;
		NN<Map::MapDrawLayer> child;
		while (i < coll->GetCount())
		{
			if (coll->GetItem(i++).SetTo(child))
			{
				Bool ok = this->LoadLayer(child);
				if (this->foundLayer)
					return ok;
			}
		}
		return false;
	}
	if (layer->IsError())
		return false;
	UTF8Char buff[512];
	UnsafeArray<UTF8Char> end;
	UIntOS col = 0;
	while (col < layer->GetColumnCnt())
	{
		if (layer->GetColumnName(buff, col).SetTo(end) && CSTRZP(buff, end).EqualsICase(CSTR("SHEETNO")))
			break;
		col++;
	}
	if (col == layer->GetColumnCnt())
		return false;
	this->foundLayer = true;
	this->srid = layer->GetCoordinateSystem()->GetSRID();
	Data::ArrayListInt64 ids;
	Optional<Map::NameArray> names;
	layer->GetAllObjectIds(ids, names);
	NN<Map::GetObjectSess> sess = layer->BeginGetObject();
	Text::StringBuilderUTF8 sb;
	UIntOS i = 0;
	Bool ok = true;
	while (i < ids.GetCount())
	{
		Int64 id = ids.GetItem(i++);
		sb.ClearStr();
		UInt32 key;
		NN<Math::Geometry::Vector2D> vec;
		if (!layer->GetString(sb, names, id, col) || !ParseSheetNo(sb.ToCString(), 99, key))
		{
			ok = false;
			break;
		}
		if (!ParseSheetNo(sb.ToCString(), 16, key))
		{
			this->excludedSheets++;
			continue;
		}
		if (!layer->GetNewVectorById(sess, id).SetTo(vec))
		{
			ok = false;
			break;
		}
		if (vec->GetVectorType() != Math::Geometry::Vector2D::VectorType::Polygon &&
			vec->GetVectorType() != Math::Geometry::Vector2D::VectorType::MultiPolygon)
		{
			vec.Delete();
			ok = false;
			break;
		}
		NN<Sheet> sheet = MemAllocNN(Sheet);
		sheet->name = Text::String::New(sb.ToCString());
		sheet->geometry = vec;
		sheet->bounds = vec->GetBounds();
		sheet->key = key;
		this->sheets.Add(sheet);
	}
	layer->EndGetObject(sess);
	layer->ReleaseNameArr(names);
	return ok && this->sheets.GetCount() > 0;
}

AI::AISheetNoTool::AISheetNoTool(NN<Map::MapDrawLayer> layer) : srid(0), maxToolSize(8192), excludedSheets(0), valid(false), foundLayer(false)
{
	this->valid = this->LoadLayer(layer);
}

AI::AISheetNoTool::~AISheetNoTool()
{
	UIntOS i = this->sheets.GetCount();
	while (i-- > 0)
	{
		NN<Sheet> sheet = this->sheets.GetItemNoCheck(i);
		sheet->name->Release();
		sheet->geometry.Delete();
		MemFreeNN(sheet);
	}
}

Text::CStringNN AI::AISheetNoTool::GetName() const
{
	return CSTR("sheet_no");
}

void AI::AISheetNoTool::GetDescription(NN<Text::StringBuilderUTF8> sb) const
{
	sb->Append(CSTR("Find sheet numbers containing or touching a point, or find sheet boundaries by sheet number. Coordinates and boundary geometry use the index layer's SRID (returned as srid), with X as longitude/easting and Y as latitude/northing. Use coordinate_system to convert points if necessary. Sheet numbers have the form nn-xx-yyz: nn 1-16, xx NW/NE/SW/SE, yy 1-25, z A-D. Case and leading zeroes are ignored. Results are JSON with matches and nextOffset; use offset for subsequent pages. Boundary geometries are GeoJSON-style polygons in the layer SRID, not necessarily WGS84. Shared edges can return multiple sheets."));
	sb->Append(CSTR(" Index layer SRID: "));
	sb->AppendU32(this->srid);
	sb->Append(CSTR(". Index sheets with nn outside 1-16 are excluded; results report excludedSheets."));
}

void AI::AISheetNoTool::GetParameters(NN<Net::OpenAIToolParameters> parameters) const
{
	parameters->AddParameter(CSTR("action"), CSTR("find_point or get_boundary"), Net::OpenAIToolParameterType::String, true);
	parameters->AddParameter(CSTR("x"), CSTR("Point longitude or easting in the layer SRID, for find_point"), Net::OpenAIToolParameterType::Number, false);
	parameters->AddParameter(CSTR("y"), CSTR("Point latitude or northing in the layer SRID, for find_point"), Net::OpenAIToolParameterType::Number, false);
	parameters->AddParameter(CSTR("sheetNo"), CSTR("Sheet number for get_boundary, e.g. 9-NW-14D"), Net::OpenAIToolParameterType::String, false);
	parameters->AddParameter(CSTR("offset"), CSTR("Zero-based match offset, defaults to 0; use nextOffset from the previous page"), Net::OpenAIToolParameterType::Integer, false);
}

void AI::AISheetNoTool::SetMaxToolSize(UIntOS maxToolSize)
{
	this->maxToolSize = maxToolSize;
}

Bool AI::AISheetNoTool::Invoke(NN<Data::VariObject> input, NN<AISession> session)
{
	if (!this->valid)
	{
		session->SetDataText(CSTR("Sheet index is unavailable or contains invalid sheet numbers or geometries."));
		return true;
	}
	NN<Data::VariItem> item;
	NN<Text::String> action;
	if (!input->GetItem(U8STR("action")).SetTo(item) ||
		(item->GetItemType() != Data::VariItem::ItemType::Str && item->GetItemType() != Data::VariItem::ItemType::CStr) ||
		!item->GetAsNewString().SetTo(action))
	{
		session->SetDataText(CSTR("Missing or invalid action."));
		return true;
	}
	Bool point = action->Equals(UTF8STRC("find_point"));
	Bool boundary = action->Equals(UTF8STRC("get_boundary"));
	action->Release();
	if (!point && !boundary)
	{
		session->SetDataText(CSTR("Invalid action; use find_point or get_boundary."));
		return true;
	}
	UInt32 offset = 0;
	if (input->HasItem(U8STR("offset")) && !GetUInt32(input, U8STR("offset"), offset))
	{
		session->SetDataText(CSTR("Invalid match offset."));
		return true;
	}
	Double x = 0;
	Double y = 0;
	UInt32 key = 0;
	if (point)
	{
		if (!GetNumber(input, U8STR("x"), x) || !GetNumber(input, U8STR("y"), y))
		{
			session->SetDataText(CSTR("Invalid point coordinates."));
			return true;
		}
	}
	else
	{
		NN<Text::String> name;
		if (!input->GetItem(U8STR("sheetNo")).SetTo(item) ||
			(item->GetItemType() != Data::VariItem::ItemType::Str && item->GetItemType() != Data::VariItem::ItemType::CStr) ||
			!item->GetAsNewString().SetTo(name))
		{
			session->SetDataText(CSTR("Missing or invalid sheet number."));
			return true;
		}
		Bool parsed = ParseSheetNo(name->ToCString(), 16, key);
		name->Release();
		if (!parsed)
		{
			session->SetDataText(CSTR("Invalid sheet number."));
			return true;
		}
	}
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	json.ObjectAddUInt64(CSTR("srid"), this->srid);
	json.ObjectAddUInt64(CSTR("excludedSheets"), this->excludedSheets);
	json.ObjectBeginArray(CSTR("matches"));
	UIntOS matchIndex = 0;
	UIntOS added = 0;
	UIntOS i = 0;
	Bool more = false;
	Math::Coord2DDbl pos(x, y);
	while (i < this->sheets.GetCount())
	{
		NN<Sheet> sheet = this->sheets.GetItemNoCheck(i++);
		if (point ? !(sheet->bounds.InsideOrTouch(pos) && sheet->geometry->InsideOrTouch(pos)) : sheet->key != key)
			continue;
		if (matchIndex++ < offset)
			continue;
		if (added > 0 && json.GetLength() >= this->maxToolSize)
		{
			more = true;
			break;
		}
		json.ArrayBeginObject();
		json.ObjectAddStr(CSTR("sheetNo"), sheet->name);
		if (boundary && !json.ObjectAddGeometry(CSTR("geometry"), sheet->geometry))
		{
			session->SetDataText(CSTR("Failed to serialize sheet boundary."));
			return true;
		}
		json.ObjectEnd();
		added++;
	}
	json.ArrayEnd();
	if (more)
		json.ObjectAddUInt64(CSTR("nextOffset"), (UInt64)offset + added);
	else
		json.ObjectAddNull(CSTR("nextOffset"));
	session->SetDataText(json.Build());
	return true;
}

Bool AI::AISheetNoTool::IsValid() const
{
	return this->valid;
}
