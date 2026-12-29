#ifndef _SM_MAP_LEICA_LEICALEVELFILE
#define _SM_MAP_LEICA_LEICALEVELFILE
#include "Data/ArrayListNative.hpp"
#include "Data/StringMapNN.hpp"
#include "Map/Leica/LeicaGSIFile.h"

namespace Map
{
	namespace Leica
	{
		class LeicaLevelFile : public Map::Leica::LeicaGSIFile
		{
		public:
			typedef struct
			{
				Int32 horizonalDistance;
				Int32 heightDiff;
				Int32 distExtra[2];
			} Measurement;

			typedef struct
			{
				Int32 elevation;
				Int32 distExtra[2];
			} HeightMeasure;
		private:
			typedef struct
			{
				NN<Text::String> pointName;
				Measurement backPoint;
				Measurement interPoint;
				Measurement forePoint;
				HeightMeasure height;
			} LevelPoint;
		private:
			Data::StringMapNN<LevelPoint> pointMap;
			Data::ArrayListNN<LevelPoint> pointList;
			Double startLevel;
			Double endLevel;

		public:
			LeicaLevelFile();
			virtual ~LeicaLevelFile();

			void AddPointHeight(Text::CStringNZ pointName, NN<HeightMeasure> height);
			void AddMeasurement(Text::CStringNZ pointName, NN<Measurement> point, UTF8Char pointId);
			void SetStartLevel(Double startLevel);
			void SetEndLevel(Double endLevel);

			virtual FileType GetFileType();
			virtual Bool ExportExcel(NN<IO::SeekableStream> stm, Text::CStringNZ fileName);

			UIntOS GetPointCnt();
			Text::CString GetPointName(UIntOS index);
			Optional<const Measurement> GetPointBack(UIntOS index);
			Optional<const Measurement> GetPointInter(UIntOS index);
			Optional<const Measurement> GetPointFore(UIntOS index);
			Optional<const HeightMeasure> GetPointHeight(UIntOS index);

			Bool CalcPointLevs(NN<Data::ArrayListNative<Double>> calcLevs, NN<Data::ArrayListNative<Double>> adjLevS, NN<Data::ArrayListNative<Double>> adjLevD);

			static void ClearMeasurement(NN<Measurement> measure);
			static void ClearHeight(NN<HeightMeasure> height);
		};
	}
}
#endif
