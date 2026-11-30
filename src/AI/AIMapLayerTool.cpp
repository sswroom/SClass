#include "Stdafx.h"
#include "AI/AIMapLayerTool.h"
#include "AI/AISession.h"
#include "Data/UUID.h"
#include "IO/FileStream.h"
#include "IO/Path.h"
#include "Map/DrawMapRenderer.h"
#include "Map/ScaledMapView.h"
#include "Math/Math_C.h"
#include "Math/CSys/CoordinateSystemManager.h"
#include "Sync/MutexUsage.h"
#include "Text/JSONBuilder.h"

AI::AIMapLayerTool::AIMapLayerTool(NN<Media::DrawEngine> engine) : engine(engine), path(nullptr), maxToolSize(8192)
{
}

AI::AIMapLayerTool::~AIMapLayerTool()
{
	OPTSTR_DEL(this->path);
}

void AI::AIMapLayerTool::AddLayer(NN<Map::MapDrawLayer> layer)
{
	this->layers.Add(layer);
}

Text::CStringNN AI::AIMapLayerTool::GetName() const
{
	return CSTR("map_layer");
}

void AI::AIMapLayerTool::GetDescription(NN<Text::StringBuilderUTF8> sb) const
{
	sb->Append(CSTR("List configured map layers or render one layer as a PNG attachment. Bounds are in the supplied SRID, with X as longitude/easting and Y as latitude/northing. The image includes the requested bounds, with extra space as needed to preserve aspect ratio. Image width and height default to 1024 and 768 pixels and can each be set from 1 to 4096 pixels. Layer indices are zero-based. list_layers returns nextOffset for pagination and layer bounds in the layer SRID. Cassini-Soldner and some datum conversions are unsupported."));
}

void AI::AIMapLayerTool::GetParameters(NN<Net::OpenAIToolParameters> parameters) const
{
	parameters->AddParameter(CSTR("action"), CSTR("list_layers or render"), Net::OpenAIToolParameterType::String, true);
	parameters->AddParameter(CSTR("offset"), CSTR("First layer index for list_layers, defaults to 0"), Net::OpenAIToolParameterType::Integer, false);
	parameters->AddParameter(CSTR("layer"), CSTR("Zero-based layer index for render"), Net::OpenAIToolParameterType::Integer, false);
	parameters->AddParameter(CSTR("srid"), CSTR("SRID of the requested bounds and output map"), Net::OpenAIToolParameterType::Integer, false);
	parameters->AddParameter(CSTR("minX"), CSTR("Minimum longitude or easting"), Net::OpenAIToolParameterType::Number, false);
	parameters->AddParameter(CSTR("minY"), CSTR("Minimum latitude or northing"), Net::OpenAIToolParameterType::Number, false);
	parameters->AddParameter(CSTR("maxX"), CSTR("Maximum longitude or easting"), Net::OpenAIToolParameterType::Number, false);
	parameters->AddParameter(CSTR("maxY"), CSTR("Maximum latitude or northing"), Net::OpenAIToolParameterType::Number, false);
	parameters->AddParameter(CSTR("width"), CSTR("Image width in pixels, 1-4096; defaults to 1024"), Net::OpenAIToolParameterType::Integer, false);
	parameters->AddParameter(CSTR("height"), CSTR("Image height in pixels, 1-4096; defaults to 768"), Net::OpenAIToolParameterType::Integer, false);
}

void AI::AIMapLayerTool::SetMaxToolSize(UIntOS maxToolSize)
{
	this->maxToolSize = maxToolSize;
}

void AI::AIMapLayerTool::SetAttachmentPath(Text::CString path)
{
	Sync::MutexUsage usage(this->mut);
	OPTSTR_DEL(this->path);
	this->path = Text::String::NewOrNull(path);
}

