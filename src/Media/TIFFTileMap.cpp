#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "Data/ByteBuffer.h"
#include "Data/Compress/Inflater.h"
#include "Data/Compress/LZWDecStream.h"
#include "IO/MemoryReadingStream.h"
#include "IO/StmData/MemoryDataCopy.h"
#include "IO/StmData/MemoryDataRef.h"
#include "Map/TileMapUtil.h"
#include "Math/Math_C.h"
#include "Media/ICCProfile.h"
#include "Media/JPEGDecoder.h"
#include "Media/TIFFTileMap.h"
#include "Parser/FileParser/TIFFParser.h"

Bool Media::TIFFTileMap::EXIFGetValue(NN<Media::EXIFData> exif, UInt32 tag, UIntOS index, OutParam<UInt64> value)
{
	NN<Media::EXIFData::EXIFItem> item;
	if (!exif->GetExifItem(tag).SetTo(item) || index >= item->cnt)
		return false;
	if (item->type == Media::EXIFData::ET_UINT16)
	{
		UnsafeArray<UInt16> p;
		if (!exif->GetExifUInt16(tag).SetTo(p)) return false;
		value.Set(p[index]);
		return true;
	}
	if (item->type == Media::EXIFData::ET_UINT32)
	{
		UnsafeArray<UInt32> p;
		if (!exif->GetExifUInt32(tag).SetTo(p)) return false;
		value.Set(p[index]);
		return true;
	}
	if (item->type == Media::EXIFData::ET_UINT64)
	{
		NN<UInt64> p;
		if (!item->dataBuff.GetOpt<UInt64>().SetTo(p)) return false;
		value.Set(p.Ptr()[index]);
		return true;
	}
	return false;
}

UInt64 Media::TIFFTileMap::EXIFValue(NN<Media::EXIFData> exif, UInt32 tag, UInt64 defVal)
{
	UInt64 v;
	return EXIFGetValue(exif, tag, 0, v) ? v : defVal;
}

Media::TIFFTileMap::TIFFTileMap(NN<IO::StreamData> data, Math::RectAreaDbl bounds, NN<Math::CSys::CoordinateSystem> csys, Bool bigEndian)
	: data(data->GetPartialData(0, data->GetDataSize())), bounds(bounds), csys(csys), bigEndian(bigEndian)
{
}

Media::TIFFTileMap::~TIFFTileMap()
{
	NN<LayerInfo> layer;
	while (this->layers.GetCount() > 0)
	{
		layer = this->layers.GetItemNoCheck(this->layers.GetCount() - 1);
		this->layers.RemoveAt(this->layers.GetCount() - 1);
		layer->exif.Delete();
		MemFreeNN(layer);
	}
	this->data.Delete();
	this->csys.Delete();
}

