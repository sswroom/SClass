#include "Stdafx.h"
#include "AI/AIMapSourceTool.h"
#include "AI/AISession.h"
#include "Data/ByteBuffer.h"
#include "IO/FileStream.h"
#include "Text/JSONBuilder.h"

AI::AIMapSourceTool::AIMapSourceTool(Text::CStringNN fileName) : sources(nullptr), maxToolSize(8192)
{
	IO::FileStream file(fileName, IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
	if (file.IsError())
		return;
	UInt64 size = file.GetLength();
	if (file.IsError() || size == 0 || size > 8 * 1024 * 1024)
		return;
	Data::ByteBuffer data((UIntOS)size);
	UIntOS readSize = 0;
	while (readSize < (UIntOS)size)
	{
		UIntOS count = file.Read(data.SubArray(readSize));
		if (count == 0)
			break;
		readSize += count;
	}
	if (file.IsError() || readSize != size || file.GetLength() != size)
		return;
	NN<Text::JSONBase> root;
	if (!Text::JSONBase::ParseJSONBytesComplete(data.AsByteArray()).SetTo(root))
		return;
	if (root->GetType() != Text::JSONType::Array)
	{
		root->EndUse();
		return;
	}
	NN<Text::JSONArray> sources = NN<Text::JSONArray>::ConvertFrom(root);
	UIntOS i = 0;
	while (i < sources->GetArrayLength())
	{
		NN<Text::JSONObject> source;
		NN<Text::String> name;
		NN<Text::String> type;
		NN<Text::String> url;
		NN<Text::String> value;
		if (!sources->GetArrayObject(i).SetTo(source) ||
			!source->GetObjectString(CSTR("name")).SetTo(name) || name->leng == 0 ||
			!source->GetObjectString(CSTR("type")).SetTo(type) ||
			!source->GetObjectString(CSTR("url")).SetTo(url) || url->leng == 0 ||
			!(type->Equals(UTF8STRC("WFS")) || type->Equals(UTF8STRC("WMS")) ||
			type->Equals(UTF8STRC("WMTS")) || type->Equals(UTF8STRC("XYZ")) ||
			type->Equals(UTF8STRC("GeoJSON")) || type->Equals(UTF8STRC("ESRIMapServer"))) ||
			(source->GetObjectValue(CSTR("description")).SetTo(root) && !source->GetObjectString(CSTR("description")).SetTo(value)) ||
			(source->GetObjectValue(CSTR("cql")).SetTo(root) &&
				(!source->GetObjectString(CSTR("cql")).SetTo(value) ||
				(!type->Equals(UTF8STRC("WFS")) && !type->Equals(UTF8STRC("WMS"))))))
		{
			sources->EndUse();
			return;
		}
		UIntOS j = 0;
		while (j < i)
		{
			NN<Text::JSONObject> other = sources->GetArrayObject(j++).Or(source);
			NN<Text::String> otherName;
			if (other->GetObjectString(CSTR("name")).SetTo(otherName) && otherName->Equals(name))
			{
				sources->EndUse();
				return;
			}
		}
		i++;
	}
	this->sources = sources;
}

AI::AIMapSourceTool::~AIMapSourceTool()
{
	NN<Text::JSONArray> sources;
	if (this->sources.SetTo(sources))
		sources->EndUse();
}

Bool AI::AIMapSourceTool::IsValid() const
{
	return !this->sources.IsNull();
}

Text::CStringNN AI::AIMapSourceTool::GetName() const
{
	return CSTR("map_source");
}

void AI::AIMapSourceTool::GetDescription(NN<Text::StringBuilderUTF8> sb) const
{
	sb->Append(CSTR("List configured map sources and show or remove layers on the user's session map. Use list to discover source names and descriptions, then show a source by name. Showing the same name replaces its previous filter. CQL is supported only for WFS and WMS. Layers persist across follow-up questions; remove a layer by name or clear the map when requested. list returns nextOffset for pagination."));
}

void AI::AIMapSourceTool::GetParameters(NN<Net::OpenAIToolParameters> parameters) const
{
	parameters->AddParameter(CSTR("action"), CSTR("list, show, remove, or clear"), Net::OpenAIToolParameterType::String, true);
	parameters->AddParameter(CSTR("name"), CSTR("Configured source name for show or displayed layer name for remove"), Net::OpenAIToolParameterType::String, false);
	parameters->AddParameter(CSTR("cql"), CSTR("Optional CQL filter for show, only for WFS or WMS; overrides the configured filter"), Net::OpenAIToolParameterType::String, false);
	parameters->AddParameter(CSTR("offset"), CSTR("Zero-based source offset for list, defaults to 0"), Net::OpenAIToolParameterType::Integer, false);
}

void AI::AIMapSourceTool::SetMaxToolSize(UIntOS maxToolSize)
{
	this->maxToolSize = maxToolSize;
}

Bool AI::AIMapSourceTool::Invoke(NN<Data::VariObject> input, NN<AISession> session)
{
	NN<Text::JSONArray> sources;
	if (!this->sources.SetTo(sources))
	{
		session->SetDataText(CSTR("Map sources are unavailable or invalid."));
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
	Bool list = action->Equals(UTF8STRC("list"));
	Bool show = action->Equals(UTF8STRC("show"));
	Bool remove = action->Equals(UTF8STRC("remove"));
	Bool clear = action->Equals(UTF8STRC("clear"));
	action->Release();
	if (list)
	{
		UInt32 offset = 0;
		if (input->HasItem(U8STR("offset")) && !GetUInt32(input, U8STR("offset"), offset))
		{
			session->SetDataText(CSTR("Invalid source offset."));
			return true;
		}
		Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
		json.ObjectBeginArray(CSTR("sources"));
		UIntOS i = offset;
		while (i < sources->GetArrayLength())
		{
			NN<Text::JSONObject> source;
			if (sources->GetArrayObject(i).SetTo(source))
			{
				Text::JSONBuilder entry(Text::JSONBuilder::OT_ARRAY);
				entry.ArrayBeginObject();
				entry.ObjectAdd(source);
				entry.ObjectEnd();
				UIntOS entryLength = entry.Build().leng - 2;
				if (json.GetLength() + entryLength + 40 > this->maxToolSize)
				{
					if (i == offset)
					{
						session->SetDataText(CSTR("Map source is too large for the tool result limit."));
						return true;
					}
					break;
				}
				json.ArrayBeginObject();
				json.ObjectAdd(source);
				json.ObjectEnd();
			}
			i++;
		}
		json.ArrayEnd();
		if (i < sources->GetArrayLength())
			json.ObjectAddUInt64(CSTR("nextOffset"), i);
		else
			json.ObjectAddNull(CSTR("nextOffset"));
		session->SetDataText(json.Build());
		return true;
	}
	if (clear)
	{
		session->ClearMapLayers();
		session->SetDataText(CSTR("All map layers removed from the session."));
		return true;
	}
	if (!show && !remove)
	{
		session->SetDataText(CSTR("Invalid action; use list, show, remove, or clear."));
		return true;
	}
	NN<Text::String> name;
	if (!input->GetItem(U8STR("name")).SetTo(item) ||
		(item->GetItemType() != Data::VariItem::ItemType::Str && item->GetItemType() != Data::VariItem::ItemType::CStr) ||
		!item->GetAsNewString().SetTo(name))
	{
		session->SetDataText(CSTR("Missing or invalid layer name."));
		return true;
	}
	if (remove)
	{
		Bool removed = session->RemoveMapLayer(name->ToCString());
		name->Release();
		session->SetDataText(removed ? CSTR("Map layer removed from the session.") : CSTR("Layer is not displayed in this session."));
		return true;
	}
	UIntOS i = 0;
	NN<Text::JSONObject> source;
	NN<Text::String> sourceName;
	Bool found = false;
	while (i < sources->GetArrayLength())
	{
		if (sources->GetArrayObject(i++).SetTo(source) && source->GetObjectString(CSTR("name")).SetTo(sourceName) && sourceName->Equals(name))
		{
			found = true;
			break;
		}
	}
	name->Release();
	if (!found)
	{
		session->SetDataText(CSTR("Unknown map source; list sources first."));
		return true;
	}
	NN<Text::String> type;
	NN<Text::String> url;
	if (!source->GetObjectString(CSTR("type")).SetTo(type) || !source->GetObjectString(CSTR("url")).SetTo(url))
	{
		session->SetDataText(CSTR("Invalid map source."));
		return true;
	}
	NN<Text::String> filter;
	Optional<Text::String> cql = source->GetObjectString(CSTR("cql"));
	if (input->HasItem(U8STR("cql")))
	{
		if (!input->GetItem(U8STR("cql")).SetTo(item) ||
			(item->GetItemType() != Data::VariItem::ItemType::Str && item->GetItemType() != Data::VariItem::ItemType::CStr) ||
			!item->GetAsNewString().SetTo(filter))
		{
			session->SetDataText(CSTR("Invalid CQL filter."));
			return true;
		}
		if (!type->Equals(UTF8STRC("WFS")) && !type->Equals(UTF8STRC("WMS")))
		{
			filter->Release();
			session->SetDataText(CSTR("CQL filters are supported only for WFS and WMS."));
			return true;
		}
		session->SetMapLayer(sourceName->ToCString(), type->ToCString(), url->ToCString(), filter->ToCString());
		filter->Release();
	}
	else
	{
		if (cql.SetTo(filter))
			session->SetMapLayer(sourceName->ToCString(), type->ToCString(), url->ToCString(), filter->ToCString());
		else
			session->SetMapLayer(sourceName->ToCString(), type->ToCString(), url->ToCString(), nullptr);
	}
	session->SetDataText(CSTR("Map layer shown in the session."));
	return true;
}
