#include "Stdafx.h"
#include "Core/Core.h"
#include "Core/ByteTool_C.h"
#include "Data/ByteBuffer.h"
#include "IO/StmData/FileData.h"
#include "IO/StmData/MemoryDataCopy.h"
#include "Map/TileMapLayer.h"
#include "Media/StaticImage.h"
#include "Media/TIFFTileMap.h"
#include "Parser/FileParser/TIFFParser.h"

class TestParserList : public Parser::ParserList
{
public:
	TestParserList() {}
};

static Bool TestTiles(NN<IO::StreamData> data, Bool sample, Bool rgb)
{
	TestParserList parsers;
	Parser::FileParser::TIFFParser parser;
	parser.SetParserList(parsers);
	Data::ByteBuffer hdr(256);
	data->GetRealData(0, hdr.GetSize(), hdr);
	NN<IO::ParsedObject> obj;
	if (!parser.ParseFileHdr(data, nullptr, IO::ParserType::Unknown, hdr).SetTo(obj) || obj->GetParserType() != IO::ParserType::MapLayer)
		return false;
	NN<Map::TileMapLayer> layer = NN<Map::TileMapLayer>::ConvertFrom(obj);
	NN<Map::TileMap> map = layer->GetTileMap();
	Math::RectAreaDbl bounds;
	Bool ok = map->GetTileType() == Map::TileMap::TileType::TIFF && map->GetBounds(bounds);
	if (sample)
	{
		ok = ok && map->GetMaxLevel() == 11 && map->GetCoordinateSystem()->GetSRID() == 2326 &&
			bounds.min.x > 800749 && bounds.max.x < 858501 && bounds.min.y > 801799 && bounds.max.y < 846201;
	}
	else
	{
		ok = ok && map->GetMaxLevel() == 0 && bounds.min.x == 100 && bounds.max.x == 119 &&
			bounds.min.y == 182 && bounds.max.y == 200;
	}
	Data::ArrayListT<Math::Coord2D<Int32>> ids;
	ok = ok && map->GetTileImageIDs(map->GetMaxLevel(), Math::RectAreaDbl(Math::Coord2DDbl(bounds.max.x + 1, bounds.min.y), Math::Coord2DDbl(bounds.max.x + 2, bounds.max.y)), ids) == 0;
	if (!sample)
	{
		ok = ok && map->GetTileImageIDs(0, bounds, ids) == 4;
		Data::ArrayListInt64 layerIds;
		ok = ok && layer->GetAllObjectIds(layerIds, nullptr) == 4;
		NN<Map::GetObjectSess> sess = layer->BeginGetObject();
		NN<Math::Geometry::Vector2D> vec;
		if (!layer->GetNewVectorById(sess, (((Int64)1) << 32) | 1).SetTo(vec))
			ok = false;
		else
		{
			Math::RectAreaDbl vecBounds = vec->GetBounds();
			ok = ok && vecBounds.min.x == 116 && vecBounds.max.x == 119 &&
				vecBounds.min.y == 182 && vecBounds.max.y == 184;
			vec.Delete();
		}
		layer->EndGetObject(sess);
	}
	Math::RectAreaDbl tileBounds;
	NN<Media::ImageList> imgs;
	Math::Coord2D<Int32> id = sample ? Math::Coord2D<Int32>(0, 0) : Math::Coord2D<Int32>(1, 1);
	if (!map->LoadTileImage(map->GetMaxLevel(), id, parsers, tileBounds, false).SetTo(imgs))
		ok = false;
	else
	{
		NN<Media::StaticImage> img;
		if (!Optional<Media::StaticImage>::ConvertFrom(imgs->GetImage2(0, nullptr)).SetTo(img))
			ok = false;
		else if (!sample)
		{
			UInt8 expected = rgb ? 120 : 80;
			UIntOS sampleBytes = rgb ? (img->info.storeBPP / 24) : (img->info.storeBPP / 8);
			ok = ok && img->info.dispSize.x == 3 && img->info.dispSize.y == 2 && img->data[0] == expected &&
				img->data[img->info.storeBPP >> 3] == expected && img->data[img->GetDataBpl()] == expected &&
				(!rgb || (img->data[sampleBytes] == 80 && img->data[sampleBytes * 2] == 40)) &&
				tileBounds.min.x == 116 && tileBounds.max.x == 119 && tileBounds.min.y == 182 && tileBounds.max.y == 184;
			if (!ok)
				printf("Tile: %llu x %llu, first byte %u, bounds %.3f %.3f %.3f %.3f\n",
					(UInt64)img->info.dispSize.x, (UInt64)img->info.dispSize.y, (UInt32)img->data[0],
					tileBounds.min.x, tileBounds.min.y, tileBounds.max.x, tileBounds.max.y);
		}
		imgs.Delete();
	}
	if (sample)
	{
		if (!map->LoadTileImage(0, Math::Coord2D<Int32>(0, 0), parsers, tileBounds, false).SetTo(imgs))
			ok = false;
		else
			imgs.Delete();
		if (!map->LoadTileImage(map->GetMaxLevel(), Math::Coord2D<Int32>(546, 429), parsers, tileBounds, false).SetTo(imgs))
			ok = false;
		else
		{
			NN<Media::StaticImage> img;
			if (!Optional<Media::StaticImage>::ConvertFrom(imgs->GetImage2(0, nullptr)).SetTo(img) ||
				img->data[352 * img->GetDataBpl() + 448] != 141)
				ok = false;
			imgs.Delete();
		}
		if (!map->LoadTileImage(map->GetMaxLevel(), Math::Coord2D<Int32>(1127, 867), parsers, tileBounds, false).SetTo(imgs))
			ok = false;
		else
		{
			NN<Media::StaticImage> img;
			if (!Optional<Media::StaticImage>::ConvertFrom(imgs->GetImage2(0, nullptr)).SetTo(img) ||
				img->info.dispSize.x != 476 || img->info.dispSize.y != 96)
				ok = false;
			imgs.Delete();
		}
	}
	layer.Delete();
	return ok;
}

