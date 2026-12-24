#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/ByteBuffer.h"
#include "Data/ByteOrderLSB.h"
#include "Data/ByteOrderMSB.h"
#include "Core/ByteTool_C.h"
#include "Data/Compress/Inflater.h"
#include "Data/Compress/PackBits.h"
#include "Data/Compress/LZWDecompressor.h"
#include "IO/FileStream.h"
#include "IO/PackageFile.h"
#include "IO/StreamData.h"
#include "IO/StreamDataStream.h"
#include "IO/Path.h"
#include "IO/StreamReader.h"
#include "IO/StmData/MemoryDataRef.h"
#include "Map/VectorLayer.h"
#include "Map/TileMapLayer.h"
#include "Math/Math_C.h"
#include "Math/CSys/CoordinateSystemManager.h"
#include "Math/Geometry/VectorImage.h"
#include "Media/FrameInfo.h"
#include "Media/ICCProfile.h"
#include "Media/ImageCopy_C.h"
#include "Media/ImageList.h"
#include "Media/ImagePreviewTool.h"
#include "Media/ImageResizer.h"
#include "Media/ImageUtil_C.h"
#include "Media/JPEGDecoder.h"
#include "Media/StaticImage.h"
#include "Media/TIFFTileMap.h"
#include "Parser/ParserList.h"
#include "Parser/FileParser/TIFFParser.h"
#include "Sync/Mutex.h"
#include "Sync/Event.h"
#include "Text/MyStringFloat.h"
#include "Text/StringBuilderUTF8.h"

//#define VERBOSE
//https://www.awaresystems.be/imaging/tiff/bigtiff.html

Parser::FileParser::TIFFParser::TIFFParser()
{
	this->parsers = nullptr;
}

Parser::FileParser::TIFFParser::~TIFFParser()
{
}

Int32 Parser::FileParser::TIFFParser::GetName()
{
	return *(Int32*)"TIFP";
}

void Parser::FileParser::TIFFParser::SetParserList(Optional<Parser::ParserList> parsers)
{
	this->parsers = parsers;
}

void Parser::FileParser::TIFFParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::ImageList)
	{
		selector->AddFilter(CSTR("*.tif"), CSTR("TIFF File"));
		selector->AddFilter(CSTR("*.tiff"), CSTR("TIFF File"));
		selector->AddFilter(CSTR("*.tif.ovr"), CSTR("TIFF File"));
	}
}

IO::ParserType Parser::FileParser::TIFFParser::GetParserType()
{
	return IO::ParserType::ImageList;
}

