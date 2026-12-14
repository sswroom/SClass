#include "Stdafx.h"
#include "Data/ArrayListNative.hpp"
#include "Data/ByteBuffer.h"
#include "IO/DirectoryPackage.h"
#include "IO/Path.h"
#include "IO/StmData/MemoryDataRef.h"
#include "Math/Model3D.h"
#include "Media/ImageList.h"
#include "Parser/FileParser/FBXParser.h"
#include "Parser/ParserList.h"
#include "ufbx.h"

static Optional<Media::RasterImage> FBXParseTextureImage(NN<Parser::ParserList> parsers, NN<IO::StreamData> data)
{
	NN<Media::ImageList> images;
	if (!Optional<Media::ImageList>::ConvertFrom(parsers->ParseFileType(data, IO::ParserType::ImageList)).SetTo(images))
		return nullptr;
	Optional<Media::RasterImage> result = nullptr;
	NN<Media::Image> image;
	if (images->GetImage2(0, nullptr).SetTo(image) && image->GetImageType() == Media::ImageType::Raster)
	{
		result = NN<Media::RasterImage>::ConvertFrom(image);
		images->RemoveImage(0, false);
	}
	images.Delete();
	return result;
}

static UIntOS FBXLoadTexture(NN<Math::Model3D> model, const ufbx_texture &texture, Optional<Parser::ParserList> parsers, Optional<IO::PackageFile> pkgFile)
{
	ufbx_string path = texture.relative_filename.length ? texture.relative_filename : texture.filename;
	ufbx_string label = path.length ? path : texture.name;
	Text::CStringNN name((const UTF8Char*)label.data, label.length);
	Math::Model3D::TextureStatus status;
	Optional<Media::RasterImage> image = nullptr;
	NN<Parser::ParserList> nnparsers;
	if (texture.type != UFBX_TEXTURE_FILE)
	{
		status = Math::Model3D::TextureStatus::Unsupported;
	}
	else if (!parsers.SetTo(nnparsers))
	{
		status = Math::Model3D::TextureStatus::NoParser;
	}
	else if (texture.content.size > 0)
	{
		IO::StmData::MemoryDataRef data((const UInt8*)texture.content.data, texture.content.size);
		data.SetFullName(name);
		image = FBXParseTextureImage(nnparsers, data);
		status = image.NotNull() ? Math::Model3D::TextureStatus::Loaded : Math::Model3D::TextureStatus::DecodeFailed;
	}
	else
	{
		NN<IO::PackageFile> pkg;
		NN<IO::StreamData> data;
		Optional<IO::StreamData> optData = nullptr;
		if (path.length && pkgFile.SetTo(pkg))
		{
			Text::CStringNN relative((const UTF8Char*)path.data, path.length);
			optData = pkg->GetItemStmDataPathNew(relative);
			if (optData.IsNull())
			{
				UIntOS i = relative.leng;
				while (i > 0 && relative.v[i - 1] != '/' && relative.v[i - 1] != '\\')
					i--;
				if (i > 0 && i < relative.leng)
					optData = pkg->GetItemStmDataNew(relative.Substring(i));
			}
		}
		if (optData.SetTo(data))
		{
			image = FBXParseTextureImage(nnparsers, data);
			data.Delete();
			status = image.NotNull() ? Math::Model3D::TextureStatus::Loaded : Math::Model3D::TextureStatus::DecodeFailed;
		}
		else
		{
			status = Math::Model3D::TextureStatus::NotFound;
		}
	}
	return model->AddTexture(name, image, status, texture.wrap_u == UFBX_WRAP_REPEAT, texture.wrap_v == UFBX_WRAP_REPEAT);
}

Parser::FileParser::FBXParser::FBXParser()
{
	this->parsers = nullptr;
}

Parser::FileParser::FBXParser::~FBXParser()
{
}

Int32 Parser::FileParser::FBXParser::GetName()
{
	return *(Int32*)"FBXP";
}

void Parser::FileParser::FBXParser::SetParserList(Optional<Parser::ParserList> parsers)
{
	this->parsers = parsers;
}

void Parser::FileParser::FBXParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::Model3D)
		selector->AddFilter(CSTR("*.fbx"), CSTR("Autodesk FBX"));
}

IO::ParserType Parser::FileParser::FBXParser::GetParserType()
{
	return IO::ParserType::Model3D;
}

