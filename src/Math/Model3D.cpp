#include "Stdafx.h"
#include "Math/Model3D.h"
#include "Media/RasterImage.h"

Math::Model3D::Texture::Texture(Text::CStringNN name, Optional<Media::RasterImage> image, TextureStatus status, Bool repeatU, Bool repeatV)
{
	this->name = Text::String::New(name);
	this->image = image;
	this->status = status;
	this->repeatU = repeatU;
	this->repeatV = repeatV;
}

Math::Model3D::Texture::~Texture()
{
	this->name->Release();
	this->image.Delete();
}

Math::Model3D::Model3D(NN<Text::String> sourceName) : IO::ParsedObject(sourceName)
{
	this->minPt = nullptr;
	this->maxPt = nullptr;
}

Math::Model3D::~Model3D()
{
	this->itemList.DeleteAll();
	this->textures.DeleteAll();
}

IO::ParserType Math::Model3D::GetParserType() const
{
	return IO::ParserType::Model3D;
}

void Math::Model3D::AddTriangle(Vector3D pt1, Vector3D pt2, Vector3D pt3, UInt32 elementId)
{
	TriangleTexture texture;
	texture.uv[0] = Math::Coord2DDbl(0, 0);
	texture.uv[1] = Math::Coord2DDbl(0, 0);
	texture.uv[2] = Math::Coord2DDbl(0, 0);
	texture.textureIndex = INVALID_INDEX;
	texture.hasUV = false;
	this->AddTriangle(pt1, pt2, pt3, elementId, texture);
}

void Math::Model3D::AddTriangle(Vector3D pt1, Vector3D pt2, Vector3D pt3, UInt32 elementId, const TriangleTexture &texture)
{
	NN<Triangle> tri;
	NEW_CLASSNN(tri, Triangle());
	tri->pt1 = pt1;
	tri->pt2 = pt2;
	tri->pt3 = pt3;
	tri->elementId = elementId;
	tri->type = ItemType::Triangle;
	tri->texture = texture;
	if (this->itemList.IsEmpty())
	{
		this->minPt = this->maxPt = pt1;
	}
	this->minPt = this->minPt.Min(pt1).Min(pt2).Min(pt3);
	this->maxPt = this->maxPt.Max(pt1).Max(pt2).Max(pt3);
	this->itemList.Add(tri);
}

UIntOS Math::Model3D::AddTexture(Text::CStringNN name, Optional<Media::RasterImage> image, TextureStatus status, Bool repeatU, Bool repeatV)
{
	NN<Texture> texture;
	NEW_CLASSNN(texture, Texture(name, image, status, repeatU, repeatV));
	return this->textures.Add(texture);
}

UIntOS Math::Model3D::GetTextureCount() const
{
	return this->textures.GetCount();
}

Optional<Math::Model3D::Texture> Math::Model3D::GetTexture(UIntOS index) const
{
	return this->textures.GetItem(index);
}

UIntOS Math::Model3D::GetCount() const
{
	return this->itemList.GetCount();
}

NN<Math::Model3D::ModelItem> Math::Model3D::GetItemNoCheck(UIntOS index) const
{
	return this->itemList.GetItemNoCheck(index);
}

void Math::Model3D::GetBounds(OutParam<Vector3D> minPt, OutParam<Vector3D> maxPt) const
{
	minPt.Set(this->minPt);
	maxPt.Set(this->maxPt);
}