Optional<IO::ParsedObject> Parser::FileParser::TIFFParser::ParseFileHdr(NN<IO::StreamData> fd, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType, Data::ByteArrayR hdr)
{
	NN<Data::ByteOrder> bo;

	UInt64 nextOfst;
	UIntOS i;

	if (*(Int16*)&hdr[0] == *(Int16*)"MM")
	{
		NEW_CLASSNN(bo, Data::ByteOrderMSB());
	}
	else if (*(Int16*)&hdr[0] == *(Int16*)"II")
	{
		NEW_CLASSNN(bo, Data::ByteOrderLSB());
	}
	else
	{
		return nullptr;
	}
	NN<Media::ImageList> imgList;
	NN<Media::TIFFTileMap> nntileMap;
	Optional<Media::TIFFTileMap> optTileMap = nullptr;
	NN<Media::StaticImage> img;
	Optional<Media::EXIFData> exif;
	NN<Media::EXIFData> nnexif;
	UnsafeArray<UInt16> u16Val;
	UnsafeArray<UInt32> u32Val;
	UInt16 fmt = bo->GetUInt16(hdr.Arr() + 2);
	if (fmt == 42)
	{
		nextOfst = bo->GetUInt32(hdr.Arr() + 4);
	}
	else if (fmt == 43 && bo->GetUInt16(hdr.Arr() + 4) == 8 && bo->GetUInt16(hdr.Arr() + 6) == 0) //BigTIFF
	{
		nextOfst = bo->GetUInt64(hdr.Arr() + 8);
	}
	else
	{
		bo.Delete();
		return nullptr;
	}
	
	NEW_CLASSNN(imgList, Media::ImageList(fd->GetFullName()));
	while (nextOfst)
	{
		if (fmt == 42)
		{
			exif = Media::EXIFData::ParseIFD(fd, nextOfst, bo, nextOfst, 0);
		}
		else
		{
			exif = Media::EXIFData::ParseIFD64(fd, nextOfst, bo, nextOfst, 0);;
		}
		if (!exif.SetTo(nnexif))
		{
			imgList.Delete();
			optTileMap.Delete();
			bo.Delete();
			return nullptr;
		}

		NN<Parser::ParserList> parserList;
		NN<Media::EXIFData::EXIFItem> tileOffsets;
		if (imgList->GetCount() == 0 && targetType != IO::ParserType::ImageList &&
			this->parsers.SetTo(parserList) && nnexif->GetExifItem(324).SetTo(tileOffsets))
		{
			UInt32 width = GetUInt(nnexif, 256);
			UInt32 height = GetUInt(nnexif, 257);
			UInt32 srid;
			Double minX, minY, maxX, maxY;
			if (width && height && nnexif->GetGeoBounds(Math::Size2D<UIntOS>(width, height), srid, minX, minY, maxX, maxY) &&
				minX < maxX && minY < maxY)
			{
				NN<Media::EXIFData::EXIFItem> transform;
				if (nnexif->GetExifItem(34264).SetTo(transform) && transform->type == Media::EXIFData::ET_DOUBLE && transform->cnt == 16)
				{
					NN<Double> matrix;
					if (!transform->dataBuff.GetOpt<Double>().SetTo(matrix) || matrix.Ptr()[1] != 0 || matrix.Ptr()[4] != 0 ||
						matrix.Ptr()[0] <= 0 || matrix.Ptr()[5] >= 0)
					{
						printf("TIFFParser: Rotated or flipped tiled TIFF is not supported\n");
						nnexif.Delete();
						imgList.Delete();
						bo.Delete();
						return nullptr;
					}
				}
				NN<Math::CSys::CoordinateSystem> csys;
				if (srid == 0 || srid == 32767)
					csys = Math::CSys::CoordinateSystemManager::CreateCsysByCoord(Math::Coord2DDbl((minX + maxX) * 0.5, (minY + maxY) * 0.5));
				else
					csys = Math::CSys::CoordinateSystemManager::SRCreateCSysOrDef(srid);
				NEW_CLASSNN(nntileMap, Media::TIFFTileMap(fd, Math::RectAreaDbl(Math::Coord2DDbl(minX, minY), Math::Coord2DDbl(maxX, maxY)), csys, bo->IsBigEndian()));
				if (!nntileMap->AddLayer(nnexif))
				{
					printf("TIFFParser: Unsupported or invalid tiled TIFF image\n");
					nnexif.Delete();
					nntileMap.Delete();
					imgList.Delete();
					bo.Delete();
					return nullptr;
				}
				Data::ArrayListNative<UInt64> visited;
				while (nextOfst)
				{
					if (visited.IndexOf(nextOfst) != INVALID_INDEX)
					{
						printf("TIFFParser: Cyclic TIFF directory chain\n");
						nntileMap.Delete();
						imgList.Delete();
						bo.Delete();
						return nullptr;
					}
					visited.Add(nextOfst);
					if (fmt == 42)
						exif = Media::EXIFData::ParseIFD(fd, nextOfst, bo, nextOfst, 0);
					else
						exif = Media::EXIFData::ParseIFD64(fd, nextOfst, bo, nextOfst, 0);
					if (!exif.SetTo(nnexif))
					{
						nntileMap.Delete();
						imgList.Delete();
						bo.Delete();
						return nullptr;
					}
					UInt32 subfileType = GetUInt(nnexif, 254);
					if ((subfileType & 4) != 0)
					{
						nnexif.Delete();
						continue;
					}
					if ((subfileType & 1) == 0)
					{
						nnexif.Delete();
						break;
					}
					if (!nntileMap->AddLayer(nnexif))
					{
						printf("TIFFParser: Unsupported or invalid tiled TIFF overview\n");
						nnexif.Delete();
						nntileMap.Delete();
						imgList.Delete();
						bo.Delete();
						return nullptr;
					}
				}
				NN<Map::TileMapLayer> tileLayer;
				NEW_CLASSNN(tileLayer, Map::TileMapLayer(nntileMap, parserList));
				imgList.Delete();
				bo.Delete();
				return tileLayer;
			}
		}

		Bool valid = true;
		Bool processed = false;
		UIntOS j;
		UIntOS k;
		UInt32 compression = 0;
		UInt32 imgWidth = 0;
		UInt32 imgHeight = 0;
		UInt32 bpp = 0;
		UIntOS nChannels = 0;
		UInt32 photometricInterpretation = 0;
		UInt32 planarConfiguration = 1;
		UInt32 sampleFormat = 1;
		Bool tileMode = false;
		UInt32 tileWidth = 0;
		UInt32 tileHeight = 0;
		UInt64 nStrip = 0;
		UInt32 stripOfst = 0;
		UInt32 stripLeng = 0;
		UInt32 *stripOfsts = 0;
		UInt32 *stripLengs = 0;
		UInt32 storeBPP;
		UInt32 predictor;
		UInt32 rowsPerStrip;
		if ((imgWidth = GetUInt(nnexif, 0x100)) == 0)
			valid = false;
		if ((imgHeight = GetUInt(nnexif, 0x101)) == 0)
			valid = false;
		if ((bpp = GetUIntSum(nnexif, 0x102, nChannels)) == 0)
			valid = false;
		sampleFormat = GetUInt0(nnexif, 0x153);
		if (sampleFormat == 0)
			sampleFormat = 1;
		predictor = GetUInt(nnexif, 0x13d);
		if (predictor == 0)
			predictor = 1;
		compression = GetUInt(nnexif, 0x103);
		photometricInterpretation = GetUInt(nnexif, 0x106);
		planarConfiguration = GetUInt(nnexif, 284);
		rowsPerStrip = GetUInt(nnexif, 278);
		storeBPP = bpp;
		NN<Media::EXIFData::EXIFItem> item;
		Media::PixelFormat pf = Media::PixelFormatGetDef(0, bpp);
		if (nnexif->GetExifItem(0x111).SetTo(item))
		{
			if (item->cnt == 1)
			{
				if (item->type == Media::EXIFData::ET_UINT16)
				{
					stripOfst = (UInt16)item->value;
				}
				else if (item->type == Media::EXIFData::ET_UINT32)
				{
					stripOfst = (UInt32)item->value;
				}
				else
				{
					valid = false;
				}
			}
			else
			{
				if (item->type == Media::EXIFData::ET_UINT16 && nnexif->GetExifUInt16(0x111).SetTo(u16Val))
				{
					stripOfsts = MemAlloc(UInt32, item->cnt);
					j = item->cnt;
					while (j-- > 0)
					{
						stripOfsts[j] = u16Val[j];
					}
				}
				else if (item->type == Media::EXIFData::ET_UINT32 && nnexif->GetExifUInt32(0x111).SetTo(u32Val))
				{
					stripOfsts = MemAlloc(UInt32, item->cnt);
					MemCopyNO(stripOfsts, u32Val.Ptr(), item->cnt * sizeof(UInt32));
				}
				else
				{
					valid = false;
				}
			}
			if (!nnexif->GetExifItem(0x117).SetTo(item))
			{
				valid = false;
			}
			else if (item->cnt == 1)
			{
				nStrip = 1;
				if (item->type == Media::EXIFData::ET_UINT16)
				{
					stripLeng = (UInt16)item->value;
				}
				else if (item->type == Media::EXIFData::ET_UINT32)
				{
					stripLeng = (UInt32)item->value;
				}
				else
				{
					valid = false;
				}
			}
			else
			{
				nStrip = item->cnt;
				if (item->type == Media::EXIFData::ET_UINT16 && nnexif->GetExifUInt16(0x117).SetTo(u16Val))
				{
					stripLengs = MemAlloc(UInt32, item->cnt);
					j = item->cnt;
					while (j-- > 0)
					{
						stripLengs[j] = u16Val[j];
					}
				}
				else if (item->type == Media::EXIFData::ET_UINT32 && nnexif->GetExifUInt32(0x117).SetTo(u32Val))
				{
					stripLengs = MemAlloc(UInt32, item->cnt);
					MemCopyNO(stripLengs, u32Val.Ptr(), item->cnt * sizeof(UInt32));
				}
				else
				{
					valid = false;
				}
			}
		}
		else if (nnexif->GetExifItem(0x144).SetTo(item))
		{
			tileMode = true;
			if (item->cnt == 1)
			{
				if (item->type == Media::EXIFData::ET_UINT16)
				{
					stripOfst = (UInt16)item->value;
				}
				else if (item->type == Media::EXIFData::ET_UINT32)
				{
					stripOfst = (UInt32)item->value;
				}
				else
				{
					valid = false;
				}
			}
			else
			{
				if (item->type == Media::EXIFData::ET_UINT16 && nnexif->GetExifUInt16(0x144).SetTo(u16Val))
				{
					stripOfsts = MemAlloc(UInt32, item->cnt);
					j = item->cnt;
					while (j-- > 0)
					{
						stripOfsts[j] = u16Val[j];
					}
				}
				else if (item->type == Media::EXIFData::ET_UINT32 && nnexif->GetExifUInt32(0x144).SetTo(u32Val))
				{
					stripOfsts = MemAlloc(UInt32, item->cnt);
					MemCopyNO(stripOfsts, u32Val.Ptr(), item->cnt * sizeof(UInt32));
				}
				else
				{
					valid = false;
				}
			}

			if (!nnexif->GetExifItem(0x142).SetTo(item))
			{
				valid = false;
			}
			else if (item->cnt == 1)
			{
				if (item->type == Media::EXIFData::ET_UINT16)
				{
					tileWidth = (UInt16)item->value;
				}
				else if (item->type == Media::EXIFData::ET_UINT32)
				{
					tileWidth = (UInt32)item->value;
				}
				else
				{
					valid = false;
				}
			}
			else
			{
				valid = false;
			}

			if (!nnexif->GetExifItem(0x143).SetTo(item))
			{
				valid = false;
			}
			else if (item->cnt == 1)
			{
				if (item->type == Media::EXIFData::ET_UINT16)
				{
					tileHeight = (UInt16)item->value;
				}
				else if (item->type == Media::EXIFData::ET_UINT32)
				{
					tileHeight = (UInt32)item->value;
				}
				else
				{
					valid = false;
				}
			}
			else
			{
				valid = false;
			}

			if (!nnexif->GetExifItem(0x145).SetTo(item))
			{
				valid = false;
			}
			else if (item->cnt == 1)
			{
				nStrip = 1;
				if (item->type == Media::EXIFData::ET_UINT16)
				{
					stripLeng = (UInt16)item->value;
				}
				else if (item->type == Media::EXIFData::ET_UINT32)
				{
					stripLeng = (UInt32)item->value;
				}
				else
				{
					valid = false;
				}
			}
			else
			{
				nStrip = item->cnt;
				if (item->type == Media::EXIFData::ET_UINT16 && nnexif->GetExifUInt16(0x145).SetTo(u16Val))
				{
					stripLengs = MemAlloc(UInt32, item->cnt);
					j = item->cnt;
					while (j-- > 0)
					{
						stripLengs[j] = u16Val[j];
					}
				}
				else if (item->type == Media::EXIFData::ET_UINT32 && nnexif->GetExifUInt32(0x145).SetTo(u32Val))
				{
					stripLengs = MemAlloc(UInt32, item->cnt);
					MemCopyNO(stripLengs, u32Val.Ptr(), item->cnt * sizeof(UInt32));
				}
				else
				{
					valid = false;
				}
			}
		}
		else
		{
			valid = false;
		}
#if defined(VERBOSE)
		printf("TIFFParser: Image size = %d x %d, bpp = %d, nChannels = %d, photometricInterpretation = %d, compression = %d, planarConfiguration = %d, sampleFormat = %d, predictor = %d, PF = %s\r\n", imgWidth, imgHeight, bpp, (UInt32)nChannels, photometricInterpretation, compression, planarConfiguration, sampleFormat, predictor, Media::PixelFormatGetName(pf).v.Ptr());
		if (tileMode)
		{
			printf("TIFFParser: Tile size = %d x %d, n = %lld\r\n", tileWidth, tileHeight, nStrip);
		}
#endif

		if (compression == 1) // no compression
		{
		}
		else if (compression == 32773) // PackBits
		{
		}
		else if (compression == 5) //LZW
		{
			if (tileMode)
			{
				UIntOS tileBuffBpl = (tileWidth * bpp * nChannels) >> 3;
				UIntOS tileImgSize = tileBuffBpl * tileHeight;
				if (photometricInterpretation == 1 || photometricInterpretation == 2)
				{
					if (nChannels == 1)
					{
						if (bpp == 1)
						{
							pf = Media::PF_PAL_W1;
						}
						else if (bpp == 2)
						{
							pf = Media::PF_PAL_W2;
						}
						else if (bpp == 4)
						{
							pf = Media::PF_PAL_W4;
						}
						else if (bpp == 8)
						{
							pf = Media::PF_PAL_W8;
						}
						else if (bpp == 16)
						{
							pf = Media::PF_LE_W16;
						}
					}
					else if (nChannels == 2)
					{
						if (bpp == 16)
						{
							pf = Media::PF_W8A8;
						}
						else if (bpp == 32)
						{
							pf = Media::PF_LE_W16A16;
						}
					}
				}
				else
				{
					valid = false;
				}
				if (!valid)
				{
					printf("TIFFParser: Unsupported TIFF format for LZW compression in tile mode\r\n");
				}
				else
				{
#if defined(VERBOSE)
					printf("TIFFParser: LZW Compression in tile mode\r\n");
#endif
					Media::ColorProfile color(Media::ColorProfile::CPT_PUNKNOWN);
					if (nnexif->GetExifItem(34675).SetTo(item))
					{
						NN<Media::ICCProfile> icc;
						if (Media::ICCProfile::Parse(Data::ByteArrayR(item->dataBuff.GetOpt<UInt8>().OrNull(), item->cnt)).SetTo(icc))
						{
							icc->GetRedTransferParam(color.GetRTranParam());
							icc->GetGreenTransferParam(color.GetGTranParam());
							icc->GetBlueTransferParam(color.GetBTranParam());
							icc->GetColorPrimaries(color.GetPrimaries());
							color.SetRAWICC(item->dataBuff.GetOpt<UInt8>().OrNull());
							icc.Delete();
						}
					}
#if defined(VERBOSE)
					printf("TIFFParser: Image bpp = %d, pf = %s\r\n", (UInt32)storeBPP, Media::PixelFormatGetName(pf).v.Ptr());
#endif
					NEW_CLASSNN(img, Media::StaticImage(Math::Size2D<UIntOS>(imgWidth, imgHeight), 0, storeBPP, pf, 0, color, Media::ColorProfile::YUVT_UNKNOWN, (bpp == 32 || bpp == 64)?Media::AT_ALPHA:Media::AT_IGNORE_ALPHA, Media::YCOFST_C_CENTER_LEFT));
					Data::ByteArray imgData = img->GetDataArray();
					UIntOS tileOfst;
					UIntOS tileLeng;
					UIntOS x;
					UIntOS y;
					UIntOS bpl = img->GetDataBpl();
					UIntOS copyWidth;
					UIntOS copyHeight = tileHeight;
					UnsafeArray<UInt8> imgPal;
					Data::ByteBuffer compBuff(stripLengs[0]);
					Data::ByteBuffer tileBuff(tileImgSize);
					UIntOS decSize;
					Data::Compress::LZWDecompressor lzw;
					x = 0;
					y = 0;
					i = 0;
					while (i < nStrip)
					{
						if (nStrip == 1)
						{
							tileOfst = stripOfst;
							tileLeng = stripLeng;
						}
						else
						{
							tileOfst = stripOfsts[i];
							tileLeng = stripLengs[i];
						}
						if (compBuff.GetSize() < tileLeng)
						{
							compBuff.ChangeSizeAndIgnoreData(tileLeng);
						}
						if (fd->GetRealData(tileOfst, tileLeng, compBuff) == tileLeng)
						{
							//printf("InnerImage ofst = %d, leng = %d, jpgLeng = %d\r\n", jpgOfst, stripLengs[i], (UInt32)jpgLeng);
							if (imgWidth - x < tileWidth)
							{
								copyWidth = imgWidth - x;
							}
							else
							{
								copyWidth = tileWidth;
							}
							
							if (!lzw.Decompress(tileBuff, decSize, compBuff.SubArray(0, tileLeng)) || decSize != tileImgSize)
							{
								printf("TIFFParser: InnerImage Error in parsing inner lzw\r\n");
							}
							else
							{
								ImageCopy_ImgCopy(tileBuff.Ptr(), &imgData[y * bpl + (x * storeBPP >> 3)], (copyWidth * storeBPP >> 3), copyHeight, (IntOS)tileBuffBpl, (IntOS)bpl);
							}
						}
						else
						{
							printf("TIFFParser: Error in reading tile data: %d, %d, ofst: %lld, len: %lld\r\n", (UInt32)x, (UInt32)y, tileOfst, tileLeng);
						}
						x += tileWidth;
						if (x >= imgWidth)
						{
							y += tileHeight;
							x = 0;
							if (imgHeight - y < tileHeight)
							{
								copyHeight = imgHeight - y;
							}
						}
						i++;
					}
					if (stripOfsts)
					{
						MemFree(stripOfsts);
					}
					if (stripLengs)
					{
						MemFree(stripLengs);
					}
					if (bpp <= 8 && img->pal.SetTo(imgPal))
					{
						UIntOS j;
						if (photometricInterpretation == 3)
						{
							j = (UIntOS)1 << bpp;
							i = 0;
							UnsafeArray<UInt16> pal;
							if (nnexif->GetExifUInt16(0x140).SetTo(pal))
							{
								while (i < j)
								{
									imgPal[i << 2] = (UInt8)(pal[(j << 1) + i] >> 8);
									imgPal[(i << 2) + 1] = (UInt8)(pal[j + i] >> 8);
									imgPal[(i << 2) + 2] = (UInt8)(pal[i] >> 8);
									imgPal[(i << 2) + 3] = 0xff;
									i++;
								}
							}
							else
							{
								while (i < j)
								{
									imgPal[i << 2] = 0;
									imgPal[(i << 2) + 1] = 0;
									imgPal[(i << 2) + 2] = 0;
									imgPal[(i << 2) + 3] = 0xff;
									i++;
								}
							}
						}
						else if (photometricInterpretation == 0) //whiteIsZero
						{
							UInt8 v;
							i = (UIntOS)1 << bpp;
							j = i - 1;
							while (i-- > 0)
							{
								v = (UInt8)(i * 255 / j);
								imgPal[i << 2] = v;
								imgPal[(i << 2) + 1] = v;
								imgPal[(i << 2) + 2] = v;
								imgPal[(i << 2) + 3] = 0xff;
							}
		
							imgData = img->GetDataArray();
							i = ((imgWidth * bpp + 7) >> 3) * imgHeight;
							while (i-- > 0)
							{
								imgData[0] = (UInt8)(255 - imgData[0]);
								imgData += 1;
							}
						}
						else if (photometricInterpretation == 1) //blackIsZero
						{
							UInt8 v;
							i = (UIntOS)1 << bpp;
							j = i - 1;
							while (i-- > 0)
							{
								v = (UInt8)(i * 255 / j);
								imgPal[i << 2] = v;
								imgPal[(i << 2) + 1] = v;
								imgPal[(i << 2) + 2] = v;
								imgPal[(i << 2) + 3] = 0xff;
							}
						}
					}
					else if (pf == Media::PF_LE_W16)
					{
						imgData = img->GetDataArray();
						i = imgWidth * imgHeight;
						while (i-- > 0)
						{
							WriteLUInt16(&imgData[0], ReadMUInt16(&imgData[0]));
							imgData += 2;
						}
					}
					img->SetEXIFData(nnexif);
					Double dpi;
					if ((dpi = nnexif->GetHDPI()) != 0)
					{
						img->info.hdpi = dpi;
					}
					if ((dpi = nnexif->GetVDPI()) != 0)
					{
						img->info.vdpi = dpi;
					}
					imgList->AddImage(img, 1000);
					processed = true;
				}
			}
		}
		else if (compression == 7) //JPEG
		{
			if (tileMode)
			{
				if (photometricInterpretation == 1 || photometricInterpretation == 2)
				{
					if (nChannels == 1)
					{
						if (bpp == 1)
						{
							pf = Media::PF_PAL_W1;
						}
						else if (bpp == 2)
						{
							pf = Media::PF_PAL_W2;
						}
						else if (bpp == 4)
						{
							pf = Media::PF_PAL_W4;
						}
						else if (bpp == 8)
						{
							pf = Media::PF_PAL_W8;
						}
						else if (bpp == 16)
						{
							pf = Media::PF_LE_W16;
						}
					}
					else if (nChannels == 2)
					{
						if (bpp == 16)
						{
							pf = Media::PF_W8A8;
						}
						else if (bpp == 32)
						{
							pf = Media::PF_LE_W16A16;
						}
					}
				}
				Data::ByteArrayR jpegTables = Data::ByteArrayR((UInt8*)&pf, 0);
				Media::ColorProfile color(Media::ColorProfile::CPT_PUNKNOWN);
				if (nnexif->GetExifItem(34675).SetTo(item))
				{
					NN<Media::ICCProfile> icc;
					if (Media::ICCProfile::Parse(Data::ByteArrayR(item->dataBuff.GetOpt<UInt8>().OrNull(), item->cnt)).SetTo(icc))
					{
						icc->GetRedTransferParam(color.GetRTranParam());
						icc->GetGreenTransferParam(color.GetGTranParam());
						icc->GetBlueTransferParam(color.GetBTranParam());
						icc->GetColorPrimaries(color.GetPrimaries());
						color.SetRAWICC(item->dataBuff.GetOpt<UInt8>().OrNull());
						icc.Delete();
					}
				}
				if (nnexif->GetExifItem(347).SetTo(item))
				{
					jpegTables = Data::ByteArrayR(item->dataBuff.GetOpt<UInt8>().OrNull(), item->cnt);
					i = jpegTables.GetSize();
					if (i > 4)
					{
						if (jpegTables[0] == 0xff && jpegTables[1] == 0xD8 && jpegTables[i - 2] == 0xff && jpegTables[i - 1] == 0xD9)
						{
							jpegTables = jpegTables.SubArray(2, i - 4);
						}
					}
				}

//					printf("Image bpp = %d, pf = %s\r\n", (UInt32)storeBPP, Media::PixelFormatGetName(pf).v.Ptr());
				NEW_CLASSNN(img, Media::StaticImage(Math::Size2D<UIntOS>(imgWidth, imgHeight), 0, storeBPP, pf, 0, color, Media::ColorProfile::YUVT_UNKNOWN, (bpp == 32 || bpp == 64)?Media::AT_ALPHA:Media::AT_ALPHA_ALL_FF, Media::YCOFST_C_CENTER_LEFT));
				Data::ByteArray imgData = img->GetDataArray();
				UIntOS jpgOfst;
				UIntOS jpgLeng;
				UIntOS x;
				UIntOS y;
				UIntOS bpl = img->GetDataBpl();
				UIntOS copyWidth;
				UIntOS copyHeight = tileHeight;
				UnsafeArray<UInt8> imgPal;
				Data::ByteBuffer jpgBuff(stripLengs[0] + jpegTables.GetSize());
				Media::JPEGDecoder jpgDecoder;
				x = 0;
				y = 0;
				i = 0;
				while (i < nStrip)
				{
					if (nStrip == 1)
					{
						jpgOfst = stripOfst;
						jpgLeng = stripLeng;
					}
					else
					{
						jpgOfst = stripOfsts[i];
						jpgLeng = stripLengs[i];
					}
					if (jpgBuff.GetSize() < jpgLeng + jpegTables.GetSize())
					{
						jpgBuff.ChangeSizeAndIgnoreData(jpgLeng + jpegTables.GetSize());
					}
					if (fd->GetRealData(jpgOfst, jpgLeng, jpgBuff + jpegTables.GetSize()) == jpgLeng)
					{
						if (jpegTables.GetSize() > 0)
						{
							jpgBuff[0] = 0xff;
							jpgBuff[1] = 0xd8;
							jpgBuff.CopyFrom(2, jpegTables);
							jpgLeng += jpegTables.GetSize();
						}
						//printf("InnerImage ofst = %d, leng = %d, jpgLeng = %d\r\n", jpgOfst, stripLengs[i], (UInt32)jpgLeng);
						if (imgWidth - x < tileWidth)
						{
							copyWidth = imgWidth - x;
						}
						else
						{
							copyWidth = tileWidth;
						}
						if (!jpgDecoder.Decode(jpgBuff.SubArray(0, jpgLeng), &imgData[y * bpl + (x * storeBPP >> 3)], bpl, copyWidth, copyHeight, pf))
						{
							printf("TIFFParser: InnerImage Error in parsing inner jpg\r\n");
						}
					}
					x += tileWidth;
					if (x >= imgWidth)
					{
						y += tileHeight;
						x = 0;
						if (imgHeight - y < tileHeight)
						{
							copyHeight = imgHeight - y;
						}
					}
					i++;
				}
				if (stripOfsts)
				{
					MemFree(stripOfsts);
				}
				if (stripLengs)
				{
					MemFree(stripLengs);
				}
				if (bpp <= 8 && img->pal.SetTo(imgPal))
				{
					UIntOS j;
					if (photometricInterpretation == 3)
					{
						j = (UIntOS)1 << bpp;
						i = 0;
						UnsafeArray<UInt16> pal;
						if (nnexif->GetExifUInt16(0x140).SetTo(pal))
						{
							while (i < j)
							{
								imgPal[i << 2] = (UInt8)(pal[(j << 1) + i] >> 8);
								imgPal[(i << 2) + 1] = (UInt8)(pal[j + i] >> 8);
								imgPal[(i << 2) + 2] = (UInt8)(pal[i] >> 8);
								imgPal[(i << 2) + 3] = 0xff;
								i++;
							}
						}
						else
						{
							while (i < j)
							{
								imgPal[i << 2] = 0;
								imgPal[(i << 2) + 1] = 0;
								imgPal[(i << 2) + 2] = 0;
								imgPal[(i << 2) + 3] = 0xff;
								i++;
							}
						}
					}
					else if (photometricInterpretation == 0) //whiteIsZero
					{
						UInt8 v;
						i = (UIntOS)1 << bpp;
						j = i - 1;
						while (i-- > 0)
						{
							v = (UInt8)(i * 255 / j);
							imgPal[i << 2] = v;
							imgPal[(i << 2) + 1] = v;
							imgPal[(i << 2) + 2] = v;
							imgPal[(i << 2) + 3] = 0xff;
						}
	
						imgData = img->GetDataArray();
						i = ((imgWidth * bpp + 7) >> 3) * imgHeight;
						while (i-- > 0)
						{
							imgData[0] = (UInt8)(255 - imgData[0]);
							imgData += 1;
						}
					}
					else if (photometricInterpretation == 1) //blackIsZero
					{
						UInt8 v;
						i = (UIntOS)1 << bpp;
						j = i - 1;
						while (i-- > 0)
						{
							v = (UInt8)(i * 255 / j);
							imgPal[i << 2] = v;
							imgPal[(i << 2) + 1] = v;
							imgPal[(i << 2) + 2] = v;
							imgPal[(i << 2) + 3] = 0xff;
						}
					}
				}
				img->SetEXIFData(nnexif->Clone());
				Double dpi;
				if ((dpi = nnexif->GetHDPI()) != 0)
				{
					img->info.hdpi = dpi;
				}
				if ((dpi = nnexif->GetVDPI()) != 0)
				{
					img->info.vdpi = dpi;
				}
				imgList->AddImage(img, 1000);
				processed = true;
			}
			else if (nStrip == 1)
			{
				Data::ByteArrayR jpegTables = Data::ByteArrayR((UInt8*)&pf, 0);
				if (nnexif->GetExifItem(347).SetTo(item))
				{
					jpegTables = Data::ByteArrayR(item->dataBuff.GetOpt<UInt8>().OrNull(), item->cnt);
					i = jpegTables.GetSize();
					if (i > 4)
					{
						if (jpegTables[0] == 0xff && jpegTables[1] == 0xD8 && jpegTables[i - 2] == 0xff && jpegTables[i - 1] == 0xD9)
						{
							jpegTables = jpegTables.SubArray(2, i - 4);
						}
					}
				}
				Data::ByteBuffer jpgBuff(stripLeng + jpegTables.GetSize());
				UIntOS jpgLeng = stripLeng;
				if (fd->GetRealData(stripOfst, jpgLeng, jpgBuff + jpegTables.GetSize()) == jpgLeng)
				{
					if (jpegTables.GetSize() > 0)
					{
						jpgBuff[0] = 0xff;
						jpgBuff[1] = 0xd8;
						jpgBuff.CopyFrom(2, jpegTables);
						jpgLeng += jpegTables.GetSize();
					}

					Media::JPEGDecoder jpgDecoder;
					if (jpgDecoder.DecodeImage(jpgBuff.SubArray(0, jpgLeng)).SetTo(img))
					{
						if (exif.SetTo(nnexif))
						{
							img->SetEXIFData(nnexif).Delete();
							exif = nullptr;
						}
						imgList->AddImage(img, 1000);
						if (stripOfsts)
						{
							MemFree(stripOfsts);
						}
						if (stripLengs)
						{
							MemFree(stripLengs);
						}
						processed = true;
					}
					else
					{
						printf("TIFFParser: Error in decoding single inner jpg\r\n");
						valid = false;
					}
				}
				else
				{
					printf("TIFFParser: Error in reading single inner jpg\r\n");
					valid = false;
				}
			}
			else
			{
				valid = false;
			}
		}
		else if (compression == 8) // ZIP Compression
		{
		}
		else
		{
			valid = false;
		}

		if (sampleFormat == 3)
		{
			if (nChannels == 1 && bpp <= 32)
			{
				pf = Media::PF_LE_FW32;
				storeBPP = 32;
			}
			else if (nChannels == 2 && bpp <= 64)
			{
				pf = Media::PF_LE_FW32A32;
				storeBPP = 64;
			}
			else if (nChannels == 3 && bpp <= 96)
			{
				pf = Media::PF_LE_FB32G32R32;
				storeBPP = 96;
			}
			else if (nChannels == 4 && bpp <= 128)
			{
				pf = Media::PF_LE_FB32G32R32A32;
				storeBPP = 128;
			}
		}
		else
		{
			if (photometricInterpretation == 1 || photometricInterpretation == 2)
			{
				if (nChannels == 1)
				{
					if (bpp == 1)
					{
						pf = Media::PF_PAL_W1;
					}
					else if (bpp == 2)
					{
						pf = Media::PF_PAL_W2;
					}
					else if (bpp == 4)
					{
						pf = Media::PF_PAL_W4;
					}
					else if (bpp == 8)
					{
						pf = Media::PF_PAL_W8;
					}
					else if (bpp == 16)
					{
						pf = Media::PF_LE_W16;
					}
				}
				else if (nChannels == 2)
				{
					if (bpp == 16)
					{
						pf = Media::PF_W8A8;
					}
					else if (bpp == 32)
					{
						pf = Media::PF_LE_W16A16;
					}
				}
			}
		}

		if (!valid)
		{
			exif.Delete();
			if (stripOfsts)
			{
				MemFree(stripOfsts);
			}
			if (stripLengs)
			{
				MemFree(stripLengs);
			}
			if (imgList->GetCount() > 0)
			{
				printf("TIFFParser: Some inner images are failed to parse\r\n");
			}
			else
			{
				imgList.Delete();
				optTileMap.Delete();
				bo.Delete();
				return nullptr;
			}
		}
		else if (processed)
		{
		}
		else
		{
			Media::ColorProfile color(Media::ColorProfile::CPT_PUNKNOWN);
			if (nnexif->GetExifItem(34675).SetTo(item))
			{
				NN<Media::ICCProfile> icc;
				if (Media::ICCProfile::Parse(Data::ByteArrayR(item->dataBuff.GetOpt<UInt8>().OrNull(), item->cnt)).SetTo(icc))
				{
					icc->GetRedTransferParam(color.GetRTranParam());
					icc->GetGreenTransferParam(color.GetGTranParam());
					icc->GetBlueTransferParam(color.GetBTranParam());
					icc->GetColorPrimaries(color.GetPrimaries());
					color.SetRAWICC(item->dataBuff.GetOpt<UInt8>().OrNull());
					icc.Delete();
				}
			}

			NEW_CLASSNN(img, Media::StaticImage(Math::Size2D<UIntOS>(imgWidth, imgHeight), 0, storeBPP, pf, 0, color, Media::ColorProfile::YUVT_UNKNOWN, (bpp == 32 || bpp == 64)?Media::AT_ALPHA:Media::AT_ALPHA_ALL_FF, Media::YCOFST_C_CENTER_LEFT));
			Data::ByteArray imgData;
			UnsafeArrayOpt<UInt8> planarBuff = nullptr;
			UnsafeArray<UInt8> nnplanarBuff;
			UnsafeArray<UInt8> imgPal;
			if (sampleFormat == 3)
			{
				nnplanarBuff = MemAllocArr(UInt8, imgWidth * imgHeight * bpp >> 3);
				imgData = Data::ByteArray(nnplanarBuff, imgWidth * imgHeight * bpp >> 3);
				planarBuff = nnplanarBuff;
			}
			else if (planarConfiguration == 2 && nChannels > 1)
			{
				nnplanarBuff = MemAllocArr(UInt8, imgWidth * imgHeight * bpp >> 3);
				imgData = Data::ByteArray(nnplanarBuff, imgWidth * imgHeight * bpp >> 3);
				planarBuff = nnplanarBuff;
			}
			else
			{
				imgData = img->GetDataArray();
			}
			if (compression == 32773)
			{
				UIntOS maxLeng;
				UIntOS lengLeft;
				UIntOS destSize;
				if (nStrip == 1)
				{
					Data::ByteBuffer compImgData(stripLeng);
					lengLeft = fd->GetRealData(stripOfst, stripLeng, compImgData);
					Data::Compress::PackBits::Decompress(imgData.Arr(), destSize, compImgData.Arr(), lengLeft);
				}
				else
				{
					maxLeng = stripLengs[i = nStrip - 1];
					while (i-- > 0)
					{
						if (stripLengs[i] > maxLeng)
							maxLeng = stripLengs[i];
					}
					Data::ByteBuffer compImgData(maxLeng);

//					IntOS dbpl = imgWidth * bpp >> 3;
//					IntOS decBpl = (((imgWidth * bpp) & ~7) + 7)/ 8;
					i = 0;
					while (i < nStrip)
					{
						//fd->GetRealData(stripOfsts[i], stripLengs[i], imgData);
						//imgData += stripLengs[i];

						lengLeft = fd->GetRealData(stripOfsts[i], stripLengs[i], compImgData);
						Data::Compress::PackBits::Decompress(imgData.Arr(), destSize, compImgData.Arr(), lengLeft);
						imgData = imgData.SubArray(destSize);

						i++;
					}
				}
			}
			else if (compression == 5 || compression == 8)
			{
				UIntOS maxLeng;
				UIntOS lengLeft;
				UIntOS destSize;
				if (compression == 5)
				{
					Data::Compress::LZWDecompressor lzw;
					if (nStrip == 1)
					{
						Data::ByteBuffer compImgData(stripLeng);
						lengLeft = fd->GetRealData(stripOfst, stripLeng, compImgData);
						lzw.Decompress(imgData, destSize, compImgData.SubArray(0, lengLeft));
					}
					else
					{
						maxLeng = stripLengs[i = nStrip - 1];
						while (i-- > 0)
						{
							if (stripLengs[i] > maxLeng)
								maxLeng = stripLengs[i];
						}
						Data::ByteBuffer compImgData(maxLeng);

						UIntOS dbpl = ((imgWidth * bpp) + 7) >> 3;
//						IntOS decBpl = (((imgWidth * bpp) & ~7) + 7)/ 8;
						UIntOS decSize = dbpl * rowsPerStrip;
						i = 0;
						while (i < nStrip)
						{
							lengLeft = fd->GetRealData(stripOfsts[i], stripLengs[i], compImgData);
							destSize = 0;
							if (i == 4748)
							{
								i = 4748;
							}
							lzw.Decompress(imgData, destSize, compImgData.SubArray(0, lengLeft));
							if (destSize != decSize)
							{
								destSize = decSize;
							}
							imgData = imgData.SubArray(destSize);

							i++;
						}
					}
				}
				else if (compression == 8)
				{
					if (nStrip == 1)
					{
						Data::ByteBuffer compImgData(stripLeng);
						lengLeft = fd->GetRealData(stripOfst, stripLeng, compImgData);
						Data::Compress::Inflater::DecompressDirect(imgData, destSize, compImgData.SubArray(0, lengLeft), false);
					}
					else
					{
						maxLeng = stripLengs[i = nStrip - 1];
						while (i-- > 0)
						{
							if (stripLengs[i] > maxLeng)
								maxLeng = stripLengs[i];
						}
						Data::ByteBuffer compImgData(maxLeng);

//						IntOS dbpl = imgWidth * bpp >> 3;
//						IntOS decBpl = (((imgWidth * bpp) & ~7) + 7)/ 8;
						Bool hasHeader = false;
						i = 0;
						while (i < nStrip)
						{
							//fd->GetRealData(stripOfsts[i], stripLengs[i], imgData);
							//imgData += stripLengs[i];

							lengLeft = fd->GetRealData(stripOfsts[i], stripLengs[i], compImgData);
							if (!Data::Compress::Inflater::DecompressDirect(imgData, destSize, compImgData.SubArray(0, lengLeft), hasHeader))
							{
								if (!hasHeader)
								{
									if (!Data::Compress::Inflater::DecompressDirect(imgData, destSize, compImgData.SubArray(0, lengLeft), true))
									{
										printf("TIFFParser: Error in decompress using Inflater with Header\r\n");
									}
									else
									{
										hasHeader = true;
									}
								}
								else
								{
									printf("TIFFParser: Error in decompress using Inflater: i = %d, ofst = %d, size = %d\r\n", (UInt32)i, stripOfsts[i], stripLengs[i]);
								}
							}
							imgData = imgData.SubArray(destSize);

							i++;
						}
					}
				}
			}
			else
			{
				if (tileMode)
				{
					if (nStrip == 1)
					{
						fd->GetRealData(stripOfst, stripLeng, imgData);
					}
					else
					{
						UIntOS x;
						UIntOS y;
						UnsafeArray<UInt8> tileBuff = MemAllocArr(UInt8, stripLengs[0]);
						UIntOS bpl = img->GetDataBpl();
						UIntOS copySize = (tileWidth * storeBPP >> 3);
						UIntOS copyHeight = tileHeight;
						if (copyHeight > imgHeight)
						{
							copyHeight = imgHeight;
						}
						x = 0;
						y = 0;
						i = 0;
						while (i < nStrip)
						{
							fd->GetRealData(stripOfsts[i], stripLengs[i], Data::ByteArray(tileBuff, stripLengs[i]));
							if (x + tileWidth > imgWidth)
							{
								ImageCopy_ImgCopy(tileBuff.Ptr(), &imgData[y * bpl + (x * storeBPP >> 3)], (imgWidth - x) * storeBPP >> 3, copyHeight, (IntOS)copySize, (IntOS)bpl);
							}
							else
							{
								ImageCopy_ImgCopy(tileBuff.Ptr(), &imgData[y * bpl + (x * storeBPP >> 3)], copySize, copyHeight, (IntOS)copySize, (IntOS)bpl);
							}
							x += tileWidth;
							if (x >= imgWidth)
							{
								y += tileHeight;
								x = 0;
								if (imgHeight - y < tileHeight)
								{
									copyHeight = imgHeight - y;
								}
							}
							i++;
						}
						MemFreeArr(tileBuff);
					}
				}
				else if (nStrip == 1)
				{
					fd->GetRealData(stripOfst, stripLeng, imgData);
				}
				else
				{
					i = 0;
					while (i < nStrip)
					{
						fd->GetRealData(stripOfsts[i], stripLengs[i], imgData);
						imgData = imgData.SubArray(stripLengs[i]);
						i++;
					}
				}
			}

			if (sampleFormat == 3 && predictor == 3 && planarBuff.SetTo(nnplanarBuff))
			{
				UnsafeArray<UInt8> tmpBuff;
				UnsafeArray<UInt8> tmpPtr;
				UnsafeArray<UInt8> tmpPtr2;
				Data::ByteArray tmpArray;
				UInt8 lastPx[4];
				UIntOS bytePerChannels = (bpp >> 3) / nChannels;
				UIntOS l;
				if (planarConfiguration == 2)
				{
					tmpBuff = MemAllocArr(UInt8, bytePerChannels * imgWidth);
					imgData = Data::ByteArray(nnplanarBuff, imgWidth * imgHeight * bpp >> 3);
					if (bo->IsBigEndian())
					{
						i = nChannels;
						while (i-- > 0)
						{
							j = imgHeight;
							while (j-- > 0)
							{
								tmpPtr = imgData.Arr();
								k = bytePerChannels;
								while (k-- > 0)
								{
									tmpPtr2 = tmpBuff + bytePerChannels - k - 1;
									lastPx[0] = 0;
									l = imgWidth;
									while (l-- > 0)
									{
										lastPx[0] = (UInt8)(lastPx[0] + *tmpPtr++);
										tmpPtr2[0] = lastPx[0];
										tmpPtr2 += bytePerChannels;
									}
								}
								imgData.CopyFrom(0, Data::ByteArrayR(tmpBuff, bytePerChannels * imgWidth));
								imgData = imgData.SubArray(bytePerChannels * imgWidth);
							}
						}
					}
					else
					{
						i = nChannels;
						while (i-- > 0)
						{
							j = imgHeight;
							while (j-- > 0)
							{
								tmpPtr = imgData.Arr();
								k = bytePerChannels;
								while (k-- > 0)
								{
									tmpPtr2 = tmpBuff;
									lastPx[0] = 0;
									l = imgWidth;
									while (l-- > 0)
									{
										lastPx[0] = (UInt8)(lastPx[0] + *tmpPtr++);
										tmpPtr2[k] = lastPx[0];
										tmpPtr2 += bytePerChannels;
									}
								}
								imgData.CopyFrom(0, Data::ByteArrayR(tmpBuff, bytePerChannels * imgWidth));
								imgData = imgData.SubArray(bytePerChannels * imgWidth);
							}
						}
					}
					MemFreeArr(tmpBuff);
				}
				else
				{
					tmpBuff = MemAllocArr(UInt8, bytePerChannels * imgWidth * nChannels);
					/////////////////////////////////////////////////////
					if (bo->IsBigEndian())
					{
						imgData = Data::ByteArray(nnplanarBuff, imgWidth * imgHeight * bpp >> 3);
						i = imgHeight;
						while (i-- > 0)
						{
							tmpArray = imgData;
							j = bytePerChannels;
							while (j-- > 0)
							{
								tmpPtr2 = tmpBuff + bytePerChannels - j - 1;
								k = nChannels;
								while (k-- > 0)
								{
									lastPx[k] = 0;
								}
								k = imgWidth;
								while (k-- > 0)
								{
									l = nChannels;
									while (l-- > 0)
									{
										lastPx[l] = (UInt8)(lastPx[l] + tmpArray[0]);
										tmpArray++;
										tmpPtr2[0] = lastPx[l];
										tmpPtr2 += bytePerChannels;
									}
								}
							}
							imgData.CopyFrom(0, Data::ByteArrayR(tmpBuff, bytePerChannels * imgWidth * nChannels));
							imgData = tmpArray;
						}
					}
					else
					{
						imgData = Data::ByteArray(nnplanarBuff, imgWidth * imgHeight * bpp >> 3);
						i = imgHeight;
						while (i-- > 0)
						{
							tmpArray = imgData;
							j = bytePerChannels;
							while (j-- > 0)
							{
								tmpPtr2 = tmpBuff + j;
								k = nChannels;
								while (k-- > 0)
								{
									lastPx[k] = 0;
								}
								k = imgWidth;
								while (k-- > 0)
								{
									l = nChannels;
									while (l-- > 0)
									{
										lastPx[l] = (UInt8)(lastPx[l] + tmpArray[0]);
										tmpArray++;
										tmpPtr2[0] = lastPx[l];
										tmpPtr2 += bytePerChannels;
									}
								}
							}
							imgData.CopyFrom(0, Data::ByteArrayR(tmpBuff, bytePerChannels * imgWidth * nChannels));
							imgData = tmpArray;
						}
					}
					MemFreeArr(tmpBuff);
				}
			}

			if (sampleFormat == 3 && planarBuff.SetTo(nnplanarBuff))
			{
				if (nChannels == 1)
				{
					if (bpp == 16)
					{
						UnsafeArray<UInt8> srcPtr = nnplanarBuff;
						imgData = img->GetDataArray();
						i = imgWidth * imgHeight;
						while (i-- > 0)
						{
							WriteLFloat(&imgData[0], bo->GetFloat16(srcPtr + 0));
							srcPtr += 2;
							imgData += 4;
						}
					}
					else if (bpp == 24)
					{
						UnsafeArray<UInt8> srcPtr = nnplanarBuff;
						imgData = img->GetDataArray();
						i = imgWidth * imgHeight;
						while (i-- > 0)
						{
							WriteLFloat(&imgData[0], bo->GetFloat24(srcPtr + 0));
							srcPtr += 3;
							imgData += 4;
						}
					}
					else if (bpp == 32)
					{
						UnsafeArray<UInt8> srcPtr = nnplanarBuff;
						imgData = img->GetDataArray();
						i = imgWidth * imgHeight;
						while (i-- > 0)
						{
							WriteLFloat(&imgData[0], bo->GetFloat32(srcPtr + 0));
							srcPtr += 4;
							imgData += 4;
						}
					}
				}
				else if (nChannels == 2)
				{
					if (bpp == 32)
					{
						if (planarConfiguration == 2)
						{
							UnsafeArray<UInt8> wPtr = nnplanarBuff;
							UnsafeArray<UInt8> aPtr = wPtr + imgWidth * imgHeight * 2;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat16(wPtr));
								WriteLFloat(&imgData[4], bo->GetFloat16(aPtr));
								wPtr += 2;
								aPtr += 2;
								imgData += 8;
							}
						}
						else
						{
							UnsafeArray<UInt8> srcPtr = nnplanarBuff;
							imgData = img->GetDataArray();;
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat16(srcPtr + 0));
								WriteLFloat(&imgData[4], bo->GetFloat16(srcPtr + 2));
								srcPtr += 4;
								imgData += 8;
							}
						}
					}
					else if (bpp == 48)
					{
						if (planarConfiguration == 2)
						{
							UnsafeArray<UInt8> wPtr = nnplanarBuff;
							UnsafeArray<UInt8> aPtr = wPtr + imgWidth * imgHeight * 3;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat24(wPtr));
								WriteLFloat(&imgData[4], bo->GetFloat24(aPtr));
								wPtr += 3;
								aPtr += 3;
								imgData += 8;
							}
						}
						else
						{
							UnsafeArray<UInt8> srcPtr = nnplanarBuff;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat24(srcPtr + 0));
								WriteLFloat(&imgData[4], bo->GetFloat24(srcPtr + 3));
								srcPtr += 6;
								imgData += 8;
							}
						}
					}
					else if (bpp == 64)
					{
						if (planarConfiguration == 2)
						{
							UnsafeArray<UInt8> wPtr = nnplanarBuff;
							UnsafeArray<UInt8> aPtr = wPtr + imgWidth * imgHeight * 4;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat32(wPtr));
								WriteLFloat(&imgData[4], bo->GetFloat32(aPtr));
								wPtr += 4;
								aPtr += 4;
								imgData += 8;
							}
						}
						else
						{
							UnsafeArray<UInt8> srcPtr = nnplanarBuff;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat32(srcPtr + 0));
								WriteLFloat(&imgData[4], bo->GetFloat32(srcPtr + 4));
								srcPtr += 8;
								imgData += 8;
							}
						}
					}
				}
				else if (nChannels == 3)
				{
					if (bpp == 48)
					{
						if (planarConfiguration == 2)
						{
							UnsafeArray<UInt8> rPtr = nnplanarBuff;
							UnsafeArray<UInt8> gPtr = rPtr + imgWidth * imgHeight * 2;
							UnsafeArray<UInt8> bPtr = gPtr + imgWidth * imgHeight * 2;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat16(bPtr));
								WriteLFloat(&imgData[4], bo->GetFloat16(gPtr));
								WriteLFloat(&imgData[8], bo->GetFloat16(rPtr));
								rPtr += 2;
								gPtr += 2;
								bPtr += 2;
								imgData += 12;
							}
						}
						else
						{
							UnsafeArray<UInt8> srcPtr = nnplanarBuff;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat16(srcPtr + 4));
								WriteLFloat(&imgData[4], bo->GetFloat16(srcPtr + 2));
								WriteLFloat(&imgData[8], bo->GetFloat16(srcPtr + 0));
								srcPtr += 6;
								imgData += 12;
							}
						}
					}
					else if (bpp == 72)
					{
						if (planarConfiguration == 2)
						{
							UnsafeArray<UInt8> rPtr = nnplanarBuff;
							UnsafeArray<UInt8> gPtr = rPtr + imgWidth * imgHeight * 3;
							UnsafeArray<UInt8> bPtr = gPtr + imgWidth * imgHeight * 3;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat24(bPtr));
								WriteLFloat(&imgData[4], bo->GetFloat24(gPtr));
								WriteLFloat(&imgData[8], bo->GetFloat24(rPtr));
								rPtr += 3;
								gPtr += 3;
								bPtr += 3;
								imgData += 12;
							}
						}
						else
						{
							UnsafeArray<UInt8> srcPtr = nnplanarBuff;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat24(srcPtr + 6));
								WriteLFloat(&imgData[4], bo->GetFloat24(srcPtr + 3));
								WriteLFloat(&imgData[8], bo->GetFloat24(srcPtr + 0));
								srcPtr += 9;
								imgData += 12;
							}
						}
					}
					else if (bpp == 96)
					{
						if (planarConfiguration == 2)
						{
							UnsafeArray<UInt8> rPtr = nnplanarBuff;
							UnsafeArray<UInt8> gPtr = rPtr + imgWidth * imgHeight * 4;
							UnsafeArray<UInt8> bPtr = gPtr + imgWidth * imgHeight * 4;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat32(bPtr));
								WriteLFloat(&imgData[4], bo->GetFloat32(gPtr));
								WriteLFloat(&imgData[8], bo->GetFloat32(rPtr));
								rPtr += 4;
								gPtr += 4;
								bPtr += 4;
								imgData += 12;
							}
						}
						else
						{
							UnsafeArray<UInt8> srcPtr = nnplanarBuff;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat32(srcPtr + 8));
								WriteLFloat(&imgData[4], bo->GetFloat32(srcPtr + 4));
								WriteLFloat(&imgData[8], bo->GetFloat32(srcPtr + 0));
								srcPtr += 12;
								imgData += 12;
							}
						}
					}
				}
				else if (nChannels == 4)
				{
					if (bpp == 64)
					{
						if (planarConfiguration == 2)
						{
							UnsafeArray<UInt8> rPtr = nnplanarBuff;
							UnsafeArray<UInt8> gPtr = rPtr + imgWidth * imgHeight * 2;
							UnsafeArray<UInt8> bPtr = gPtr + imgWidth * imgHeight * 2;
							UnsafeArray<UInt8> aPtr = bPtr + imgWidth * imgHeight * 2;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat16(bPtr));
								WriteLFloat(&imgData[4], bo->GetFloat16(gPtr));
								WriteLFloat(&imgData[8], bo->GetFloat16(rPtr));
								WriteLFloat(&imgData[12], bo->GetFloat16(aPtr));
								rPtr += 2;
								gPtr += 2;
								bPtr += 2;
								aPtr += 2;
								imgData += 16;
							}
						}
						else
						{
							UnsafeArray<UInt8> srcPtr = nnplanarBuff;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat16(srcPtr + 4));
								WriteLFloat(&imgData[4], bo->GetFloat16(srcPtr + 2));
								WriteLFloat(&imgData[8], bo->GetFloat16(srcPtr + 0));
								WriteLFloat(&imgData[12], bo->GetFloat16(srcPtr + 6));
								srcPtr += 8;
								imgData += 16;
							}
						}
					}
					else if (bpp == 96)
					{
						if (planarConfiguration == 2)
						{
							UnsafeArray<UInt8> rPtr = nnplanarBuff;
							UnsafeArray<UInt8> gPtr = rPtr + imgWidth * imgHeight * 3;
							UnsafeArray<UInt8> bPtr = gPtr + imgWidth * imgHeight * 3;
							UnsafeArray<UInt8> aPtr = bPtr + imgWidth * imgHeight * 3;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat24(bPtr));
								WriteLFloat(&imgData[4], bo->GetFloat24(gPtr));
								WriteLFloat(&imgData[8], bo->GetFloat24(rPtr));
								WriteLFloat(&imgData[12], bo->GetFloat24(aPtr));
								rPtr += 3;
								gPtr += 3;
								bPtr += 3;
								aPtr += 3;
								imgData += 16;
							}
						}
						else
						{
							UnsafeArray<UInt8> srcPtr = nnplanarBuff;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat24(srcPtr + 6));
								WriteLFloat(&imgData[4], bo->GetFloat24(srcPtr + 3));
								WriteLFloat(&imgData[8], bo->GetFloat24(srcPtr + 0));
								WriteLFloat(&imgData[12], bo->GetFloat24(srcPtr + 9));
								srcPtr += 12;
								imgData += 16;
							}
						}
					}
					else if (bpp == 128)
					{
						if (planarConfiguration == 2)
						{
							UnsafeArray<UInt8> rPtr = nnplanarBuff;
							UnsafeArray<UInt8> gPtr = rPtr + imgWidth * imgHeight * 4;
							UnsafeArray<UInt8> bPtr = gPtr + imgWidth * imgHeight * 4;
							UnsafeArray<UInt8> aPtr = bPtr + imgWidth * imgHeight * 4;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat32(bPtr));
								WriteLFloat(&imgData[4], bo->GetFloat32(gPtr));
								WriteLFloat(&imgData[8], bo->GetFloat32(rPtr));
								WriteLFloat(&imgData[12], bo->GetFloat32(aPtr));
								rPtr += 4;
								gPtr += 4;
								bPtr += 4;
								aPtr += 4;
								imgData += 16;
							}
						}
						else
						{
							UnsafeArray<UInt8> srcPtr = nnplanarBuff;
							imgData = img->GetDataArray();
							i = imgWidth * imgHeight;
							while (i-- > 0)
							{
								WriteLFloat(&imgData[0], bo->GetFloat32(srcPtr + 8));
								WriteLFloat(&imgData[4], bo->GetFloat32(srcPtr + 4));
								WriteLFloat(&imgData[8], bo->GetFloat32(srcPtr + 0));
								WriteLFloat(&imgData[12], bo->GetFloat32(srcPtr + 12));
								srcPtr += 16;
								imgData += 16;
							}
						}
					}
				}
			}
			else if (bpp <= 8 && img->pal.SetTo(imgPal))
			{
				UIntOS j;
				if (photometricInterpretation == 3)
				{
					j = (UIntOS)1 << bpp;
					i = 0;
					UnsafeArray<UInt16> pal;
					if (nnexif->GetExifUInt16(0x140).SetTo(pal))
					{
						while (i < j)
						{
							imgPal[i << 2] = (UInt8)(pal[(j << 1) + i] >> 8);
							imgPal[(i << 2) + 1] = (UInt8)(pal[j + i] >> 8);
							imgPal[(i << 2) + 2] = (UInt8)(pal[i] >> 8);
							imgPal[(i << 2) + 3] = 0xff;
							i++;
						}
					}
					else
					{
						while (i < j)
						{
							imgPal[i << 2] = 0;
							imgPal[(i << 2) + 1] = 0;
							imgPal[(i << 2) + 2] = 0;
							imgPal[(i << 2) + 3] = 0xff;
							i++;
						}
					}
				}
				else if (photometricInterpretation == 0) //whiteIsZero
				{
					UInt8 v;
					i = (UIntOS)1 << bpp;
					j = i - 1;
					while (i-- > 0)
					{
						v = (UInt8)(i * 255 / j);
						imgPal[i << 2] = v;
						imgPal[(i << 2) + 1] = v;
						imgPal[(i << 2) + 2] = v;
						imgPal[(i << 2) + 3] = 0xff;
					}

					imgData = img->GetDataArray();
					i = ((imgWidth * bpp + 7) >> 3) * imgHeight;
					while (i-- > 0)
					{
						imgData[0] = (UInt8)(255 - imgData[0]);
						imgData += 1;
					}
				}
				else if (photometricInterpretation == 1) //blackIsZero
				{
					UInt8 v;
					i = (UIntOS)1 << bpp;
					j = i - 1;
					while (i-- > 0)
					{
						v = (UInt8)(i * 255 / j);
						imgPal[i << 2] = v;
						imgPal[(i << 2) + 1] = v;
						imgPal[(i << 2) + 2] = v;
						imgPal[(i << 2) + 3] = 0xff;
					}
				}
			}
			else if (nChannels == 1 && bpp == 16)
			{
				imgData = img->GetDataArray();
				if (bo->IsBigEndian())
				{
					i = imgWidth * imgHeight;
					while (i-- > 0)
					{
						WriteLInt16(&imgData[0], ReadMInt16(&imgData[0]));
						imgData += 2;
					}
				}
			}
			else if (nChannels == 2 && bpp == 16)
			{
				if (planarConfiguration == 2 && planarBuff.SetTo(nnplanarBuff))
				{
					UnsafeArray<UInt8> wPtr = nnplanarBuff;
					UnsafeArray<UInt8> aPtr = wPtr + imgWidth * imgHeight;
					imgData = img->GetDataArray();
					i = imgWidth * imgHeight;
					while (i-- > 0)
					{
						imgData[0] = *wPtr++;
						imgData[1] = *aPtr++;
						imgData += 2;
					}
				}
				else
				{
				}
			}
			else if (nChannels == 2 && bpp == 32)
			{
				if (planarConfiguration == 2 && planarBuff.SetTo(nnplanarBuff))
				{
					UnsafeArray<UInt8> wPtr = nnplanarBuff;
					UnsafeArray<UInt8> aPtr = wPtr + imgWidth * imgHeight * 2;
					imgData = img->GetDataArray();
					i = imgWidth * imgHeight;
					if (bo->IsBigEndian())
					{
						while (i-- > 0)
						{
							WriteLInt16(&imgData[0], ReadMInt16(wPtr));
							WriteLInt16(&imgData[2], ReadMInt16(aPtr));
							wPtr += 2;
							aPtr += 2;
							imgData += 4;
						}
					}
					else
					{
					while (i-- > 0)
					{
						WriteLInt16(&imgData[0], ReadLInt16(wPtr.Ptr()));
						WriteLInt16(&imgData[2], ReadLInt16(aPtr.Ptr()));
						wPtr += 2;
						aPtr += 2;
						imgData += 4;
					}
					}
				}
				else
				{
					if (bo->IsBigEndian())
					{
						imgData = img->GetDataArray();
						i = imgWidth * imgHeight;
						while (i-- > 0)
						{
							WriteLInt16(&imgData[0], ReadMInt16(&imgData[0]));
							WriteLInt16(&imgData[2], ReadMInt16(&imgData[2]));
							imgData += 4;
						}
					}
				}
			}
			else if (nChannels == 3 && bpp == 24)
			{
				if (planarConfiguration == 2 && planarBuff.SetTo(nnplanarBuff))
				{
					UnsafeArray<UInt8> rPtr = nnplanarBuff;
					UnsafeArray<UInt8> gPtr = rPtr + imgWidth * imgHeight;
					UnsafeArray<UInt8> bPtr = gPtr + imgWidth * imgHeight;
					imgData = img->GetDataArray();
					i = imgWidth * imgHeight;
					while (i-- > 0)
					{
						imgData[0] = *bPtr++;
						imgData[1] = *gPtr++;
						imgData[2] = *rPtr++;
						imgData += 3;
					}
				}
				else
				{
					UInt8 tmpByte;
					imgData = img->GetDataArray();
					i = imgWidth * imgHeight;
					while (i-- > 0)
					{
						tmpByte = imgData[0];
						imgData[0] = imgData[2];
						imgData[2] = tmpByte;
						imgData += 3;
					}
				}
			}
			else if (nChannels == 4 && bpp == 32)
			{
				if (planarConfiguration == 2 && planarBuff.SetTo(nnplanarBuff))
				{
					UnsafeArray<UInt8> rPtr = nnplanarBuff;
					UnsafeArray<UInt8> gPtr = rPtr + imgWidth * imgHeight;
					UnsafeArray<UInt8> bPtr = gPtr + imgWidth * imgHeight;
					UnsafeArray<UInt8> aPtr = bPtr + imgWidth * imgHeight;
					imgData = img->GetDataArray();
					i = imgWidth * imgHeight;
					while (i-- > 0)
					{
						imgData[0] = *bPtr++;
						imgData[1] = *gPtr++;
						imgData[2] = *rPtr++;
						imgData[3] = *aPtr++;
						imgData += 4;
					}
				}
				else
				{
					UInt8 tmpByte;
					imgData = img->GetDataArray();
					i = imgWidth * imgHeight;
					while (i-- > 0)
					{
						tmpByte = imgData[0];
						imgData[0] = imgData[2];
						imgData[2] = tmpByte;
						imgData += 4;
					}
				}
			}
			else if (nChannels == 3 && bpp == 48)
			{
				if (planarConfiguration == 2 && planarBuff.SetTo(nnplanarBuff))
				{
					UnsafeArray<UInt8> rPtr = nnplanarBuff;
					UnsafeArray<UInt8> gPtr = rPtr + imgWidth * imgHeight * 2;
					UnsafeArray<UInt8> bPtr = gPtr + imgWidth * imgHeight * 2;
					imgData = img->GetDataArray();
					i = imgWidth * imgHeight;
					if (bo->IsBigEndian())
					{
						while (i-- > 0)
						{
							WriteLInt16(&imgData[0], ReadMInt16(bPtr));
							WriteLInt16(&imgData[2], ReadMInt16(gPtr));
							WriteLInt16(&imgData[4], ReadMInt16(rPtr));
							bPtr += 2;
							gPtr += 2;
							rPtr += 2;
							imgData += 6;
						}
					}
					else
					{
						while (i-- > 0)
						{
							WriteLInt16(&imgData[0], ReadLInt16(bPtr.Ptr()));
							WriteLInt16(&imgData[2], ReadLInt16(gPtr.Ptr()));
							WriteLInt16(&imgData[4], ReadLInt16(rPtr.Ptr()));
							bPtr += 2;
							gPtr += 2;
							rPtr += 2;
							imgData += 6;
						}
					}
				}
				else
				{
					Int16 tmpByte;
					imgData = img->GetDataArray();
					i = imgWidth * imgHeight;
					if (bo->IsBigEndian())
					{
						while (i-- > 0)
						{
							tmpByte = ReadMInt16(&imgData[0]);
							WriteLInt16(&imgData[0], ReadMInt16(&imgData[4]));
							WriteLInt16(&imgData[2], ReadMInt16(&imgData[2]));
							WriteLInt16(&imgData[4], tmpByte);
							imgData += 6;
						}
					}
					else
					{
						while (i-- > 0)
						{
							tmpByte = ReadLInt16(&imgData[0]);
							WriteLInt16(&imgData[0], ReadLInt16(&imgData[4]));
							WriteLInt16(&imgData[4], tmpByte);
							imgData += 6;
						}
					}
				}
			}
			else if (nChannels == 4 && bpp == 64)
			{
				if (planarConfiguration == 2 && planarBuff.SetTo(nnplanarBuff))
				{
					UnsafeArray<UInt8> rPtr = nnplanarBuff;
					UnsafeArray<UInt8> gPtr = rPtr + imgWidth * imgHeight * 2;
					UnsafeArray<UInt8> bPtr = gPtr + imgWidth * imgHeight * 2;
					UnsafeArray<UInt8> aPtr = bPtr + imgWidth * imgHeight * 2;
					imgData = img->GetDataArray();
					i = imgWidth * imgHeight;
					if (bo->IsBigEndian())
					{
						while (i-- > 0)
						{
							WriteLInt16(&imgData[0], ReadMInt16(bPtr));
							WriteLInt16(&imgData[2], ReadMInt16(gPtr));
							WriteLInt16(&imgData[4], ReadMInt16(rPtr));
							WriteLInt16(&imgData[6], ReadMInt16(aPtr));
							bPtr += 2;
							gPtr += 2;
							rPtr += 2;
							aPtr += 2;
							imgData += 8;
						}
					}
					else
					{
						while (i-- > 0)
						{
							WriteLInt16(&imgData[0], ReadLInt16(bPtr.Ptr()));
							WriteLInt16(&imgData[2], ReadLInt16(gPtr.Ptr()));
							WriteLInt16(&imgData[4], ReadLInt16(rPtr.Ptr()));
							WriteLInt16(&imgData[6], ReadLInt16(aPtr.Ptr()));
							bPtr += 2;
							gPtr += 2;
							rPtr += 2;
							aPtr += 2;
							imgData += 8;
						}
					}
				}
				else
				{
					Int16 tmpByte;
					imgData = img->GetDataArray();
					i = imgWidth * imgHeight;
					if (bo->IsBigEndian())
					{
						while (i-- > 0)
						{
							tmpByte = ReadMInt16(&imgData[0]);
							WriteLInt16(&imgData[0], ReadMInt16(&imgData[4]));
							WriteLInt16(&imgData[2], ReadMInt16(&imgData[2]));
							WriteLInt16(&imgData[4], tmpByte);
							WriteLInt16(&imgData[6], ReadMInt16(&imgData[6]));
							imgData += 8;
						}
					}
					else
					{
						while (i-- > 0)
						{
							tmpByte = ReadLInt16(&imgData[0]);
							WriteLInt16(&imgData[0], ReadLInt16(&imgData[4]));
							WriteLInt16(&imgData[4], tmpByte);
							imgData += 8;
						}
					}
				}
			}
			if (predictor == 2)
			{
				imgData = img->GetDataArray();
				if (img->info.pf == Media::PF_PAL_W8)
				{
					i = img->info.dispSize.y;
					while (i-- > 0)
					{
						imgData += 1;
						j = img->info.dispSize.x - 1;
						while (j-- > 0)
						{
							imgData[0] = (UInt8)(imgData[0] + imgData[-1]);
							imgData += 1;
						}
					}
				}
				else if (img->info.pf == Media::PF_W8A8)
				{
					i = img->info.dispSize.y;
					while (i-- > 0)
					{
						imgData += 2;
						j = img->info.dispSize.x - 1;
						while (j-- > 0)
						{
							imgData[0] = (UInt8)(imgData[0] + imgData[-2]);
							imgData[1] = (UInt8)(imgData[1] + imgData[-1]);
							imgData += 2;
						}
					}
				}
				else if (img->info.pf == Media::PF_B8G8R8)
				{
					i = img->info.dispSize.y;
					while (i-- > 0)
					{
						imgData += 3;
						j = img->info.dispSize.x - 1;
						while (j-- > 0)
						{
							imgData[0] = (UInt8)(imgData[0] + imgData[-3]);
							imgData[1] = (UInt8)(imgData[1] + imgData[-2]);
							imgData[2] = (UInt8)(imgData[2] + imgData[-1]);
							imgData += 3;
						}
					}
				}
				else if (img->info.pf == Media::PF_B8G8R8A8)
				{
					i = img->info.dispSize.y;
					while (i-- > 0)
					{
						imgData += 4;
						j = img->info.dispSize.x - 1;
						while (j-- > 0)
						{
							imgData[0] = (UInt8)(imgData[0] + imgData[-4]);
							imgData[1] = (UInt8)(imgData[1] + imgData[-3]);
							imgData[2] = (UInt8)(imgData[2] + imgData[-2]);
							imgData[3] = (UInt8)(imgData[3] + imgData[-1]);
							imgData += 4;
						}
					}
				}
				else
				{
					predictor = 2;
				}
			}

			img->SetEXIFData(exif);
			Double dpi;
			if ((dpi = nnexif->GetHDPI()) != 0)
			{
				img->info.hdpi = dpi;
			}
			if ((dpi = nnexif->GetVDPI()) != 0)
			{
				img->info.vdpi = dpi;
			}
			imgList->AddImage(img, 1000);
			if (stripOfsts)
			{
				MemFree(stripOfsts);
			}
			if (stripLengs)
			{
				MemFree(stripLengs);
			}
			if (planarBuff.SetTo(nnplanarBuff))
			{
				MemFreeArr(nnplanarBuff);
			}
		}
	}

	if (imgList->GetCount() >= 1 && targetType != IO::ParserType::ImageList && Optional<Media::StaticImage>::ConvertFrom(imgList->GetImage2(0, 0)).SetTo(img))
	{
		Double minX;
		Double minY;
		Double maxX;
		Double maxY;
		UInt32 srid;
		if (img->exif.SetTo(nnexif) && nnexif->GetGeoBounds(img->info.dispSize, srid, minX, minY, maxX, maxY))
		{
			NN<Map::VectorLayer> lyr;
			NN<Math::Geometry::VectorImage> vimg;
			NN<Media::SharedImage> simg;
			
			NN<Math::CSys::CoordinateSystem> csys;
			if (srid == 0 || srid == 32767)
			{
				csys = Math::CSys::CoordinateSystemManager::CreateCsysByCoord(Math::Coord2DDbl((minX + maxX) * 0.5, (minY + maxY) * 0.5));
				srid = csys->GetSRID();
			}
			else
			{
				csys = Math::CSys::CoordinateSystemManager::SRCreateCSysOrDef(srid);
			}
			NEW_CLASSNN(lyr, Map::VectorLayer(Map::DRAW_LAYER_IMAGE, fd->GetFullName(), csys, nullptr));
			Data::ArrayListNN<Media::StaticImage> prevList;
			Media::ImagePreviewTool::CreatePreviews(imgList, prevList, 640);
			NEW_CLASSNN(simg, Media::SharedImage(imgList, prevList));
			NEW_CLASSNN(vimg, Math::Geometry::VectorImage(srid, simg, Math::Coord2DDbl(minX, minY), Math::Coord2DDbl(maxX, maxY), Math::Coord2DDbl(maxX - minX, maxY - minY), false, fd->GetFullName().Ptr(), 0, 0));
			lyr->AddVector2(vimg, (Optional<Text::String>*)0);
			simg.Delete();
			optTileMap.Delete();
			bo.Delete();
			return lyr;
		}

		UTF8Char fileNameBuff[1024];
		UnsafeArray<UTF8Char> sptr;
		NN<IO::PackageFile> nnpkgFile;
		NN<IO::StreamData> pkgFd;
		Bool valid = false;
		Double xPxSize = 0;
		Double rotY = 0;
		Double rotX = 0;
		Double yPxSize = 0;
		Double xCoord = 0;
		Double yCoord = 0;
		if (pkgFile.SetTo(nnpkgFile))
		{
			fd->GetShortName().OrEmpty().ConcatTo(fileNameBuff);
			sptr = IO::Path::ReplaceExt(UARR(fileNameBuff), UTF8STRC("tfw"));
			if (nnpkgFile->GetItemStmDataNew(CSTRZP(fileNameBuff, sptr)).SetTo(pkgFd))
			{
				Text::StringBuilderUTF8 sb;
				valid = true;
				{
					IO::StreamDataStream fs(pkgFd);
					IO::StreamReader reader(fs, 0);
					sb.ClearStr();
					if (!reader.ReadLine(sb, 1024) || !Text::StrToDouble(sb.ToString(), xPxSize))
					{
						valid = false;
					}
					sb.ClearStr();
					if (!reader.ReadLine(sb, 1024) || !Text::StrToDouble(sb.ToString(), rotY))
					{
						valid = false;
					}
					sb.ClearStr();
					if (!reader.ReadLine(sb, 1024) || !Text::StrToDouble(sb.ToString(), rotX))
					{
						valid = false;
					}
					sb.ClearStr();
					if (!reader.ReadLine(sb, 1024) || !Text::StrToDouble(sb.ToString(), yPxSize))
					{
						valid = false;
					}
					sb.ClearStr();
					if (!reader.ReadLine(sb, 1024) || !Text::StrToDouble(sb.ToString(), xCoord))
					{
						valid = false;
					}
					sb.ClearStr();
					if (!reader.ReadLine(sb, 1024) || !Text::StrToDouble(sb.ToString(), yCoord))
					{
						valid = false;
					}
				}
				pkgFd.Delete();
			}
		}
		if (!valid && fd->IsFullFile())
		{
			fd->GetFullFileName()->ConcatTo(fileNameBuff);
			sptr = IO::Path::ReplaceExt(UARR(fileNameBuff), UTF8STRC("tfw"));
			if (IO::Path::GetPathType(CSTRZP(fileNameBuff, sptr)) == IO::Path::PathType::File)
			{
				Text::StringBuilderUTF8 sb;
				valid = true;
				{
					IO::FileStream fs(CSTRZP(fileNameBuff, sptr), IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Sequential);
					IO::StreamReader reader(fs, 0);
					sb.ClearStr();
					if (!reader.ReadLine(sb, 1024) || !Text::StrToDouble(sb.ToString(), xPxSize))
					{
						valid = false;
					}
					sb.ClearStr();
					if (!reader.ReadLine(sb, 1024) || !Text::StrToDouble(sb.ToString(), rotY))
					{
						valid = false;
					}
					sb.ClearStr();
					if (!reader.ReadLine(sb, 1024) || !Text::StrToDouble(sb.ToString(), rotX))
					{
						valid = false;
					}
					sb.ClearStr();
					if (!reader.ReadLine(sb, 1024) || !Text::StrToDouble(sb.ToString(), yPxSize))
					{
						valid = false;
					}
					sb.ClearStr();
					if (!reader.ReadLine(sb, 1024) || !Text::StrToDouble(sb.ToString(), xCoord))
					{
						valid = false;
					}
					sb.ClearStr();
					if (!reader.ReadLine(sb, 1024) || !Text::StrToDouble(sb.ToString(), yCoord))
					{
						valid = false;
					}
				}
			}
		}
		if (valid && rotX == 0 && rotY == 0)
		{
			NN<Map::VectorLayer> lyr;
			NN<Math::Geometry::VectorImage> vimg;
			NN<Media::SharedImage> simg;
			NN<Math::CSys::CoordinateSystem> csys = Math::CSys::CoordinateSystemManager::CreateCsysByCoord(Math::Coord2DDbl(xCoord + xPxSize * UIntOS2Double(img->info.dispSize.x) * 0.5, yCoord + yPxSize * UIntOS2Double(img->info.dispSize.y) * 0.5));
			
			NEW_CLASSNN(lyr, Map::VectorLayer(Map::DRAW_LAYER_IMAGE, fd->GetFullName(), csys, nullptr));
			Data::ArrayListNN<Media::StaticImage> prevList;
			Media::ImagePreviewTool::CreatePreviews(imgList, prevList, 640);
			NEW_CLASSNN(simg, Media::SharedImage(imgList, prevList));
			NEW_CLASSNN(vimg, Math::Geometry::VectorImage(csys->GetSRID(), simg, Math::Coord2DDbl(xCoord - xPxSize * 0.5, yCoord + yPxSize * (UIntOS2Double(img->info.dispSize.y) - 0.5)), Math::Coord2DDbl(xCoord + xPxSize * (UIntOS2Double(img->info.dispSize.x) - 0.5), yCoord - yPxSize * 0.5), Math::Coord2DDbl(xPxSize * UIntOS2Double(img->info.dispSize.x), yPxSize * UIntOS2Double(img->info.dispSize.y)), false, fd->GetFullName().Ptr(), 0, 0));
			lyr->AddVector2(vimg, (Optional<Text::String>*)0);
			simg.Delete();
			
			optTileMap.Delete();
			bo.Delete();
			return lyr;
		}
	}
	optTileMap.Delete();
	bo.Delete();
	return imgList;
}