Bool Media::TIFFTileMap::AddLayer(NN<Media::EXIFData> exif)
{
	UInt64 width = EXIFValue(exif, 256, 0);
	UInt64 height = EXIFValue(exif, 257, 0);
	UInt64 tw = EXIFValue(exif, 322, 0);
	UInt64 th = EXIFValue(exif, 323, 0);
	UInt64 compression = EXIFValue(exif, 259, 1);
	UInt64 channels = EXIFValue(exif, 277, 1);
	UInt64 photo = EXIFValue(exif, 262, 0);
	UInt64 predictor = EXIFValue(exif, 317, 1);
	NN<Media::EXIFData::EXIFItem> offsets;
	NN<Media::EXIFData::EXIFItem> lengths;
	NN<Media::EXIFData::EXIFItem> bits;
	if (!width || !height || !tw || !th || width > 0x7fffffff || height > 0x7fffffff ||
		tw > 0x7fffffff || th > 0x7fffffff || channels == 0 || channels > 4 ||
		EXIFValue(exif, 284, 1) != 1 || EXIFValue(exif, 274, 1) != 1 ||
		EXIFValue(exif, 339, 1) != 1 || (predictor != 1 && predictor != 2) ||
		(compression == 7 ? !((channels == 1 && photo == 1) || (channels == 3 && (photo == 2 || photo == 6))) :
			!((channels <= 2 && photo <= 1) || (channels == 1 && photo == 3) || (channels >= 3 && photo == 2))) ||
		(compression != 1 && compression != 5 && compression != 7 && compression != 8 && compression != 32773) ||
		!exif->GetExifItem(258).SetTo(bits) || bits->cnt != channels ||
		!exif->GetExifItem(324).SetTo(offsets) || !exif->GetExifItem(325).SetTo(lengths))
		return false;
	UInt64 columns = (width + tw - 1) / tw;
	UInt64 rows = (height + th - 1) / th;
	if (offsets->cnt != columns * rows || lengths->cnt != columns * rows)
		return false;
	UInt64 v;
	UInt64 bitsPerSample;
	if (!EXIFGetValue(exif, 258, 0, bitsPerSample) ||
		(bitsPerSample != 8 && bitsPerSample != 16) ||
		(compression == 7 && bitsPerSample != 8) || (photo == 3 && bitsPerSample != 8))
		return false;
	for (UIntOS i = 0; i < (UIntOS)channels; i++)
	{
		if (!EXIFGetValue(exif, 258, i, v) || v != bitsPerSample)
			return false;
	}
	NN<Media::EXIFData::EXIFItem> sampleFormats;
	if (exif->GetExifItem(339).SetTo(sampleFormats))
	{
		if (sampleFormats->cnt != 1 && sampleFormats->cnt != channels) return false;
		for (UIntOS i = 0; i < (UIntOS)sampleFormats->cnt; i++)
		{
			if (!EXIFGetValue(exif, 339, i, v) || v != 1) return false;
		}
	}
	if (!EXIFGetValue(exif, 324, 0, v) || !EXIFGetValue(exif, 325, 0, v))
		return false;
	NN<LayerInfo> layer = MemAllocNN(LayerInfo);
	layer->exif = exif;
	layer->width = (UIntOS)width;
	layer->height = (UIntOS)height;
	layer->tileWidth = (UIntOS)tw;
	layer->tileHeight = (UIntOS)th;
	layer->columns = (UIntOS)columns;
	layer->rows = (UIntOS)rows;
	layer->compression = (UInt32)compression;
	layer->bytesPerSample = (UIntOS)(bitsPerSample / 8);
	UIntOS i = 0;
	while (i < this->layers.GetCount() && this->layers.GetItemNoCheck(i)->width < layer->width)
		i++;
	this->layers.Insert(i, layer);
	return true;
}

Text::CStringNN Media::TIFFTileMap::GetName() const { return this->data->GetFullName()->ToCString(); }
Bool Media::TIFFTileMap::IsError() const { return this->layers.GetCount() == 0; }
Map::TileMap::TileType Media::TIFFTileMap::GetTileType() const { return Map::TileMap::TileType::TIFF; }
UIntOS Media::TIFFTileMap::GetMinLevel() const { return 0; }
UIntOS Media::TIFFTileMap::GetMaxLevel() const { return this->layers.GetCount() ? this->layers.GetCount() - 1 : 0; }

Double Media::TIFFTileMap::GetLevelScale(UIntOS level) const
{
	NN<LayerInfo> layer;
	if (!this->layers.GetItem(level).SetTo(layer)) return 0;
	return this->bounds.GetWidth() / UIntOS2Double(layer->width) / Map::TileMapUtil::CalcScaleDiv(this->csys);
}

UIntOS Media::TIFFTileMap::GetNearestLevel(Double scale) const
{
	UIntOS best = 0;
	Double diff = 1.0E100;
	if (scale <= 0) return best;
	for (UIntOS i = 0; i < this->layers.GetCount(); i++)
	{
		Double d = Math_Ln(scale / this->GetLevelScale(i));
		if (d < 0) d = -d;
		if (d < diff) { diff = d; best = i; }
	}
	return best;
}