Optional<IO::ParsedObject> Parser::FileParser::FBXParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	if (targetType != IO::ParserType::Unknown && targetType != IO::ParserType::Model3D)
		return nullptr;
	if (!fd->GetFullName()->EndsWithICase(UTF8STRC(".fbx")) &&
		!(hdr.GetSize() >= 21 && Text::StrEqualsC(hdr.Arr(), 21, UTF8STRC("Kaydara FBX Binary  \0"))) &&
		!(hdr.GetSize() >= 5 && Text::StrEqualsC(hdr.Arr(), 5, UTF8STRC("; FBX"))))
		return nullptr;

	UInt64 fileSize = fd->GetDataSize();
	if (fileSize == 0 || fileSize > 536870912)
		return nullptr;
	Data::ByteBuffer buff((UIntOS)fileSize);
	if (fd->GetRealData(0, (UIntOS)fileSize, buff) != (UIntOS)fileSize)
		return nullptr;

	ufbx_load_opts opts = {};
	opts.file_format = UFBX_FILE_FORMAT_FBX;
	opts.ignore_animation = true;
	opts.index_error_handling = UFBX_INDEX_ERROR_HANDLING_ABORT_LOADING;
	ufbx_scene *scene = ufbx_load_memory(buff.Arr().Ptr(), buff.GetSize(), &opts, nullptr);
	if (!scene)
		return nullptr;

	NN<Math::Model3D> model;
	NEW_CLASSNN(model, Math::Model3D(fd->GetFullName()));
	Optional<IO::DirectoryPackage> dirPkg = nullptr;
	if (pkgFile.IsNull() && fd->IsFullFile())
	{
		NN<Text::String> fullName = fd->GetFullFileName();
		UIntOS sep = fullName->LastIndexOf(IO::Path::PATH_SEPERATOR);
		if (sep != INVALID_INDEX)
		{
			UIntOS dirLength = sep;
			if (sep == 0 || (sep == 2 && fullName->v[1] == ':'))
				dirLength++;
			NEW_CLASSOPT(dirPkg, IO::DirectoryPackage(Text::CStringNN(fullName->v, dirLength)));
			pkgFile = dirPkg;
		}
	}
	Data::ArrayListNative<UIntOS> textureIndices;
	for (UIntOS i = 0; i < scene->textures.count; i++)
		textureIndices.Add(INVALID_INDEX);
	Bool valid = true;
	for (UIntOS i = 0; i < scene->nodes.count && valid; i++)
	{
		const ufbx_node *node = scene->nodes.data[i];
		const ufbx_mesh *mesh = node->mesh;
		if (!mesh || mesh->num_triangles == 0)
			continue;
		if (mesh->max_face_triangles > (UIntOS)-1 / (3 * sizeof(UInt32)))
		{
			valid = false;
			break;
		}
		UIntOS indexCount = mesh->max_face_triangles * 3;
		UnsafeArray<UInt32> indices = MemAllocArr(UInt32, indexCount);
		for (UIntOS j = 0; j < mesh->faces.count && valid; j++)
		{
			ufbx_face face = mesh->faces.data[j];
			if (face.num_indices < 3)
				continue;
			UIntOS triCount = ufbx_triangulate_face(indices.Ptr(), indexCount, mesh, face);
			if (triCount != face.num_indices - 2)
			{
				valid = false;
				break;
			}
			const ufbx_texture *texture = nullptr;
			UIntOS materialIndex = mesh->face_material.count > j ? mesh->face_material.data[j] : 0;
			if (materialIndex < node->materials.count)
			{
				const ufbx_material *material = node->materials.data[materialIndex];
				if (material)
				{
					texture = material->fbx.diffuse_color.texture;
					if (!texture)
						texture = material->pbr.base_color.texture;
				}
			}
			Math::Model3D::TriangleTexture triTexture = {};
			triTexture.textureIndex = INVALID_INDEX;
			const ufbx_vertex_vec2 *uv = &mesh->vertex_uv;
			if (texture)
			{
				UIntOS textureId = texture->typed_id;
				if (textureId >= textureIndices.GetCount())
				{
					valid = false;
					break;
				}
				if (textureIndices.GetItem(textureId) == INVALID_INDEX)
					textureIndices.SetItem(textureId, FBXLoadTexture(model, *texture, this->parsers, pkgFile));
				triTexture.textureIndex = textureIndices.GetItem(textureId);
				if (texture->uv_set.length > 0)
				{
					uv = nullptr;
					for (UIntOS u = 0; u < mesh->uv_sets.count; u++)
					{
						const ufbx_uv_set &uvSet = mesh->uv_sets.data[u];
						if (Text::StrEqualsC((const UTF8Char*)uvSet.name.data, uvSet.name.length, (const UTF8Char*)texture->uv_set.data, texture->uv_set.length))
						{
							uv = &uvSet.vertex_uv;
							break;
						}
					}
				}
			}
			triTexture.hasUV = uv && uv->exists;
			for (UIntOS k = 0; k < triCount; k++)
			{
				ufbx_vec3 p1 = ufbx_transform_position(&node->geometry_to_world, ufbx_get_vertex_vec3(&mesh->vertex_position, indices[k * 3]));
				ufbx_vec3 p2 = ufbx_transform_position(&node->geometry_to_world, ufbx_get_vertex_vec3(&mesh->vertex_position, indices[k * 3 + 1]));
				ufbx_vec3 p3 = ufbx_transform_position(&node->geometry_to_world, ufbx_get_vertex_vec3(&mesh->vertex_position, indices[k * 3 + 2]));
				if (triTexture.hasUV)
				{
					for (UIntOS n = 0; n < 3; n++)
					{
						ufbx_vec2 v = ufbx_get_vertex_vec2(uv, indices[k * 3 + n]);
						if (texture && texture->has_uv_transform)
						{
							ufbx_vec3 transformed = ufbx_transform_position(&texture->uv_to_texture, ufbx_vec3{v.x, v.y, 0});
							v.x = transformed.x;
							v.y = transformed.y;
						}
						triTexture.uv[n] = Math::Coord2DDbl(v.x, v.y);
					}
				}
				model->AddTriangle(Math::Vector3D(p1.x, p1.y, p1.z), Math::Vector3D(p2.x, p2.y, p2.z), Math::Vector3D(p3.x, p3.y, p3.z), node->element_id, triTexture);
			}
		}
		MemFreeArr(indices);
	}
	dirPkg.Delete();
	ufbx_free_scene(scene);
	if (!valid || model->GetCount() == 0)
	{
		model.Delete();
		return nullptr;
	}
	return model;
}
