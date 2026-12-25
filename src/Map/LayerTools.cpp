#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/MyString.h"
#include "Data/ArrayListICaseStrUTF8.h"
#include "Data/ArrayListInt32.h"
#include "DB/ColDef.h"
#include "Map/LayerTools.h"

Optional<Map::VectorLayer> Map::LayerTools::CombineLayers(NN<Data::ArrayListNN<Map::MapDrawLayer>> layers, Optional<Text::String> lyrName)
{
	UIntOS layerCnt = layers->GetCount();
	UIntOS i;
	UIntOS j;
	UIntOS k;
	UIntOS l;
	IntOS si;
	NN<Map::MapDrawLayer> lyr;
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	NN<Text::String> sourceName;

	if (layerCnt <= 0 || !layers->GetItem(0).SetTo(lyr))
		return nullptr;

	Map::DrawLayerType lyrType = lyr->GetLayerType();
	sourceName = lyr->GetSourceNameObj();
	NN<Math::CSys::CoordinateSystem> csys = lyr->GetCoordinateSystem();
	i = layerCnt;
	while (i-- > 0)
	{
		if (!layers->GetItem(i).SetTo(lyr) || lyr->GetLayerType() != lyrType)
			return nullptr;
	}

	Data::ArrayListStrUTF8 names;
	Data::ArrayListICaseStrUTF8 nameIndex;
	Data::ArrayListNative<DB::DBUtil::ColType> colTypeArr;
	Data::ArrayListNative<UIntOS> nameSizes;
	Data::ArrayListNative<UIntOS> nameDPs;
	DB::ColDef colDef(CSTR(""));
	NN<DB::DBReader> r;

	i = 0;
	while (i < layerCnt)
	{
		if (layers->GetItem(i).SetTo(lyr) && lyr->QueryTableData(nullptr, CSTR(""), nullptr, 0, 0, nullptr, nullptr).SetTo(r))
		{
			k = r->ColCount();
			j = 0;
			while (j < k)
			{
				if (!lyr->GetColumnName(sbuff, j).SetTo(sptr))
				{
					sbuff[0] = 0;
					sptr = sbuff;
				}
				r->GetColDef(j, colDef);
				si = nameIndex.SortedIndexOf(sbuff);
				if (si >= 0)
				{
					if (nameSizes.GetItem(i) < colDef.GetColSize())
					{
						nameSizes.SetItem(i, colDef.GetColSize());
					}
				}
				else
				{
					UnsafeArray<const UTF8Char> name = Text::StrCopyNew(sbuff);
					nameIndex.Insert((UIntOS)~si, name);
					nameSizes.Insert((UIntOS)~si, colDef.GetColSize());
					nameDPs.Insert((UIntOS)~si, colDef.GetColDP());
					colTypeArr.Insert((UIntOS)~si, colDef.GetColType());
					names.Add(name);
				}
				j++;
			}

			lyr->CloseReader(r);
		}
		i++;
	}

	NN<Map::VectorLayer> newLyr;
	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> namesArr;
	UnsafeArray<UIntOS> ofsts;
	UnsafeArray<DB::DBUtil::ColType> colTypes;
	UnsafeArray<UIntOS> colSizes;
	UnsafeArray<UIntOS> colDPs;
	UIntOS nameCol = lyr->GetNameCol();
	i = names.GetCount();
	namesArr = MemAllocArr(UnsafeArrayOpt<const UTF8Char>, i);
	ofsts = MemAllocArr(UIntOS, i);
	colTypes = MemAllocArr(DB::DBUtil::ColType, i);
	colSizes = MemAllocArr(UIntOS, i);
	colDPs = MemAllocArr(UIntOS, i);
	while (i-- > 0)
	{
		namesArr[i] = names.GetItem(i);
		si = nameIndex.SortedIndexOf(namesArr[i]);
		colTypes[i] = colTypeArr.GetItem((UIntOS)si);
		colSizes[i] = nameSizes.GetItem((UIntOS)si);
		colDPs[i] = nameDPs.GetItem((UIntOS)si);
	}
	NEW_CLASSNN(newLyr, Map::VectorLayer(lyrType, sourceName, names.GetCount(), namesArr, csys->Clone(), colTypes, colSizes, colDPs, nameCol, lyrName));
	MemFreeArr(colTypes);
	MemFreeArr(colSizes);

	Data::ArrayListInt64 objIds;
	Data::ArrayIterator<NN<Map::MapDrawLayer>> it = layers->Iterator();
	while (it.HasNext())
	{
		lyr = it.Next();

		k = lyr->GetColumnCnt();
		j = 0;
		while (j < k)
		{
			lyr->GetColumnName(sbuff, j);
			l = names.GetCount();
			while (l-- > 0)
			{
				if (Text::StrCompareICase(names.GetItem(l).Or(U8STR("")), sbuff) == 0)
				{
					colDPs[j] = l;
					break;
				}
			}
			j++;
		}

		l = names.GetCount();
		while (l-- > 0)
		{
			namesArr[l] = nullptr;
			ofsts[l] = INVALID_INDEX;
		}

		Optional<Map::NameArray> lyrNameArr;
		NN<Map::GetObjectSess> sess;
		Int64 id;
		Text::StringBuilderUTF8 sb;

		objIds.Clear();
		sess = lyr->BeginGetObject();
		lyr->GetAllObjectIds(objIds, lyrNameArr);
		l = objIds.GetCount();
		while (l-- > 0)
		{
			id = objIds.GetItem(l);
			sb.ClearStr();
			j = 0;
			while (j < k)
			{
				ofsts[colDPs[j]] = sb.leng;
				if (lyr->GetString(sb, lyrNameArr, id, j))
				{
					sb.AppendUTF8Char(0);
				}
				else
				{
					ofsts[colDPs[j]] = INVALID_INDEX;
				}

				j++;
			}
			NN<Math::Geometry::Vector2D> vec;
			if (lyr->GetNewVectorById(sess, id).SetTo(vec))
			{
				j = names.GetCount();
				while (j-- > 0)
				{
					if (ofsts[j] == INVALID_INDEX)
						namesArr[j] = nullptr;
					else
						namesArr[j] = &sb.v[ofsts[j]];
				}
				newLyr->AddVector2(vec, namesArr);
			}
		}
		lyr->EndGetObject(sess);
	}
	MemFreeArr(colDPs);
	MemFreeArr(ofsts);
	MemFreeArr(namesArr);

	names.DeleteAll();
	return newLyr;
}
