#ifndef _SM_PARSER_FILEPARSER_IFCPARSER
#define _SM_PARSER_FILEPARSER_IFCPARSER
#include "Data/ArrayListA.hpp"
#include "Data/ArrayListNative.hpp"
#include "Data/ArrayListObj.hpp"
#include "IO/FileParser.h"
#include "Math/Model3D.h"
#include "Math/Transform.h"

namespace Parser
{
	namespace FileParser
	{
		class IFCParser : public IO::FileParser
		{
		public:
			struct IFCEntity
			{
				UInt32 id;
				Text::CStringNZ type;
				Data::ArrayListObj<Text::CStringOptNZ> args;
			};

			static void SplitArgs(NN<Data::ArrayListObj<Text::CStringOptNZ>> args, Text::CStringNZ s);
		private:
			static UInt32 ParseUInt(Text::CStringNZ s);
		public:
			static void ParseEntities(NN<Data::ArrayListNN<IFCEntity>> entities, Data::ByteArrayR data);
			static Optional<IFCEntity> Find(NN<Data::ArrayListNN<IFCEntity>> entities, UInt32 id);
			static UInt32 Ref(Text::CStringOptNZ s);
			static Data::ArrayListNative<UInt32> Refs(Text::CStringOptNZ s);
		private:
			static Double Number(Text::CStringOptNZ s);
		public:
			static Data::ArrayListNative<Double> Numbers(Text::CStringOptNZ s);
			static Math::Vector3D GetPoint(NN<Data::ArrayListNN<IFCEntity>> entities, UInt32 id);
			static Math::Vector3D GetDirection(NN<Data::ArrayListNN<IFCEntity>> entities, UInt32 id, Math::Vector3D defVal);
			static Math::Transform GetAxisPlacement(NN<Data::ArrayListNN<IFCEntity>> entities, UInt32 id);
			static Math::Transform GetObjectPlacement(NN<Data::ArrayListNN<IFCEntity>> entities, UInt32 id, UInt32 depth);
			static void AddPolygon(NN<Math::Model3D> model, NN<Data::ArrayListA<Math::Vector3D>> points, const Math::Transform &t, UInt32 elementId);
			static Data::ArrayListA<Math::Vector3D> GetProfilePoints(NN<Data::ArrayListNN<IFCEntity>> entities, UInt32 profileId);
			static void ParseExtrusion(NN<Math::Model3D> model, NN<Data::ArrayListNN<IFCEntity>> entities, NN<IFCEntity> solid, const Math::Transform &productT, UInt32 elementId);
			static void ParseFacetedBrep(NN<Math::Model3D> model, NN<Data::ArrayListNN<IFCEntity>> entities, UInt32 brepId, const Math::Transform &t, UInt32 elementId);
			static Data::ArrayListA<Math::Vector3D> GetPointList3D(NN<Data::ArrayListNN<IFCEntity>> entities, UInt32 listId);
			static void ParseTriangulatedFaceSet(NN<Math::Model3D> model, NN<Data::ArrayListNN<IFCEntity>> entities, NN<IFCEntity> faceSet, const Math::Transform &t, UInt32 elementId);
			static void ParsePolygonalFaceSet(NN<Math::Model3D> model, NN<Data::ArrayListNN<IFCEntity>> entities, NN<IFCEntity> faceSet, const Math::Transform &t, UInt32 elementId);
			static Math::Transform GetMappingTarget(NN<Data::ArrayListNN<IFCEntity>> entities, UInt32 id);
			static void ParseItem(NN<Math::Model3D> model, NN<Data::ArrayListNN<IFCEntity>> entities, UInt32 itemId, const Math::Transform &t, UInt32 elementId, UInt32 depth);
			static void ParseModel(NN<Math::Model3D> model, NN<Data::ArrayListNN<IFCEntity>> entities);
		public:
			IFCParser();
			virtual ~IFCParser();

			virtual Int32 GetName();
			virtual void PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t);
			virtual IO::ParserType GetParserType();
			virtual Optional<IO::ParsedObject> ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr);
		};
	}
}

#endif