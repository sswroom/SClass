#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Data/Compress/DracoDecoder.h"
#include "draco/compression/decode.h"

Bool Data::Compress::DracoDecoder::DecodeMesh(Data::ByteArrayR data, UInt32 positionId, UInt32 uvId, Bool hasUV, Data::ByteBuffer &positions, Data::ByteBuffer &uv, Data::ByteBuffer &indices)
{
	if (data.GetSize() == 0 || data.GetSize() > 536870912) return false;
	draco::DecoderBuffer buffer;
	buffer.Init((const char*)data.Arr().Ptr(), data.GetSize());
	draco::Decoder decoder;
	auto result = decoder.DecodeMeshFromBuffer(&buffer);
	if (!result.ok())
	{
		printf("DracoDecoder: %s\n", result.status().error_msg());
		return false;
	}
	std::unique_ptr<draco::Mesh> mesh = std::move(result).value();
	if (!mesh || mesh->num_points() == 0 || mesh->num_points() > 536870912 / 12 ||
		mesh->num_faces() == 0 || mesh->num_faces() > 536870912 / 12) return false;
	Optional<const draco::PointAttribute> optPosition = mesh->GetAttributeByUniqueId(positionId);
	Optional<const draco::PointAttribute> optUV = hasUV ? mesh->GetAttributeByUniqueId(uvId) : nullptr;
	NN<const draco::PointAttribute> position;
	NN<const draco::PointAttribute> uvAttribute;
	if (!optPosition.SetTo(position) || position->num_components() != 3 ||
		(hasUV && (!optUV.SetTo(uvAttribute) || uvAttribute->num_components() != 2))) return false;
	UIntOS count = mesh->num_points();
	positions.ChangeSizeAndIgnoreData(count * 12);
	if (hasUV) uv.ChangeSizeAndIgnoreData(count * 8);
	for (UIntOS i = 0; i < count; i++)
	{
		draco::PointIndex point((UInt32)i);
		draco::AttributeValueIndex mapped = position->mapped_index(point);
		Single xyz[3];
		if (mapped.value() >= position->size() || !position->ConvertValue(mapped, xyz)) return false;
		for (UIntOS k = 0; k < 3; k++) WriteLFloat(&positions[i * 12 + k * 4], xyz[k]);
		if (hasUV && optUV.SetTo(uvAttribute))
		{
			Single coords[2];
			mapped = uvAttribute->mapped_index(point);
			if (mapped.value() >= uvAttribute->size() || !uvAttribute->ConvertValue(mapped, coords)) return false;
			for (UIntOS k = 0; k < 2; k++) WriteLFloat(&uv[i * 8 + k * 4], coords[k]);
		}
	}
	UIntOS faceCount = mesh->num_faces();
	indices.ChangeSizeAndIgnoreData(faceCount * 12);
	for (UIntOS i = 0; i < faceCount; i++)
	{
		const draco::Mesh::Face &face = mesh->face(draco::FaceIndex((UInt32)i));
		for (UIntOS k = 0; k < 3; k++)
		{
			if (face[k].value() >= count) return false;
			WriteLUInt32(&indices[i * 12 + k * 4], face[k].value());
		}
	}
	return true;
}
