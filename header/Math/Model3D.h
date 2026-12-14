#ifndef _SM_MATH_MODEL3D
#define _SM_MATH_MODEL3D
#include "Data/ArrayListNN.hpp"
#include "IO/ParsedObject.h"
#include "Math/Coord2DDbl.h"
#include "Math/Vector3D.h"

namespace Media
{
	class RasterImage;
}

namespace Math
{
	class Model3D : public IO::ParsedObject
	{
	public:
		enum class TextureStatus
		{
			Loaded,
			NoParser,
			NotFound,
			DecodeFailed,
			Unsupported
		};

		struct Texture
		{
			NN<Text::String> name;
			Optional<Media::RasterImage> image;
			TextureStatus status;
			Bool repeatU;
			Bool repeatV;

			Texture(Text::CStringNN name, Optional<Media::RasterImage> image, TextureStatus status, Bool repeatU, Bool repeatV);
			~Texture();
		};

		enum class ItemType
		{
			Triangle
		};
		struct ModelItem
		{
			UInt32 elementId;
			ItemType type;
		};

		struct TriangleTexture
		{
			// UVs use the source format's convention; textureIndex is INVALID_INDEX if untextured.
			Math::Coord2DDbl uv[3];
			UIntOS textureIndex;
			Bool hasUV;
		};

		struct Triangle : public ModelItem
		{
			Vector3D pt1;
			Vector3D pt2;
			Vector3D pt3;
			TriangleTexture texture;
		};

	private:
		Data::ArrayListNN<ModelItem> itemList;
		Data::ArrayListNN<Texture> textures;
		Vector3D minPt;
		Vector3D maxPt;

	public:
		Model3D(NN<Text::String> sourceName);
		virtual ~Model3D();

		virtual IO::ParserType GetParserType() const;
		void AddTriangle(Vector3D pt1, Vector3D pt2, Vector3D pt3, UInt32 elementId);
		void AddTriangle(Vector3D pt1, Vector3D pt2, Vector3D pt3, UInt32 elementId, const TriangleTexture &texture);
		// Ownership of image is transferred to the model.
		UIntOS AddTexture(Text::CStringNN name, Optional<Media::RasterImage> image, TextureStatus status, Bool repeatU, Bool repeatV);
		UIntOS GetTextureCount() const;
		Optional<Texture> GetTexture(UIntOS index) const;
		UIntOS GetCount() const;
		NN<ModelItem> GetItemNoCheck(UIntOS index) const;
		void GetBounds(OutParam<Vector3D> minPt, OutParam<Vector3D> maxPt) const;
	};
}

#endif