Bool AI::AIMapLayerTool::Invoke(Text::CStringNN sessionId, NN<Data::VariObject> input, NN<AISession> session)
{
	Sync::MutexUsage usage(this->mut);
	NN<Data::VariItem> item;
	NN<Text::String> action;
	if (!input->GetItem(U8STR("action")).SetTo(item) ||
		(item->GetItemType() != Data::VariItem::ItemType::Str && item->GetItemType() != Data::VariItem::ItemType::CStr) ||
		!item->GetAsNewString().SetTo(action))
	{
		session->SetDataText(CSTR("Missing or invalid action."));
		return true;
	}
	Bool list = action->Equals(UTF8STRC("list_layers"));
	Bool render = action->Equals(UTF8STRC("render"));
	action->Release();
	if (list)
	{
		UInt32 offset = 0;
		if (input->HasItem(U8STR("offset")) && !GetUInt32(input, U8STR("offset"), offset))
		{
			session->SetDataText(CSTR("Invalid layer offset."));
			return true;
		}
		Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
		json.ObjectBeginArray(CSTR("layers"));
		UIntOS i = offset;
		while (i < this->layers.GetCount())
		{
			if (i > offset && json.GetLength() >= this->maxToolSize)
				break;
			NN<Map::MapDrawLayer> layer = this->layers.GetItemNoCheck(i);
			json.ArrayBeginObject();
			json.ObjectAddUInt64(CSTR("index"), i);
			json.ObjectAddStr(CSTR("name"), layer->GetName());
			json.ObjectAddUInt64(CSTR("srid"), layer->GetCoordinateSystem()->GetSRID());
			Math::RectAreaDbl bounds;
			if (layer->GetBounds(bounds))
			{
				json.ObjectAddFloat64(CSTR("minX"), bounds.min.x);
				json.ObjectAddFloat64(CSTR("minY"), bounds.min.y);
				json.ObjectAddFloat64(CSTR("maxX"), bounds.max.x);
				json.ObjectAddFloat64(CSTR("maxY"), bounds.max.y);
			}
			json.ObjectEnd();
			i++;
		}
		json.ArrayEnd();
		if (i < this->layers.GetCount())
			json.ObjectAddUInt64(CSTR("nextOffset"), i);
		else
			json.ObjectAddNull(CSTR("nextOffset"));
		session->SetDataText(json.Build());
		return true;
	}
	if (!render)
	{
		session->SetDataText(CSTR("Invalid action; use list_layers or render."));
		return true;
	}
	UInt32 index;
	UInt32 srid;
	Double minX, minY, maxX, maxY;
	NN<Map::MapDrawLayer> layer;
	if (!GetUInt32(input, U8STR("layer"), index) || !this->layers.GetItem(index).SetTo(layer) ||
		!GetUInt32(input, U8STR("srid"), srid) ||
		!GetNumber(input, U8STR("minX"), minX) || !GetNumber(input, U8STR("minY"), minY) ||
		!GetNumber(input, U8STR("maxX"), maxX) || !GetNumber(input, U8STR("maxY"), maxY) ||
		minX >= maxX || minY >= maxY)
	{
		session->SetDataText(CSTR("Invalid layer, SRID, or bounds."));
		return true;
	}
	UInt32 width = 1024;
	UInt32 height = 768;
	if ((input->HasItem(U8STR("width")) && !GetUInt32(input, U8STR("width"), width)) ||
		(input->HasItem(U8STR("height")) && !GetUInt32(input, U8STR("height"), height)) ||
		width == 0 || width > 4096 || height == 0 || height > 4096)
	{
		session->SetDataText(CSTR("Image width and height must be integers from 1 to 4096 pixels."));
		return true;
	}
	NN<Text::String> path;
	if (!this->path.SetTo(path) || path->leng == 0 || IO::Path::GetPathType(path->ToCString()) != IO::Path::PathType::Directory)
	{
		session->SetDataText(CSTR("Attachment directory is not available."));
		return true;
	}
	if (layer->IsError())
	{
		session->SetDataText(CSTR("The selected layer is not available."));
		return true;
	}
	NN<Math::CSys::CoordinateSystem> csys;
	if (!Math::CSys::CoordinateSystemManager::SRCreateCSys(srid).SetTo(csys))
	{
		session->SetDataText(CSTR("Unsupported SRID."));
		return true;
	}
	if (csys->GetCoordSysType() == Math::CSys::CoordinateSystem::CoordinateSystemType::CassiniSoldner ||
		(!csys->IsProjected() && (minY < -90 || maxY > 90 || minX < -180 || maxX > 180)))
	{
		csys.Delete();
		session->SetDataText(CSTR("Unsupported coordinate conversion or geographic bounds."));
		return true;
	}
	Double dx = maxX - minX;
	Double dy = maxY - minY;
	Double scale = dx / width;
	if (dy / height > scale)
		scale = dy / height;
	scale *= 72.0 / 0.0254;
	if (!csys->IsProjected())
		scale /= 0.000005;
	if (Math::IsNAN(scale) || Math::IsInfinity(scale) || scale > 100000000.0)
	{
		csys.Delete();
		session->SetDataText(CSTR("Bounds exceed the supported map scale."));
		return true;
	}
	NN<Media::DrawImage> image;
	if (!this->engine->CreateImage32({width, height}, Media::AT_ALPHA_ALL_FF).SetTo(image))
	{
		csys.Delete();
		session->SetDataText(CSTR("Failed to create map image."));
		return true;
	}
	Bool loading;
	Bool unsupported = false;
	{
		Map::MapEnv env(CSTR("AIMapLayer"), 0xffffffff, csys);
		env.AddFontStyle(CSTR("default"), CSTR("Arial"), 9, false, 0xff000000, 0, 0);
		env.AddLayer(nullptr, layer, false);
		Data::ArrayListNN<Map::MapDrawLayer> actualLayers;
		env.GetLayersInGroup(nullptr, actualLayers);
		NN<Math::CSys::GeographicCoordinateSystem> outputGeo = csys->IsProjected() ?
			NN<Math::CSys::ProjectedCoordinateSystem>::ConvertFrom(csys)->GetGeographicCoordinateSystem() :
			NN<Math::CSys::GeographicCoordinateSystem>::ConvertFrom(csys);
		UIntOS i = 0;
		while (i < actualLayers.GetCount())
		{
			NN<Math::CSys::CoordinateSystem> layerCSys = actualLayers.GetItemNoCheck(i++)->GetCoordinateSystem();
			if (layerCSys->GetCoordSysType() == Math::CSys::CoordinateSystem::CoordinateSystemType::CassiniSoldner)
			{
				unsupported = true;
				break;
			}
			NN<Math::CSys::GeographicCoordinateSystem> layerGeo = layerCSys->IsProjected() ?
				NN<Math::CSys::ProjectedCoordinateSystem>::ConvertFrom(layerCSys)->GetGeographicCoordinateSystem() :
				NN<Math::CSys::GeographicCoordinateSystem>::ConvertFrom(layerCSys);
			// The renderer's coordinate conversion treats equal ellipsoids as equal datums.
			if (layerGeo->Equals(outputGeo) && layerGeo->GetDatum()->srid != outputGeo->GetDatum()->srid)
			{
				unsupported = true;
				break;
			}
		}
		Media::ColorProfile color(Media::ColorProfile::CPT_SRGB);
		Map::DrawMapRenderer renderer(this->engine, env, color, nullptr, Map::DrawMapRenderer::DT_PIXELDRAW);
		Map::ScaledMapView view({(Double)width, (Double)height}, {minX + dx * 0.5, minY + dy * 0.5}, scale, csys->IsProjected());
		image->SetHDPI(96);
		image->SetVDPI(96);
		NN<Media::DrawBrush> brush = image->NewBrushARGB(0xffffffff);
		image->DrawRect({0, 0}, {(Double)width, (Double)height}, nullptr, brush);
		loading = !unsupported && renderer.DrawMap(image, view, nullptr);
		if (loading)
		{
			env.WaitForLoad(Data::Duration(10000));
			image->DrawRect({0, 0}, {(Double)width, (Double)height}, nullptr, brush);
			loading = renderer.DrawMap(image, view, nullptr);
		}
		if (unsupported)
		{
			this->engine->DeleteImage(image);
			session->SetDataText(CSTR("The layer's coordinate conversion is not supported."));
			return true;
		}
		image->DelBrush(brush);
	}
	if (loading)
	{
		this->engine->DeleteImage(image);
		session->SetDataText(CSTR("Map layer is still loading; image was not exported."));
		return true;
	}
	Data::UUID uuid;
	uuid.GenerateV4();
	Text::StringBuilderUTF8 name;
	name.Append(CSTR("map-"));
	uuid.ToString(name);
	name.Append(CSTR(".png"));
	Text::StringBuilderUTF8 filePath;
	filePath.Append(path);
	if (!filePath.EndsWith('/') && !filePath.EndsWith('\\'))
		filePath.AppendUTF8Char(IO::Path::PATH_SEPERATOR);
	filePath.Append(name.ToCString());
	Bool saved = false;
	Bool created = false;
	{
		IO::FileStream file(filePath.ToCString(), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
		if (!file.IsError())
		{
			created = true;
			saved = image->SavePng(file) > 0 && !file.IsError() && file.Flush() == 0;
		}
	}
	this->engine->DeleteImage(image);
	if (!saved)
	{
		if (created && !IO::Path::DeleteFile(filePath.ToString()))
			printf("AIMapLayerTool: failed to remove incomplete image\n");
		session->SetDataText(CSTR("Failed to save map image."));
		return true;
	}
	NN<Text::String> attachment = Text::String::New(name.ToCString());
	session->AddAttachment(attachment);
	attachment->Release();
	Text::StringBuilderUTF8 result;
	result.Append(CSTR("Map attachment added: "));
	result.Append(name.ToCString());
	session->SetDataText(result.ToCString());
	return true;
}
