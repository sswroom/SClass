#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "Exporter/CIPExporter.h"
#include "IO/FileStream.h"
#include "IO/Path.h"
#include "Math/Math_C.h"
#include "Math/Geometry/Polygon.h"
#include "Math/Geometry/Polyline.h"
#include "Text/MyString.h"

Exporter::CIPExporter::CIPExporter()
{
}

Exporter::CIPExporter::~CIPExporter()
{
}

Int32 Exporter::CIPExporter::GetName()
{
	return *(Int32*)"CIPE";
}

IO::FileExporter::SupportType Exporter::CIPExporter::IsObjectSupported(NN<IO::ParsedObject> pobj)
{
	if (pobj->GetParserType() != IO::ParserType::MapLayer)
	{
		return IO::FileExporter::SupportType::NotSupported;
	}
	NN<Map::MapDrawLayer> layer = NN<Map::MapDrawLayer>::ConvertFrom(pobj);
	Map::DrawLayerType layerType = layer->GetLayerType();
	if (layerType == Map::DRAW_LAYER_POINT || layerType == Map::DRAW_LAYER_POINT3D)
	{
		return IO::FileExporter::SupportType::MultiFiles;
	}
	else if (layerType == Map::DRAW_LAYER_POLYLINE || layerType == Map::DRAW_LAYER_POLYLINE3D)
	{
		return IO::FileExporter::SupportType::MultiFiles;
	}
	else if (layer->GetLayerType() == Map::DRAW_LAYER_POLYGON)
	{
		return IO::FileExporter::SupportType::MultiFiles;
	}
	return IO::FileExporter::SupportType::NotSupported;
}

Bool Exporter::CIPExporter::GetOutputName(UIntOS index, UnsafeArray<UTF8Char> nameBuff, UnsafeArray<UTF8Char> fileNameBuff)
{
	if (index == 0)
	{
		Text::StrConcatC(nameBuff, UTF8STRC("CIP file"));
		Text::StrConcatC(fileNameBuff, UTF8STRC("*.cip"));
		return true;
	}
	return false;
}