UIntOS Media::TIFFTileMap::GetConcurrentCount() const { return 1; }
Bool Media::TIFFTileMap::GetBounds(OutParam<Math::RectAreaDbl> bounds) const { bounds.Set(this->bounds); return !this->IsError(); }
NN<Math::CSys::CoordinateSystem> Media::TIFFTileMap::GetCoordinateSystem() const { return this->csys; }
Bool Media::TIFFTileMap::IsMercatorProj() const { return false; }
UIntOS Media::TIFFTileMap::GetTileSize() const { return this->layers.GetCount() ? this->layers.GetItemNoCheck(0)->tileWidth : 0; }
Map::TileMap::TileFormat Media::TIFFTileMap::GetTileFormat() const { return Map::TileMap::TileFormat::JPG; }
Bool Media::TIFFTileMap::CanQuery() const { return false; }
Bool Media::TIFFTileMap::QueryInfos(Math::Coord2DDbl coord, UIntOS level, NN<Data::ArrayListNN<Math::Geometry::Vector2D>> vecList, NN<Data::ArrayListNative<UIntOS>> valueOfstList, NN<Data::ArrayListStringNN> nameList, NN<Data::ArrayListNN<Text::String>> valueList) const { return false; }

UIntOS Media::TIFFTileMap::GetTileImageIDs(UIntOS level, Math::RectAreaDbl rect, NN<Data::ArrayListT<Math::Coord2D<Int32>>> ids)
{
	NN<LayerInfo> layer;
	if (!this->layers.GetItem(level).SetTo(layer) || rect.max.x <= this->bounds.min.x || rect.min.x >= this->bounds.max.x ||
		rect.max.y <= this->bounds.min.y || rect.min.y >= this->bounds.max.y || rect.min.x >= rect.max.x || rect.min.y >= rect.max.y)
		return 0;
	Double dx = this->bounds.GetWidth() / UIntOS2Double(layer->width) * UIntOS2Double(layer->tileWidth);
	Double dy = this->bounds.GetHeight() / UIntOS2Double(layer->height) * UIntOS2Double(layer->tileHeight);
	Double x1 = rect.min.x < this->bounds.min.x ? this->bounds.min.x : rect.min.x;
	Double x2 = rect.max.x > this->bounds.max.x ? this->bounds.max.x : rect.max.x;
	Double y1 = rect.min.y < this->bounds.min.y ? this->bounds.min.y : rect.min.y;
	Double y2 = rect.max.y > this->bounds.max.y ? this->bounds.max.y : rect.max.y;
	UIntOS minX = (UIntOS)((x1 - this->bounds.min.x) / dx);
	UIntOS maxX = (UIntOS)Math_Ceil((x2 - this->bounds.min.x) / dx);
	UIntOS minY = (UIntOS)((this->bounds.max.y - y2) / dy);
	UIntOS maxY = (UIntOS)Math_Ceil((this->bounds.max.y - y1) / dy);
	if (maxX > layer->columns) maxX = layer->columns;
	if (maxY > layer->rows) maxY = layer->rows;
	UIntOS count = 0;
	for (UIntOS y = minY; y < maxY; y++)
		for (UIntOS x = minX; x < maxX; x++)
		{
			ids->Add(Math::Coord2D<Int32>((Int32)x, (Int32)y));
			count++;
		}
	return count;
}