static Bool TestTruncatedTile(NN<IO::StreamData> data)
{
	TestParserList parsers;
	Parser::FileParser::TIFFParser parser;
	parser.SetParserList(parsers);
	Data::ByteBuffer hdr(256);
	data->GetRealData(0, hdr.GetSize(), hdr);
	NN<IO::ParsedObject> obj;
	if (!parser.ParseFileHdr(data, nullptr, IO::ParserType::Unknown, hdr).SetTo(obj))
		return false;
	if (obj->GetParserType() != IO::ParserType::MapLayer)
	{
		obj.Delete();
		return false;
	}
	NN<Map::TileMapLayer> layer = NN<Map::TileMapLayer>::ConvertFrom(obj);
	Math::RectAreaDbl bounds;
	Optional<Media::ImageList> img = layer->GetTileMap()->LoadTileImage(0, Math::Coord2D<Int32>(1, 1), parsers, bounds, false);
	Bool ok = img.IsNull();
	img.Delete();
	layer.Delete();
	return ok;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	UIntOS argc;
	UnsafeArray<UnsafeArray<UTF8Char>> argv = progCtrl->GetCommandLines(progCtrl, argc);
	if (argc > 1)
	{
		IO::StmData::FileData fd(Text::CStringNN::FromPtr(argv[1]), false);
		Bool sample = argc > 2 && argv[2][0] == 's';
		Bool rgb = argc > 2 && argv[2][0] == 'r';
		return TestTiles(fd, sample, rgb) ? 0 : 1;
	}
	Media::EXIFData exif(Media::EXIFData::EM_STANDARD);
	UInt32 width = 19, height = 18, tile = 16, offsets[4] = {0, 0, 0, 0}, lengths[4] = {256, 256, 256, 256};
	UInt16 bpp = 8, compression = 1, photo = 1, channels = 1;
	Double scale[3] = {1, 1, 0};
	Double tie[6] = {0, 0, 0, 100, 200, 0};
	UInt16 geoKeys[8] = {1, 1, 0, 1, 2048, 0, 1, 4326};
	exif.AddUInt32(256, 1, &width);
	exif.AddUInt32(257, 1, &height);
	exif.AddUInt16(258, 1, &bpp);
	exif.AddUInt16(259, 1, &compression);
	exif.AddUInt16(262, 1, &photo);
	exif.AddUInt16(277, 1, &channels);
	exif.AddUInt32(322, 1, &tile);
	exif.AddUInt32(323, 1, &tile);
	exif.AddUInt32(324, 4, offsets);
	exif.AddUInt32(325, 4, lengths);
	exif.AddDouble(33550, 3, scale);
	exif.AddDouble(33922, 6, tie);
	exif.AddUInt16(34735, 8, geoKeys);
	UInt64 size, ifdSize;
	exif.GetExifBuffSize(size, ifdSize);
	for (UIntOS i = 0; i < 4; i++) offsets[i] = (UInt32)(8 + size + i * 256);
	exif.AddUInt32(324, 4, offsets);
	Data::ByteBuffer buff((UIntOS)size + 8 + 1024);
	buff[0] = 'I'; buff[1] = 'I';
	WriteLUInt16(&buff[2], 42);
	WriteLUInt32(&buff[4], 8);
	UInt32 start = 8, extra = (UInt32)(8 + ifdSize);
	exif.ToExifBuff(buff.Arr(), start, extra);
	for (UIntOS i = 0; i < 1024; i++) buff[8 + (UIntOS)size + i] = (UInt8)(20 * (i / 256 + 1));
	IO::StmData::MemoryDataCopy data(buff);
	if (!TestTiles(data, false, false))
		return 1;
	IO::StmData::MemoryDataCopy truncated(buff.Arr(), buff.GetSize() - 10);
	if (!TestTruncatedTile(truncated))
		return 1;
	compression = 5;
	exif.AddUInt16(259, 1, &compression);
	start = 8;
	extra = (UInt32)(8 + ifdSize);
	exif.ToExifBuff(buff.Arr(), start, extra);
	IO::StmData::MemoryDataCopy invalidCompression(buff);
	if (!TestTruncatedTile(invalidCompression))
		return 1;
	TestParserList parsers;
	Parser::FileParser::TIFFParser parser;
	parser.SetParserList(parsers);
	NN<Media::ImageList> imgs;
	if (!Optional<Media::ImageList>::ConvertFrom(parser.ParseFileHdr(data, nullptr, IO::ParserType::ImageList, buff)).SetTo(imgs))
		return 1;
	NN<Media::StaticImage> img;
	Bool ok = Optional<Media::StaticImage>::ConvertFrom(imgs->GetImage2(0, nullptr)).SetTo(img) &&
		img->info.dispSize.x == 19 && img->info.dispSize.y == 18 && img->data[0] == 20;
	imgs.Delete();
	return ok ? 0 : 1;
}