Bool Exporter::CIPExporter::ExportFile(NN<IO::SeekableStream> stm, Text::CStringNN fileName, NN<IO::ParsedObject> pobj, Optional<ParamData> param)
{
	UInt8 buff[256];
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	NN<ParamData> para;
	if (!param.SetTo(para))
		return false;
	Exporter::CIPExporter::CIPParam *p = (Exporter::CIPExporter::CIPParam*)para.Ptr();
	if (pobj->GetParserType() != IO::ParserType::MapLayer)
	{
		return false;
	}
	NN<Map::MapDrawLayer> layer = NN<Map::MapDrawLayer>::ConvertFrom(pobj);
	Map::DrawLayerType layerType = layer->GetLayerType();
	Int32 iLayerType;
	if (layerType == Map::DRAW_LAYER_POINT || layerType == Map::DRAW_LAYER_POINT3D)
	{
		iLayerType = 1;
	}
	else if (layerType == Map::DRAW_LAYER_POLYLINE || layerType == Map::DRAW_LAYER_POLYLINE3D)
	{
		iLayerType = 3;
	}
	else if (layer->GetLayerType() == Map::DRAW_LAYER_POLYGON)
	{
		iLayerType = 5;
	}
	else
	{
		return false;
	}
	fileName.ConcatTo(sbuff);
	sptr = IO::Path::ReplaceExt(sbuff, UTF8STRC("cix"));
	IO::FileStream cix(CSTRZP(sbuff, sptr), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
	sptr = IO::Path::ReplaceExt(sbuff, UTF8STRC("ciu"));
	IO::FileStream cib(CSTRZP(sbuff, sptr), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
	sptr = IO::Path::ReplaceExt(sbuff, UTF8STRC("blk"));
	IO::FileStream blk(CSTRZP(sbuff, sptr), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);


	Data::ArrayListInt64 objIds;
	Data::ArrayListNN<CIPBlock> blks;
	Data::ArrayListNN<CIPStrRecord> strs;
	NN<CIPStrRecord> strRec;
	NN<CIPBlock> theBlk;
	NN<Map::GetObjectSess> sess;
	Optional<Map::NameArray> nameArr;
	UIntOS stmPos = 8;
	UIntOS i;
	UIntOS j;
	UIntOS k;
	UIntOS l;
	UIntOS recCnt;
	Int32 minX;
	Int32 maxX;
	Int32 minY;
	Int32 maxY;
	Int32 left;
	Int32 top;
	Int32 right;
	Int32 bottom;
	layer->GetAllObjectIds(objIds, nameArr);
	sess = layer->BeginGetObject();

	WriteLUInt32(&buff[0], (UInt32)objIds.GetCount());
	WriteLInt32(&buff[4], iLayerType);
	stm->Write(Data::ByteArrayR(buff, 8));
	cix.Write(Data::ByteArrayR(buff, 4));

	i = 0;
	recCnt = objIds.GetCount();
	while (i < recCnt)
	{
		NN<Math::Geometry::Vector2D> vec;
		if (layer->GetNewVectorById(sess, objIds.GetItem(i)).SetTo(vec))
		{
			WriteLUInt32(&buff[0], (UInt32)i);
			WriteLUInt32(&buff[4], (UInt32)stmPos);
			cix.Write(Data::ByteArrayR(buff, 8));

			if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::Point)
			{
				WriteLUInt32(&buff[4], 1);
				WriteLUInt32(&buff[8], 0);
				stm->Write(Data::ByteArrayR(buff, 12));
				stmPos += 12;

				Math::Coord2DDbl center = vec->GetCenter();
				WriteLUInt32(&buff[0], 1);
				WriteLInt32(&buff[4], Double2Int32(center.x * 200000.0));
				WriteLInt32(&buff[8], Double2Int32(center.y * 200000.0));
				stm->Write(Data::ByteArrayR(buff, 4));
				stm->Write(Data::ByteArrayR(&buff[4], 8));
				stmPos += 8 + 4;

				maxX = minX = ReadLInt32(&buff[4]);
				maxY = minY = ReadLInt32(&buff[8]);

				left = minX / p->scale;
				right = maxX / p->scale;
				top = minY / p->scale;
				bottom = maxY / p->scale;
			}
			else if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::Polyline)
			{
				NN<Math::Geometry::Polyline> pl = NN<Math::Geometry::Polyline>::ConvertFrom(vec);
				UIntOS nPtOfst = pl->GetCount();
				UnsafeArray<UInt32> ptOfstArr = MemAllocArr(UInt32, nPtOfst + 1);
				WriteLUInt32(&buff[4], (UInt32)nPtOfst);
				ptOfstArr[0] = 0;
				UIntOS i = 0;
				NN<Math::Geometry::LineString> ls;
				while (i < nPtOfst)
				{
					i++;
					if (pl->GetItem(i).SetTo(ls))
						ptOfstArr[i] = ptOfstArr[i - 1] + (UInt32)ls->GetPointCount();
					else
						ptOfstArr[i] = ptOfstArr[i - 1];
				}
				stm->Write(Data::ByteArrayR(buff, 8));
				stm->Write(Data::ByteArrayR(UnsafeArray<UInt8>::ConvertFrom(ptOfstArr), nPtOfst * 4));
				stmPos += 8 + nPtOfst * 4;

				UIntOS nPoint = ptOfstArr[nPtOfst];
				MemFreeArr(ptOfstArr);
				UnsafeArray<Int32> ptArr = MemAllocArr(Int32, nPoint << 1);
				UIntOS j = 0;
				UIntOS k;
				UIntOS l;
				NN<Math::Geometry::LineString> lineString;
				i = 0;
				while (i < nPtOfst)
				{
					if (pl->GetItem(i).SetTo(lineString))
					{
						k = 0;
						UnsafeArray<Math::Coord2DDbl> pointArr = lineString->GetPointList(l);
						while (k < l)
						{
							ptArr[j] = Double2Int32(pointArr[k].x * 200000.0);
							ptArr[j + 1] = Double2Int32(pointArr[k].y * 200000.0);
							j += 2;
							k++;
						}
					}
					i++;
				}
				stm->Write(Data::ByteArrayR((UInt8*)&nPoint, 4));
				stm->Write(Data::ByteArrayR(UnsafeArray<UInt8>::ConvertFrom(ptArr), 8 * nPoint));
				stmPos += 8 * nPoint + 4;

				maxX = minX = ptArr[0];
				maxY = minY = ptArr[1];
				j = nPoint;
				while (j-- > 0)
				{
					if (minX > ptArr[j << 1])
						minX = ptArr[j << 1];
					if (maxX < ptArr[j << 1])
						maxX = ptArr[j << 1];
					if (minY > ptArr[(j << 1) + 1])
						minY = ptArr[(j << 1) + 1];
					if (maxY < ptArr[(j << 1) + 1])
						maxY = ptArr[(j << 1) + 1];
				}

				left = minX / p->scale;
				right = maxX / p->scale;
				top = minY / p->scale;
				bottom = maxY / p->scale;
				MemFreeArr(ptArr);
			}
			else if (vec->GetVectorType() == Math::Geometry::Vector2D::VectorType::Polygon)
			{
				NN<Math::Geometry::Polygon> pg = NN<Math::Geometry::Polygon>::ConvertFrom(vec);
				UIntOS nPtOfst = pg->GetCount();
				UnsafeArray<UInt32> ptOfstArr = MemAllocArr(UInt32, nPtOfst);
				Data::ArrayListA<Math::Coord2DDbl> pointArr;
				NN<Math::Geometry::LinearRing> lr;
				j = 0;
				while (j < nPtOfst)
				{
					ptOfstArr[j] = (UInt32)pointArr.GetCount();
					if (pg->GetItem(j).SetTo(lr))
						lr->GetCoordinates(pointArr);
					j++;
				}
				WriteLUInt32(&buff[4], (UInt32)nPtOfst);
				stm->Write(Data::ByteArrayR(buff, 8));
				stm->Write(Data::ByteArrayR(UnsafeArray<UInt8>::ConvertFrom(ptOfstArr), nPtOfst * 4));
				stmPos += 8 + nPtOfst * 4;

				UnsafeArray<Int32> ptArr = MemAllocArr(Int32, pointArr.GetCount() << 1);
				j = pointArr.GetCount();
				while (j-- > 0)
				{
					Math::Coord2DDbl pt = pointArr.GetItem(j);
					ptArr[j << 1] = Double2Int32(pt.x * 200000.0);
					ptArr[(j << 1) + 1] = Double2Int32(pt.y * 200000.0);
				}
				UInt32 nPoint = (UInt32)pointArr.GetCount();
				stm->Write(Data::ByteArrayR((UInt8*)&nPoint, 4));
				stm->Write(Data::ByteArrayR(UnsafeArray<UInt8>::ConvertFrom(ptArr), 8 * nPoint));
				stmPos += 8 * nPoint + 4;

				maxX = minX = ptArr[0];
				maxY = minY = ptArr[1];
				j = nPoint;
				while (j-- > 0)
				{
					if (minX > ptArr[j << 1])
						minX = ptArr[j << 1];
					if (maxX < ptArr[j << 1])
						maxX = ptArr[j << 1];
					if (minY > ptArr[(j << 1) + 1])
						minY = ptArr[(j << 1) + 1];
					if (maxY < ptArr[(j << 1) + 1])
						maxY = ptArr[(j << 1) + 1];
				}

				left = minX / p->scale;
				right = maxX / p->scale;
				top = minY / p->scale;
				bottom = maxY / p->scale;
				MemFreeArr(ptArr);
			}
			else
			{
				printf("CIPExporter: Unsupported vector type\r\n");
				left = 0;
				right = 0;
				top = 0;
				bottom = 0;
			}

			{
				IntOS j;
				IntOS k;
				IntOS l;
				IntOS m;
				IntOS n;
				Text::StringBuilderUTF8 sb;
				j = top;
				while (j <= bottom)
				{
					k = left;
					while (k <= right)
					{
						l = 0;
						m = (IntOS)blks.GetCount() - 1;
						while (l <= m)
						{
							n = (l + m) >> 1;
							theBlk = blks.GetItemNoCheck((UIntOS)n);
							if (theBlk->blockX > k)
							{
								l = n + 1;
							}
							else if (theBlk->blockX < k)
							{
								m = n - 1;
							}
							else if (theBlk->blockY > j)
							{
								l = n + 1;
							}
							else if (theBlk->blockY < j)
							{
								m = n - 1;
							}
							else
							{
								strRec = MemAllocNN(CIPStrRecord);
								strRec->recId = (Int32)i;
								sb.ClearStr();
								if (layer->GetString(sb, nameArr, objIds.GetItem(i), p->dispCol))
								{
									strRec->str = Text::StrCopyNewC(sb.v, sb.leng);
								}
								else
								{
									strRec->str = nullptr;
								}
								theBlk->records.Add(strRec);
								strs.Add(strRec);
								l = -1;

								break;
							}
						}
						if (l >= 0)
						{
							NEW_CLASSNN(theBlk, CIPBlock());
							theBlk->blockX = (Int32)k;
							theBlk->blockY = (Int32)j;

							strRec = MemAllocNN(CIPStrRecord);
							strRec->recId = (Int32)i;
							sb.ClearStr();
							if (layer->GetString(sb, nameArr, objIds.GetItem(i), p->dispCol))
							{
								strRec->str = Text::StrCopyNewC(sb.v, sb.leng);
							}
							else
							{
								strRec->str = nullptr;
							}
							theBlk->records.Add(strRec);
							strs.Add(strRec);

							blks.Insert((UIntOS)l, theBlk);
						}

						k++;
					}
					j++;
				}
			}
			vec.Delete();
		}
		i++;
	}

	*(Int32*)&buff[0] = (Int32)blks.GetCount();
	*(Int32*)&buff[4] = p->scale;
	blk.Write(Data::ByteArrayR(buff, 8));
	cib.Write(Data::ByteArrayR(buff, 8));
	stmPos = 8;

	i = 0;
	j = blks.GetCount();
	while (i < j)
	{
		theBlk = blks.GetItemNoCheck(i);
        *(Int32*)&buff[0] = (Int32)theBlk->records.GetCount();
        *(Int32*)&buff[4] = theBlk->blockX;
		*(Int32*)&buff[8] = theBlk->blockY;
		blk.Write(Data::ByteArrayR(buff, 12));
		k = 0;
		while (k < theBlk->records.GetCount())
		{
			blk.Write(Data::ByteArrayR((UInt8*)&theBlk->records.GetItemNoCheck(k)->recId, 4));
			k += 1;
		}
		cib.Write(Data::ByteArrayR(buff, 16));
		stmPos += 16;
		i += 1;
	}

	UnsafeArray<const UTF8Char> str;
	i = 0;
	j = blks.GetCount();
	while (i < j)
	{
		theBlk = blks.GetItemNoCheck(i);
		cib.SeekFromBeginning(8 + i * 16);

		*(Int32*)&buff[0] = theBlk->blockX;
		*(Int32*)&buff[4] = theBlk->blockY;
		*(Int32*)&buff[8] = (Int32)theBlk->records.GetCount();
		*(Int32*)&buff[12] = (Int32)stmPos;
		cib.Write(Data::ByteArrayR(buff, 16));

		cib.SeekFromBeginning(stmPos);
		k = 0;
		while (k < theBlk->records.GetCount())
		{
			*(Int32*)&buff[0] = theBlk->records.GetItemNoCheck(k)->recId;
			strRec = theBlk->records.GetItemNoCheck(k);
			if (!strRec->str.SetTo(str))
			{
				buff[4] = 0;
				cib.Write(Data::ByteArrayR(buff, 5));
			}
			else
			{
				l = Text::StrCharCnt(str);
				if (l > 127)
				{
					l = 127;
				}
				buff[4] = (UInt8)(l << 1);
				cib.Write(Data::ByteArrayR(buff, 5));
				cib.Write(Data::ByteArrayR(str, l << 1));
			}

			stmPos += (UIntOS)buff[4] + 5;
			k += 1;
		}
		i += 1;
	}

	layer->EndGetObject(sess);
	layer->ReleaseNameArr(nameArr);
	blks.DeleteAll();
	i = strs.GetCount();
	while (i-- > 0)
	{
		strRec = strs.GetItemNoCheck(i);
		if (strRec->str.SetTo(str))
		{
			Text::StrDelNew(str);
		}
		MemFreeNN(strRec);
	}
	return true;
}