Optional<Media::ImageList> Media::TIFFTileMap::LoadTileImage(UIntOS level, Math::Coord2D<Int32> tileId, NN<Parser::ParserList> parsers, OutParam<Math::RectAreaDbl> bounds, Bool localOnly)
{
	NN<LayerInfo> layer;
	if (!this->layers.GetItem(level).SetTo(layer) || tileId.x < 0 || tileId.y < 0 || (UIntOS)tileId.x >= layer->columns || (UIntOS)tileId.y >= layer->rows)
		return nullptr;
	UIntOS x = (UIntOS)tileId.x * layer->tileWidth;
	UIntOS y = (UIntOS)tileId.y * layer->tileHeight;
	UIntOS w = layer->width - x < layer->tileWidth ? layer->width - x : layer->tileWidth;
	UIntOS h = layer->height - y < layer->tileHeight ? layer->height - y : layer->tileHeight;
	UIntOS index = (UIntOS)tileId.y * layer->columns + (UIntOS)tileId.x;
	UInt64 offset;
	UInt64 size;
	if (!EXIFGetValue(layer->exif, 324, index, offset) || !EXIFGetValue(layer->exif, 325, index, size) ||
		size == 0 || size > 0xffffffff || offset > this->data->GetDataSize() || size > this->data->GetDataSize() - offset)
		return nullptr;
	NN<Media::ImageList> list;
	if (layer->compression == 7)
	{
		NN<IO::StreamData> jpeg;
		if (!this->LoadTileImageData(level, tileId, bounds, localOnly, nullptr).SetTo(jpeg)) return nullptr;
		Data::ByteBuffer buff((UIntOS)jpeg->GetDataSize());
		UIntOS read = jpeg->GetRealData(0, buff.GetSize(), buff);
		jpeg.Delete();
		if (read != buff.GetSize()) return nullptr;
		Media::JPEGDecoder decoder;
		NN<Media::StaticImage> img;
		if (!decoder.DecodeImage(buff).SetTo(img)) return nullptr;
		NEW_CLASSNN(list, Media::ImageList(this->data->GetFullName()));
		list->AddImage(img, 0);
	}
	else
	{
		UInt64 channels = EXIFValue(layer->exif, 277, 1);
		UInt64 rowSize = (UInt64)layer->tileWidth * channels * layer->bytesPerSample;
		if (rowSize == 0 || rowSize > 0xffffffff || layer->tileHeight > 0xffffffff / rowSize) return nullptr;
		UInt64 rawSize = rowSize * layer->tileHeight;
		Data::ByteBuffer compressed((UIntOS)size);
		if (this->data->GetRealData(offset, (UIntOS)size, compressed) != size) return nullptr;
		Data::ByteBuffer raw((UIntOS)rawSize);
		UIntOS decoded = 0;
		if (layer->compression == 1)
		{
			if (size != rawSize) return nullptr;
			raw.CopyFrom(0, compressed);
			decoded = (UIntOS)size;
		}
		else if (layer->compression == 5)
		{
			IO::MemoryReadingStream source(compressed);
			Data::Compress::LZWDecStream lzw(source, false, 8, 15, 1);
			UIntOS count;
			while (decoded < rawSize && (count = lzw.Read(raw.SubArray(decoded))) != 0)
				decoded += count;
			UInt8 extra[1];
			if (lzw.Read(BYTEARR(extra)) != 0 || lzw.IsError() || !lzw.IsEnd()) return nullptr;
		}
		else if (layer->compression == 8)
		{
			if (!Data::Compress::Inflater::DecompressDirect(raw, decoded, compressed, true) &&
				!Data::Compress::Inflater::DecompressDirect(raw, decoded, compressed, false)) return nullptr;
		}
		else if (layer->compression == 32773)
		{
			UIntOS pos = 0;
			while (pos < size && decoded < rawSize)
			{
				UInt8 code = compressed[pos++];
				if (code < 128)
				{
					UIntOS count = (UIntOS)code + 1;
					if (count > size - pos || count > rawSize - decoded) return nullptr;
					raw.CopyFrom(decoded, compressed.SubArray(pos, count));
					pos += count;
					decoded += count;
				}
				else if (code > 128)
				{
					UIntOS count = 257 - (UIntOS)code;
					if (pos == size || count > rawSize - decoded) return nullptr;
					UInt8 value = compressed[pos++];
					while (count-- > 0) raw[decoded++] = value;
				}
			}
		}
		if (decoded != rawSize) return nullptr;
		if (layer->bytesPerSample == 2 && this->bigEndian)
		{
			for (UIntOS i = 0; i < (UIntOS)rawSize; i += 2)
			{
				UInt8 b = raw[i];
				raw[i] = raw[i + 1];
				raw[i + 1] = b;
			}
		}
		if (EXIFValue(layer->exif, 317, 1) == 2)
		{
			UIntOS pixelSize = (UIntOS)channels * layer->bytesPerSample;
			UIntOS stride = layer->tileWidth * pixelSize;
			for (UIntOS row = 0; row < layer->tileHeight; row++)
			{
				UIntOS rowStart = row * stride;
				for (UIntOS col = pixelSize; col < stride; col += layer->bytesPerSample)
				{
					if (layer->bytesPerSample == 1)
						raw[rowStart + col] = (UInt8)(raw[rowStart + col] + raw[rowStart + col - pixelSize]);
					else
						WriteLUInt16(&raw[rowStart + col], (UInt16)(ReadLUInt16(&raw[rowStart + col]) + ReadLUInt16(&raw[rowStart + col - pixelSize])));
				}
			}
		}
		Media::EXIFData exif(Media::EXIFData::EM_STANDARD);
		const UInt32 tags[] = {258, 262, 277, 284, 320, 338, 339};
		for (UIntOS i = 0; i < sizeof(tags) / sizeof(tags[0]); i++)
		{
			NN<Media::EXIFData::EXIFItem> item;
			if (layer->exif->GetExifItem(tags[i]).SetTo(item))
			{
				UnsafeArray<UInt16> p16;
				UnsafeArray<UInt32> p32;
				if (item->type == Media::EXIFData::ET_UINT16 && layer->exif->GetExifUInt16(tags[i]).SetTo(p16))
					exif.AddUInt16(tags[i], item->cnt, p16);
				else if (item->type == Media::EXIFData::ET_UINT32 && layer->exif->GetExifUInt32(tags[i]).SetTo(p32))
					exif.AddUInt32(tags[i], item->cnt, p32);
			}
		}
		UInt32 tw = (UInt32)layer->tileWidth;
		UInt32 th = (UInt32)layer->tileHeight;
		UInt32 len = (UInt32)rawSize;
		UInt16 uncompressed = 1;
		UInt32 dataOffset = 0;
		exif.AddUInt16(259, 1, &uncompressed);
		exif.AddUInt32(256, 1, &tw);
		exif.AddUInt32(257, 1, &th);
		exif.AddUInt32(278, 1, &th);
		exif.AddUInt32(273, 1, &dataOffset);
		exif.AddUInt32(279, 1, &len);
		UInt64 exifSize;
		UInt64 ifdSize;
		exif.GetExifBuffSize(exifSize, ifdSize);
		if (exifSize + 8 + rawSize > 0xffffffff) return nullptr;
		dataOffset = (UInt32)(8 + exifSize);
		exif.AddUInt32(273, 1, &dataOffset);
		Data::ByteBuffer buff((UIntOS)(dataOffset + rawSize));
		buff[0] = 'I'; buff[1] = 'I';
		WriteLUInt16(&buff[2], 42);
		WriteLUInt32(&buff[4], 8);
		UInt32 start = 8;
		UInt32 extra = (UInt32)(8 + ifdSize);
		exif.ToExifBuff(buff.Arr(), start, extra);
		buff.CopyFrom(dataOffset, raw);
		IO::StmData::MemoryDataRef data(buff);
		Parser::FileParser::TIFFParser parser;
		if (!Optional<Media::ImageList>::ConvertFrom(parser.ParseFileHdr(data, nullptr, IO::ParserType::ImageList, buff)).SetTo(list))
			return nullptr;
	}
	NN<Media::StaticImage> img;
	if (!Optional<Media::StaticImage>::ConvertFrom(list->GetImage2(0, nullptr)).SetTo(img) || img->info.dispSize.x < w || img->info.dispSize.y < h)
	{
		list.Delete();
		return nullptr;
	}
	NN<Media::EXIFData::EXIFItem> iccItem;
	if (layer->exif->GetExifItem(34675).SetTo(iccItem) ||
		this->layers.GetItemNoCheck(this->layers.GetCount() - 1)->exif->GetExifItem(34675).SetTo(iccItem))
	{
		NN<UInt8> iccData;
		NN<Media::ICCProfile> icc;
		if (iccItem->cnt >= 4 && iccItem->dataBuff.GetOpt<UInt8>().SetTo(iccData) &&
			ReadMUInt32(iccData.Ptr()) <= iccItem->cnt &&
			Media::ICCProfile::Parse(Data::ByteArrayR(iccData.Ptr(), (UIntOS)iccItem->cnt)).SetTo(icc))
		{
			icc->GetRedTransferParam(img->info.color.GetRTranParam());
			icc->GetGreenTransferParam(img->info.color.GetGTranParam());
			icc->GetBlueTransferParam(img->info.color.GetBTranParam());
			icc->GetColorPrimaries(img->info.color.GetPrimaries());
			img->info.color.SetRAWICC(iccData.Ptr());
			icc.Delete();
		}
	}
	if (img->info.dispSize.x != w || img->info.dispSize.y != h)
	{
		NN<Media::StaticImage> cropped = img->CreateSubImage(Math::RectArea<IntOS>(0, 0, (IntOS)w, (IntOS)h));
		list->ReplaceImage(0, cropped);
	}
	Double dx = this->bounds.GetWidth() / UIntOS2Double(layer->width);
	Double dy = this->bounds.GetHeight() / UIntOS2Double(layer->height);
	bounds.Set(Math::RectAreaDbl(Math::Coord2DDbl(this->bounds.min.x + UIntOS2Double(x) * dx, this->bounds.max.y - UIntOS2Double(y + h) * dy),
		Math::Coord2DDbl(this->bounds.min.x + UIntOS2Double(x + w) * dx, this->bounds.max.y - UIntOS2Double(y) * dy)));
	return list;
}