UInt32 Parser::FileParser::TIFFParser::GetUInt(NN<Media::EXIFData> exif, UInt32 id)
{
	NN<Media::EXIFData::EXIFItem> item;
	if (!exif->GetExifItem(id).SetTo(item))
		return 0;
	if (item->cnt != 1)
		return 0;
	UnsafeArray<UInt16> u16Val;
	if (item->type == Media::EXIFData::ET_UINT16 && exif->GetExifUInt16(id).SetTo(u16Val))
		return u16Val[0];
	UnsafeArray<UInt32> u32Val;
	if (item->type == Media::EXIFData::ET_UINT32 && exif->GetExifUInt32(id).SetTo(u32Val))
		return u32Val[0];
	return 0;
}

UInt32 Parser::FileParser::TIFFParser::GetUInt0(NN<Media::EXIFData> exif, UInt32 id)
{
	NN<Media::EXIFData::EXIFItem> item;
	if (!exif->GetExifItem(id).SetTo(item))
		return 0;
	UnsafeArray<UInt16> u16Val;
	if (item->type == Media::EXIFData::ET_UINT16 && exif->GetExifUInt16(id).SetTo(u16Val))
		return u16Val[0];
	UnsafeArray<UInt32> u32Val;
	if (item->type == Media::EXIFData::ET_UINT32 && exif->GetExifUInt32(id).SetTo(u32Val))
		return u32Val[0];
	return 0;
}

UInt32 Parser::FileParser::TIFFParser::GetUIntSum(NN<Media::EXIFData> exif, UInt32 id, OptOut<UIntOS> nChannels)
{
	NN<Media::EXIFData::EXIFItem> item;
	if (!exif->GetExifItem(id).SetTo(item))
		return 0;
	UInt32 sum = 0;
	UIntOS i = item->cnt;
	nChannels.Set(i);
	UnsafeArray<UInt16> u16Val;
	UnsafeArray<UInt32> u32Val;
	if (item->type == Media::EXIFData::ET_UINT16 && exif->GetExifUInt16(id).SetTo(u16Val))
	{
		while (i-- > 0)
		{
			sum += u16Val[i];
		}
		return sum;
	}
	if (item->type == Media::EXIFData::ET_UINT32 && exif->GetExifUInt32(id).SetTo(u32Val))
	{
		while (i-- > 0)
		{
			sum += u32Val[i];
		}
		return sum;
	}
	return 0;
}