UIntOS Exporter::CIPExporter::GetParamCnt()
{
	return 2;
}

Optional<IO::FileExporter::ParamData> Exporter::CIPExporter::CreateParam(NN<IO::ParsedObject> pobj)
{
	if (this->IsObjectSupported(pobj) == IO::FileExporter::SupportType::MultiFiles)
	{
		NN<Exporter::CIPExporter::CIPParam> param;
		param = MemAllocNN(Exporter::CIPExporter::CIPParam);
		param->layer = NN<Map::MapDrawLayer>::ConvertFrom(pobj);
		param->dispCol = 0;

		if (param->layer->GetLayerType() == Map::DRAW_LAYER_POINT || param->layer->GetLayerType() == Map::DRAW_LAYER_POINT3D)
		{
			param->scale = 5000;
		}
		else
		{
			param->scale = param->layer->CalBlockSize();
		}
		return NN<ParamData>::ConvertFrom(param);
	}
	return nullptr;
}

void Exporter::CIPExporter::DeleteParam(Optional<ParamData> param)
{
	NN<ParamData> para;
	if (param.SetTo(para))
	{
		MemFree(para.Ptr());
	}
}

Bool Exporter::CIPExporter::GetParamInfo(UIntOS index, NN<IO::FileExporter::ParamInfo> info)
{
	if (index == 0)
	{
		info->name = CSTR("Scale");
		info->paramType = IO::FileExporter::ParamType::INT32;
		info->allowNull = false;
		return true;
	}
	else if (index == 1)
	{
		info->name = CSTR("Display Column");
		info->paramType = IO::FileExporter::ParamType::SELECTION;
		info->allowNull = false;
		return true;
	}
	return false;
}