UnsafeArrayOpt<UTF8Char> Media::TIFFTileMap::GetTileImageURL(UnsafeArray<UTF8Char> sbuff, UIntOS level, Math::Coord2D<Int32> tileId) { return nullptr; }
Bool Media::TIFFTileMap::GetTileImageURL(NN<Text::StringBuilderUTF8> sb, UIntOS level, Math::Coord2D<Int32> tileId) { return false; }

Optional<IO::StreamData> Media::TIFFTileMap::LoadTileImageData(UIntOS level, Math::Coord2D<Int32> tileId, OutParam<Math::RectAreaDbl> bounds, Bool localOnly, OptOut<TileFormat> format)
{
	NN<LayerInfo> layer;
	if (!this->layers.GetItem(level).SetTo(layer) || layer->compression != 7 || tileId.x < 0 || tileId.y < 0 ||
		(UIntOS)tileId.x >= layer->columns || (UIntOS)tileId.y >= layer->rows) return nullptr;
	UIntOS index = (UIntOS)tileId.y * layer->columns + (UIntOS)tileId.x;
	UInt64 offset, size;
	if (!EXIFGetValue(layer->exif, 324, index, offset) || !EXIFGetValue(layer->exif, 325, index, size) ||
		size < 2 || size > 0xffffffff || offset > this->data->GetDataSize() || size > this->data->GetDataSize() - offset) return nullptr;
	NN<Media::EXIFData::EXIFItem> tables;
	UIntOS tableSize = 0;
	NN<UInt8> tableData;
	if (layer->exif->GetExifItem(347).SetTo(tables))
	{
		if (!tables->dataBuff.GetOpt<UInt8>().SetTo(tableData) || tables->cnt < 4 || tables->cnt > 0xffffffff) return nullptr;
		tableSize = (UIntOS)tables->cnt;
		if (tableData.Ptr()[0] != 0xff || tableData.Ptr()[1] != 0xd8 || tableData.Ptr()[tableSize - 2] != 0xff || tableData.Ptr()[tableSize - 1] != 0xd9) return nullptr;
		tableSize -= 4;
	}
	Data::ByteBuffer buff((UIntOS)size + tableSize);
	if (this->data->GetRealData(offset, (UIntOS)size, buff.SubArray(tableSize)) != size || buff[tableSize] != 0xff || buff[tableSize + 1] != 0xd8) return nullptr;
	if (tableSize)
	{
		buff[0] = 0xff; buff[1] = 0xd8;
		MemCopyNO(&buff[2], &tableData.Ptr()[2], tableSize);
	}
	UIntOS x = (UIntOS)tileId.x * layer->tileWidth;
	UIntOS y = (UIntOS)tileId.y * layer->tileHeight;
	Double dx = this->bounds.GetWidth() / UIntOS2Double(layer->width);
	Double dy = this->bounds.GetHeight() / UIntOS2Double(layer->height);
	bounds.Set(Math::RectAreaDbl(Math::Coord2DDbl(this->bounds.min.x + UIntOS2Double(x) * dx, this->bounds.max.y - UIntOS2Double(y + layer->tileHeight) * dy),
		Math::Coord2DDbl(this->bounds.min.x + UIntOS2Double(x + layer->tileWidth) * dx, this->bounds.max.y - UIntOS2Double(y) * dy)));
	format.Set(TileFormat::JPG);
	NN<IO::StmData::MemoryDataCopy> data;
	NEW_CLASSNN(data, IO::StmData::MemoryDataCopy(buff));
	return data;
}

UIntOS Media::TIFFTileMap::GetLayerCount() const { return this->layers.GetCount(); }