Bool Exporter::CIPExporter::SetParamStr(Optional<ParamData> param, UIntOS index, UnsafeArrayOpt<const UTF8Char> val)
{
	return false;
}

Bool Exporter::CIPExporter::SetParamInt32(Optional<ParamData> param, UIntOS index, Int32 val)
{
	NN<ParamData> para;
	if (index == 0 && param.SetTo(para))
	{
		if (val >= 5000 && val <= 5000000)
		{
			Exporter::CIPExporter::CIPParam *p = (Exporter::CIPExporter::CIPParam*)para.Ptr();
			p->scale = val;
			return true;
		}
		else
		{
			return false;
		}
	}
	return false;
}

Bool Exporter::CIPExporter::SetParamSel(Optional<ParamData> param, UIntOS index, UIntOS selCol)
{
	NN<ParamData> para;
	if (index == 1 && param.SetTo(para))
	{
		Exporter::CIPExporter::CIPParam *p = (Exporter::CIPExporter::CIPParam*)para.Ptr();
		p->dispCol = (UInt32)selCol;
		return true;
	}
	return false;
}

UnsafeArrayOpt<UTF8Char> Exporter::CIPExporter::GetParamStr(Optional<ParamData> param, UIntOS index, UnsafeArray<UTF8Char> buff)
{
	return nullptr;
}

Int32 Exporter::CIPExporter::GetParamInt32(Optional<ParamData> param, UIntOS index)
{
	NN<ParamData> para;
	if (index == 0 && param.SetTo(para))
	{
		Exporter::CIPExporter::CIPParam *p = (Exporter::CIPExporter::CIPParam*)para.Ptr();
		return p->scale;
	}
	return 0;
}

Int32 Exporter::CIPExporter::GetParamSel(Optional<ParamData> param, UIntOS index)
{
	NN<ParamData> para;
	if (index == 1 && param.SetTo(para))
	{
		Exporter::CIPExporter::CIPParam *p = (Exporter::CIPExporter::CIPParam*)para.Ptr();
		return (Int32)p->dispCol;
	}
	return 0;
}

UnsafeArrayOpt<UTF8Char> Exporter::CIPExporter::GetParamSelItems(Optional<ParamData> param, UIntOS index, UIntOS itemIndex, UnsafeArray<UTF8Char> buff)
{
	NN<ParamData> para;
	if (index == 1 && param.SetTo(para))
	{
		Exporter::CIPExporter::CIPParam *p = (Exporter::CIPExporter::CIPParam*)para.Ptr();
		if (itemIndex >= 0 && (UIntOS)itemIndex < p->layer->GetColumnCnt())
		{
			return p->layer->GetColumnName(buff, itemIndex);
		}
	}
	return nullptr;
}
