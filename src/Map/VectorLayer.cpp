#include "Stdafx.h"
#include "MyMemory.h"
#include "DB/ColDef.h"
#include "Map/VectorLayer.h"
#include "Math/Math_C.h"
#include "Math/CSys/CoordinateSystemConverter.h"
#include "Math/Geometry/Point.h"
#include "Math/Geometry/Polyline.h"
#include "Text/MyString.h"

UnsafeArray<UnsafeArrayOpt<const UTF8Char>> Map::VectorLayer::CopyStrs(UnsafeArray<UnsafeArrayOpt<const UTF8Char>> strs)
{
	UnsafeArray<UIntOS> thisStrLen;
	if (!this->thisStrLen.SetTo(thisStrLen))
	{
		this->thisStrLen = thisStrLen = MemAllocArr(UIntOS, this->strCnt);
	}
	UIntOS i = this->strCnt;
	UIntOS j = 0;
	UIntOS k;
	UnsafeArray<const UTF8Char> nns;
	while (i-- > 0)
	{
		if (strs[i].SetTo(nns))
		{
			thisStrLen[i] = k = Text::StrCharCnt(nns);
			j += k + 1;
			if (this->maxStrLen[i] < k)
			{
				this->maxStrLen[i] = k;
			}
		}
	}
	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> newStrs = MemAllocArr(UnsafeArrayOpt<const UTF8Char>, this->strCnt);
	if (j > 0)
	{
		UnsafeArray<UTF8Char> sptr = MemAllocArr(UTF8Char, j);
		i = this->strCnt;
		k = 0;
		while (k < i)
		{
			if (strs[k].SetTo(nns))
			{
				newStrs[k] = UnsafeArray<const UTF8Char>(sptr);
				sptr = Text::StrConcatC(sptr, nns, thisStrLen[k]) + 1;
			}
			else
			{
				newStrs[k] = nullptr;
			}
			k++;
		}
	}
	else
	{
		i = 0;
		k = this->strCnt;
		while (i < k)
		{
			newStrs[i] = nullptr;
			i++;
		}
	}
	return newStrs;
}

UnsafeArray<UnsafeArrayOpt<const UTF8Char>> Map::VectorLayer::CopyStrs(Optional<Text::String> *strs)
{
	UIntOS i = this->strCnt;
	UIntOS j = 0;
	UIntOS k;
	NN<Text::String> s;
	while (i-- > 0)
	{
		if (strs[i].SetTo(s))
		{
			k = s->leng;
			j += k + 1;
			if (this->maxStrLen[i] < k)
			{
				this->maxStrLen[i] = k;
			}
		}
	}
	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> newStrs = MemAllocArr(UnsafeArrayOpt<const UTF8Char>, this->strCnt);
	if (j > 0)
	{
		UnsafeArray<UTF8Char> sptr = MemAllocArr(UTF8Char, j);
		i = this->strCnt;
		k = 0;
		while (k < i)
		{
			if (strs[k].SetTo(s))
			{
				newStrs[k] = UnsafeArray<const UTF8Char>(sptr);
				sptr = s->ConcatTo(sptr) + 1;
			}
			else
			{
				newStrs[k] = nullptr;
			}
			k++;
		}
	}
	else
	{
		i = 0;
		k = this->strCnt;
		while (i < k)
		{
			newStrs[i] = nullptr;
			i++;
		}
	}
	return newStrs;
}

UnsafeArray<UnsafeArrayOpt<const UTF8Char>> Map::VectorLayer::CopyStrs(Text::PString *strs)
{
	UIntOS i = this->strCnt;
	UIntOS j = 0;
	UIntOS k;
	while (i-- > 0)
	{
		if (strs[i].v.Ptr())
		{
			k = strs[i].leng;
			j += k + 1;
			if (this->maxStrLen[i] < k)
			{
				this->maxStrLen[i] = k;
			}
		}
	}
	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> newStrs = MemAllocArr(UnsafeArrayOpt<const UTF8Char>, this->strCnt);
	if (j > 0)
	{
		UnsafeArray<UTF8Char> sptr = MemAllocArr(UTF8Char, j);
		i = this->strCnt;
		k = 0;
		while (k < i)
		{
			if (strs[k].v.Ptr())
			{
				newStrs[k] = UnsafeArray<const UTF8Char>(sptr);
				sptr = strs[k].ConcatTo(sptr) + 1;
			}
			else
			{
				newStrs[k] = nullptr;
			}
			k++;
		}
	}
	else
	{
		i = 0;
		k = this->strCnt;
		while (i < k)
		{
			newStrs[i] = nullptr;
			i++;
		}
	}
	return newStrs;
}

UnsafeArray<UnsafeArrayOpt<const UTF8Char>> Map::VectorLayer::CopyStrs(NN<Data::ArrayListStringNN> strs)
{
	UIntOS i = this->strCnt;
	UIntOS j = 0;
	UIntOS k;
	NN<Text::String> s;
	while (i-- > 0)
	{
		if (strs->GetItem(i).SetTo(s))
		{
			k = s->leng;
			j += k + 1;
			if (this->maxStrLen[i] < k)
			{
				this->maxStrLen[i] = k;
			}
		}
	}
	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> newStrs = MemAllocArr(UnsafeArrayOpt<const UTF8Char>, this->strCnt);
	if (j > 0)
	{
		UnsafeArray<UTF8Char> sptr = MemAllocArr(UTF8Char, j);
		i = this->strCnt;
		k = 0;
		while (k < i)
		{
			
			if (strs->GetItem(k).SetTo(s))
			{
				newStrs[k] = UnsafeArray<const UTF8Char>(sptr);
				sptr = s->ConcatTo(sptr) + 1;
			}
			else
			{
				newStrs[k] = nullptr;
			}
			k++;
		}
	}
	else
	{
		i = 0;
		k = this->strCnt;
		while (i < k)
		{
			newStrs[i] = nullptr;
			i++;
		}
	}
	return newStrs;
}

void Map::VectorLayer::UpdateMapRate()
{
	if (this->max.x > 200000000 || this->min.x < -200000000 || this->max.y > 200000000 || this->min.y < -200000000)
	{
		this->mapRate = 1.0;
	}
	else if (this->max.x > 20000000 || this->min.x < -20000000 || this->max.y > 20000000 || this->min.y < -20000000)
	{
		this->mapRate = 10.0;
	}
	else if (this->max.x > 2000000 || this->min.x < -2000000 || this->max.y > 2000000 || this->min.y < -2000000)
	{
		this->mapRate = 100.0;
	}
	else if (this->max.x > 200000 || this->min.x < -200000 || this->max.y > 200000 || this->min.y < -200000)
	{
		this->mapRate = 1000.0;
	}
	else if (this->max.x > 20000 || this->min.x < -20000 || this->max.y > 20000 || this->min.y < -20000)
	{
		this->mapRate = 10000.0;
	}
	else if (this->max.x > 2000 || this->min.x < -2000 || this->max.y > 2000 || this->min.y < -2000)
	{
		this->mapRate = 100000.0;
	}
	else if (this->max.x > 200 || this->min.x < -200 || this->max.y > 200 || this->min.y < -200)
	{
		this->mapRate = 1000000.0;
	}
	else
	{
		this->mapRate = 10000000.0;
	}
}

Map::VectorLayer::VectorLayer(Map::DrawLayerType layerType, NN<Text::String> sourceName, NN<Math::CSys::CoordinateSystem> csys, Optional<Text::String> layerName) : Map::MapDrawLayer(sourceName, 0, layerName, csys)
{
	this->layerType = layerType;
	this->strCnt = 0;
	this->min = Math::Coord2DDbl(0, 0);
	this->max = Math::Coord2DDbl(0, 0);
	this->maxStrLen = MemAllocArr(UIntOS, 0);
	this->thisStrLen = nullptr;
	this->colNames = MemAllocArr(NN<Text::String>, 0);
	this->cols = nullptr;
	this->tableName = nullptr;
	this->mapRate = 10000000.0;
	this->mixedData = MixedData::AllData;
}

Map::VectorLayer::VectorLayer(Map::DrawLayerType layerType, Text::CStringNZ sourceName, NN<Math::CSys::CoordinateSystem> csys, Text::CString layerName) : Map::MapDrawLayer(sourceName, 0, layerName, csys)
{
	this->layerType = layerType;
	this->strCnt = 0;
	this->min = Math::Coord2DDbl(0, 0);
	this->max = Math::Coord2DDbl(0, 0);
	this->maxStrLen = MemAllocArr(UIntOS, 0);
	this->thisStrLen = nullptr;
	this->colNames = MemAllocArr(NN<Text::String>, 0);
	this->cols = nullptr;
	this->tableName = nullptr;
	this->mapRate = 10000000.0;
	this->mixedData = MixedData::AllData;
}

Map::VectorLayer::VectorLayer(Map::DrawLayerType layerType, NN<Text::String> sourceName, UIntOS strCnt, UnsafeArray<UnsafeArrayOpt<const UTF8Char>> colNames, NN<Math::CSys::CoordinateSystem> csys, UIntOS nameCol, Optional<Text::String> layerName) : Map::MapDrawLayer(sourceName, nameCol, layerName, csys)
{
	UIntOS i;
	this->layerType = layerType;
	this->strCnt = strCnt;
	this->min = Math::Coord2DDbl(0, 0);
	this->max = Math::Coord2DDbl(0, 0);
	this->maxStrLen = MemAllocArr(UIntOS, strCnt);
	this->thisStrLen = nullptr;
	this->colNames = MemAllocArr(NN<Text::String>, strCnt);
	this->cols = nullptr;
	this->tableName = nullptr;
	this->mapRate = 10000000.0;
	this->mixedData = MixedData::AllData;
	i = strCnt;
	while (i-- > 0)
	{
		maxStrLen[i] = 0;
		this->colNames[i] = Text::String::NewNotNullSlow(colNames[i].Or(U8STR("")));
	}
}

Map::VectorLayer::VectorLayer(Map::DrawLayerType layerType, Text::CStringNZ sourceName, UIntOS strCnt, UnsafeArray<UnsafeArrayOpt<const UTF8Char>> colNames, NN<Math::CSys::CoordinateSystem> csys, UIntOS nameCol, Text::CString layerName) : Map::MapDrawLayer(sourceName, nameCol, layerName, csys)
{
	UIntOS i;
	this->layerType = layerType;
	this->strCnt = strCnt;
	this->min = Math::Coord2DDbl(0, 0);
	this->max = Math::Coord2DDbl(0, 0);
	this->maxStrLen = MemAllocArr(UIntOS, strCnt);
	this->thisStrLen = nullptr;
	this->colNames = MemAllocArr(NN<Text::String>, strCnt);
	this->cols = nullptr;
	this->tableName = nullptr;
	this->mapRate = 10000000.0;
	this->mixedData = MixedData::AllData;
	i = strCnt;
	while (i-- > 0)
	{
		maxStrLen[i] = 0;
		this->colNames[i] = Text::String::NewNotNullSlow(colNames[i].Or(U8STR("")));
	}
}

Map::VectorLayer::VectorLayer(Map::DrawLayerType layerType, NN<Text::String> sourceName, UIntOS strCnt, UnsafeArray<UnsafeArrayOpt<const UTF8Char>> colNames, NN<Math::CSys::CoordinateSystem> csys, UnsafeArray<DB::DBUtil::ColType> colTypes, UnsafeArray<UIntOS> colSize, UnsafeArray<UIntOS> colDP, UIntOS nameCol, Optional<Text::String> layerName) : Map::MapDrawLayer(sourceName, nameCol, layerName, csys)
{
	UIntOS i;
	UnsafeArray<ColInfo> cols;
	this->layerType = layerType;
	this->strCnt = strCnt;
	this->min = Math::Coord2DDbl(0, 0);
	this->max = Math::Coord2DDbl(0, 0);
	this->maxStrLen = MemAllocArr(UIntOS, strCnt);
	this->thisStrLen = nullptr;
	this->colNames = MemAllocArr(NN<Text::String>, strCnt);
	this->cols = cols = MemAllocArr(Map::VectorLayer::ColInfo, strCnt);
	this->tableName = nullptr;
	this->mapRate = 10000000.0;
	this->mixedData = MixedData::AllData;
	i = strCnt;
	while (i-- > 0)
	{
		maxStrLen[i] = 0;
		this->colNames[i] = Text::String::NewNotNullSlow(colNames[i].Or(U8STR("")));
		cols[i].colType = colTypes[i];
		cols[i].colSize = colSize[i];
		cols[i].colDP = colDP[i];
	}
}

Map::VectorLayer::VectorLayer(Map::DrawLayerType layerType, Text::CStringNZ sourceName, UIntOS strCnt, UnsafeArray<UnsafeArrayOpt<const UTF8Char>> colNames, NN<Math::CSys::CoordinateSystem> csys, UnsafeArray<DB::DBUtil::ColType> colTypes, UnsafeArray<UIntOS> colSize, UnsafeArray<UIntOS> colDP, UIntOS nameCol, Text::CString layerName) : Map::MapDrawLayer(sourceName, nameCol, layerName, csys)
{
	UIntOS i;
	UnsafeArray<ColInfo> cols;
	this->layerType = layerType;
	this->strCnt = strCnt;
	this->min = Math::Coord2DDbl(0, 0);
	this->max = Math::Coord2DDbl(0, 0);
	this->maxStrLen = MemAllocArr(UIntOS, strCnt);
	this->thisStrLen = nullptr;
	this->colNames = MemAllocArr(NN<Text::String>, strCnt);
	this->cols = cols = MemAllocArr(Map::VectorLayer::ColInfo, strCnt);
	this->tableName = nullptr;
	this->mapRate = 10000000.0;
	this->mixedData = MixedData::AllData;
	i = strCnt;
	while (i-- > 0)
	{
		maxStrLen[i] = 0;
		this->colNames[i] = Text::String::NewNotNullSlow(colNames[i].Or(U8STR("")));
		cols[i].colType = colTypes[i];
		cols[i].colSize = colSize[i];
		cols[i].colDP = colDP[i];
	}
}

Map::VectorLayer::VectorLayer(Map::DrawLayerType layerType, Text::CStringNZ sourceName, NN<Data::ArrayListStringNN> colNames, NN<Math::CSys::CoordinateSystem> csys, NN<Data::ArrayListT<ColInfo>> colInfos, UIntOS nameCol, Text::CString layerName) : Map::MapDrawLayer(sourceName, nameCol, layerName, csys)
{
	UIntOS i;
	UnsafeArray<ColInfo> cols;
	this->layerType = layerType;
	this->strCnt = colNames->GetCount();
	this->min = Math::Coord2DDbl(0, 0);
	this->max = Math::Coord2DDbl(0, 0);
	this->maxStrLen = MemAllocArr(UIntOS, this->strCnt);
	this->thisStrLen = nullptr;
	this->colNames = MemAllocArr(NN<Text::String>, this->strCnt);
	this->cols = cols = MemAllocArr(Map::VectorLayer::ColInfo, this->strCnt);
	this->tableName = nullptr;
	this->mapRate = 10000000.0;
	this->mixedData = MixedData::AllData;
	i = this->strCnt;
	while (i-- > 0)
	{
		maxStrLen[i] = 0;
		this->colNames[i] = colNames->GetItemNoCheck(i)->Clone();
		if (i < colInfos->GetCount())
		{
			cols[i] = colInfos->GetItem(i);
		}
		else
		{
			cols[i].colType = DB::DBUtil::CT_VarUTF8Char;
			cols[i].colSize = 256;
			cols[i].colDP = 0;
		}
	}
}

Map::VectorLayer::~VectorLayer()
{
	UIntOS i;
	UIntOS j;
	UnsafeArray<UIntOS> lenArr;
	MemFreeArr(this->maxStrLen);
	if (this->thisStrLen.SetTo(lenArr))
	{
		MemFreeArr(lenArr);
		this->thisStrLen = nullptr;
	}
	i = this->strCnt;
	while (i-- > 0)
	{
		this->colNames[i]->Release();
	}
	MemFreeArr(this->colNames);
	i = this->vectorList.GetCount();
	while (i-- > 0)
	{
		this->vectorList.GetItem(i).Delete();
	}

	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> strs;
	UnsafeArray<const UTF8Char> nns;
	i = this->strList.GetCount();
	while (i-- > 0)
	{
		strs = this->strList.GetItemNoCheck(i);
		j = 0;
		while (j < this->strCnt)
		{
			if (strs[j].SetTo(nns))
			{
				MemFreeArr(nns);
				break;
			}
			j++;
		}
		MemFreeArr(strs);
	}
	UnsafeArray<ColInfo> cols;
	if (this->cols.SetTo(cols))
	{
		MemFreeArr(cols);
	}
	OPTSTR_DEL(this->tableName);
}

Map::DrawLayerType Map::VectorLayer::GetLayerType() const
{
	return this->layerType;
}

void Map::VectorLayer::SetMixedData(MixedData mixedData)
{
	this->mixedData = mixedData;
}

UIntOS Map::VectorLayer::GetAllObjectIds(NN<Data::ArrayListInt64> outArr, OptOut<Optional<NameArray>> nameArr)
{
	UIntOS i = 0;
	UIntOS j = this->vectorList.GetCount();
	if (this->layerType == Map::DRAW_LAYER_MIXED && this->mixedData != MixedData::AllData)
	{
		NN<Math::Geometry::Vector2D> vec;
		UIntOS ret = 0;
		while (i < j)
		{
			if (this->vectorList.GetItem(i).SetTo(vec) && Math::Geometry::Vector2D::VectorTypeIsPoint(vec->GetVectorType()) == (this->mixedData == MixedData::PointOnly))
			{
				outArr->Add((IntOS)i);
				ret++;
			}
			i++;
		}
		return ret;
	}
	else
	{
		while (i < j)
		{
			outArr->Add((IntOS)i);
			i++;
		}
		return j;
	}
}

UIntOS Map::VectorLayer::GetObjectIds(NN<Data::ArrayListInt64> outArr, OptOut<Optional<NameArray>> nameArr, Double mapRate, Math::RectArea<Int32> rect, Bool keepEmpty)
{
	return GetObjectIdsMapXY(outArr, nameArr, rect.ToDouble() / mapRate, keepEmpty);
}

UIntOS Map::VectorLayer::GetObjectIdsMapXY(NN<Data::ArrayListInt64> outArr, OptOut<Optional<NameArray>> nameArr, Math::RectAreaDbl rect, Bool keepEmpty)
{
	Math::RectAreaDbl vBounds;
	UIntOS recCnt = 0;
	NN<Math::Geometry::Vector2D> vec;
	UIntOS i;
	UIntOS j;
	if (this->layerType == Map::DRAW_LAYER_MIXED && this->mixedData != MixedData::AllData)
	{
		i = 0;
		j = this->vectorList.GetCount();
		while (i < j)
		{
			if (this->vectorList.GetItem(i).SetTo(vec) && Math::Geometry::Vector2D::VectorTypeIsPoint(vec->GetVectorType()) == (this->mixedData == MixedData::PointOnly))
			{
				vBounds = vec->GetBounds();
				if (rect.min.x <= vBounds.max.x && rect.min.y <= vBounds.max.y && rect.max.x >= vBounds.min.x && rect.max.y >= vBounds.min.y)
				{
					recCnt++;
					outArr->Add((Int64)i);
				}
			}
			i++;
		}
	}
	else
	{
		i = 0;
		j = this->vectorList.GetCount();
		while (i < j)
		{
			if (this->vectorList.GetItem(i).SetTo(vec))
			{
				vBounds = vec->GetBounds();
				if (rect.min.x <= vBounds.max.x && rect.min.y <= vBounds.max.y && rect.max.x >= vBounds.min.x && rect.max.y >= vBounds.min.y)
				{
					recCnt++;
					outArr->Add((Int64)i);
				}
			}
			i++;
		}
	}
	return recCnt;
}

Int64 Map::VectorLayer::GetObjectIdMax() const
{
	return (Int64)this->vectorList.GetCount() - 1;
}

UIntOS Map::VectorLayer::GetRecordCnt() const
{
	return this->vectorList.GetCount();
}

void Map::VectorLayer::ReleaseNameArr(Optional<NameArray> nameArr)
{
}

Bool Map::VectorLayer::GetString(NN<Text::StringBuilderUTF8> sb, Optional<NameArray> nameArr, Int64 id, UIntOS strIndex)
{
	if (id < 0 || (UInt64)id >= this->strList.GetCount())
	{
		return false;
	}
	if (strIndex >= this->strCnt)
	{
		return false;
	}
	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> strs = this->strList.GetItemNoCheck((UIntOS)id);
	UnsafeArray<const UTF8Char> nns;
	if (!strs[strIndex].SetTo(nns))
	{
		return false;
	}
	sb->AppendSlow(nns);
	return true;
}

UIntOS Map::VectorLayer::GetColumnCnt() const
{
	return this->strCnt;
}

UnsafeArrayOpt<UTF8Char> Map::VectorLayer::GetColumnName(UnsafeArray<UTF8Char> buff, UIntOS colIndex) const
{
	if (colIndex >= this->strCnt)
		return nullptr;
	NN<Text::String> name = this->colNames[colIndex];
	return name->ConcatTo(buff);
}


DB::DBUtil::ColType Map::VectorLayer::GetColumnType(UIntOS colIndex, OptOut<UIntOS> colSize) const
{
	UnsafeArray<ColInfo> cols;
	if (colIndex >= this->strCnt)
		return DB::DBUtil::CT_Unknown;
	if (colSize.IsNotNull())
	{
		if (this->cols.SetTo(cols))
		{
			colSize.SetNoCheck(cols[colIndex].colSize);
		}
		else
		{
			colSize.SetNoCheck(this->maxStrLen[colIndex]);
		}
	}
	if (this->cols.SetTo(cols))
	{
		return cols[colIndex].colType;
	}
	else
	{
		return DB::DBUtil::CT_VarUTF8Char;
	}
	
}

Bool Map::VectorLayer::GetColumnDef(UIntOS colIndex, NN<DB::ColDef> colDef) const
{
	if (colIndex >= this->strCnt)
		return false;
	colDef->SetColName(Text::String::OrEmpty(this->colNames[colIndex]));
	UnsafeArray<ColInfo> cols;
	if (this->cols.SetTo(cols))
	{
		colDef->SetColType(cols[colIndex].colType);
		colDef->SetColSize(cols[colIndex].colSize);
		colDef->SetColDP(cols[colIndex].colDP);
		colDef->SetAttr(Text::CString(nullptr));
		colDef->SetDefVal(Text::CString(nullptr));
		colDef->SetAutoIncNone();
		colDef->SetNotNull(false);
		colDef->SetPK(false);
	}
	else
	{
		colDef->SetColType(DB::DBUtil::CT_VarUTF8Char);
		colDef->SetColSize(this->maxStrLen[colIndex]?this->maxStrLen[colIndex]:1);
		colDef->SetColDP(0);
		colDef->SetAttr(Text::CString(nullptr));
		colDef->SetDefVal(Text::CString(nullptr));
		colDef->SetAutoIncNone();
		colDef->SetNotNull(false);
		colDef->SetPK(false);
	}
	return true;
}

UInt32 Map::VectorLayer::GetCodePage() const
{
	return 0;
}

Bool Map::VectorLayer::GetBounds(OutParam<Math::RectAreaDbl> bounds) const
{
	bounds.Set(Math::RectAreaDbl(this->min, this->max));
	return this->min.x != 0 || this->min.y != 0 || this->max.x != 0 || this->max.y != 0;
}

NN<Map::GetObjectSess> Map::VectorLayer::BeginGetObject()
{
	return NN<GetObjectSess>::ConvertFrom(NN<VectorLayer>(*this));
}

void Map::VectorLayer::EndGetObject(NN<Map::GetObjectSess> session)
{
}

Optional<Math::Geometry::Vector2D> Map::VectorLayer::GetNewVectorById(NN<Map::GetObjectSess> session, Int64 id)
{
	NN<Math::Geometry::Vector2D> vec;
	if (this->vectorList.GetItem((UIntOS)id).SetTo(vec))
	{
		return vec->Clone();
	}
	else
	{
		return nullptr;
	}
}

Map::MapDrawLayer::FailReason Map::VectorLayer::GetFailReason() const
{
	return Map::MapDrawLayer::FailReason::IdNotFound;
}

void Map::VectorLayer::SetTableName(Optional<Text::String> tableName)
{
	OPTSTR_DEL(this->tableName);
	this->tableName = Text::String::CopyOrNull(tableName);
}

UIntOS Map::VectorLayer::QueryTableNames(Text::CString schemaName, NN<Data::ArrayListStringNN> names)
{
	if (schemaName.leng != 0)
		return 0;
	NN<Text::String> tableName;
	if (this->tableName.SetTo(tableName))
	{
		names->Add(tableName->Clone());
	}
	else
	{
		names->Add(this->sourceName->Clone());
	}
	return 1;
}

UIntOS Map::VectorLayer::GetGeomCol() const
{
	return INVALID_INDEX;
}

Map::MapDrawLayer::ObjectClass Map::VectorLayer::GetObjectClass() const
{
	return Map::MapDrawLayer::OC_VECTOR_LAYER;
}

Bool Map::VectorLayer::VectorValid(NN<Math::Geometry::Vector2D> vec)
{
	Math::Geometry::Vector2D::VectorType vecType;
	switch (this->layerType)
	{
	case Map::DRAW_LAYER_POINT:
		vecType = vec->GetVectorType();
		if (vecType != Math::Geometry::Vector2D::VectorType::Point)
			return false;
		break;
	case Map::DRAW_LAYER_POINT3D:
		vecType = vec->GetVectorType();
		if (vecType != Math::Geometry::Vector2D::VectorType::Point || !vec->HasZ())
			return false;
		break;
	case Map::DRAW_LAYER_POLYLINE:
		vecType = vec->GetVectorType();
		if (vecType != Math::Geometry::Vector2D::VectorType::Polyline && vecType != Math::Geometry::Vector2D::VectorType::LineString)
			return false;
		break;
	case Map::DRAW_LAYER_POLYLINE3D:
		vecType = vec->GetVectorType();
		if ((vecType != Math::Geometry::Vector2D::VectorType::Polyline && vecType != Math::Geometry::Vector2D::VectorType::LineString) || !vec->HasZ())
			return false;
		break;
	case Map::DRAW_LAYER_POLYGON:
		vecType = vec->GetVectorType();
		if (vecType != Math::Geometry::Vector2D::VectorType::Polygon && vecType != Math::Geometry::Vector2D::VectorType::MultiPolygon)
			return false;
		break;
	case Map::DRAW_LAYER_IMAGE:
		vecType = vec->GetVectorType();
		if (vecType != Math::Geometry::Vector2D::VectorType::Image)
			return false;
		break;
	case Map::DRAW_LAYER_MIXED:
		break;
	case Map::DRAW_LAYER_UNKNOWN:
	default:
		return false;
	}
	return true;
}

Int64 Map::VectorLayer::AddVector2(NN<Math::Geometry::Vector2D> vec, Optional<Text::String> *strs)
{
	if (!this->VectorValid(vec))
		return -1;
	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> newStrs = CopyStrs(strs);

	Math::RectAreaDbl bounds;
	Bool updated = false;
	bounds = vec->GetBounds();
	if (this->vectorList.GetCount() == 0)
	{
		this->min = bounds.min;
		this->max = bounds.max;
		updated = true;
	}
	else
	{
		if (this->min.x > bounds.min.x)
		{
			this->min.x = bounds.min.x;
			updated = true;
		}
		if (this->min.y > bounds.min.y)
		{
			this->min.y = bounds.min.y;
			updated = true;
		}
		if (this->max.x < bounds.max.x)
		{
			this->max.x = bounds.max.x;
			updated = true;
		}
		if (this->max.y < bounds.max.y)
		{
			this->max.y = bounds.max.y;
			updated = true;
		}
	}

	UIntOS id = this->vectorList.Add(vec);
	this->strList.Add(newStrs);
	if (updated)
		this->UpdateMapRate();
	return (Int64)id;
}

Int64 Map::VectorLayer::AddVector2(NN<Math::Geometry::Vector2D> vec, Text::PString *strs)
{
	if (!this->VectorValid(vec))
		return -1;
	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> newStrs = CopyStrs(strs);

	Math::RectAreaDbl bounds;
	Bool updated = false;
	bounds = vec->GetBounds();
	if (this->vectorList.GetCount() == 0)
	{
		this->min = bounds.min;
		this->max = bounds.max;
		updated = true;
	}
	else
	{
		if (this->min.x > bounds.min.x)
		{
			this->min.x = bounds.min.x;
			updated = true;
		}
		if (this->min.y > bounds.min.y)
		{
			this->min.y = bounds.min.y;
			updated = true;
		}
		if (this->max.x < bounds.max.x)
		{
			this->max.x = bounds.max.x;
			updated = true;
		}
		if (this->max.y < bounds.max.y)
		{
			this->max.y = bounds.max.y;
			updated = true;
		}
	}

	UIntOS id = this->vectorList.Add(vec);
	this->strList.Add(newStrs);
	if (updated)
		this->UpdateMapRate();
	return (Int64)id;
}

Int64 Map::VectorLayer::AddVector2(NN<Math::Geometry::Vector2D> vec, UnsafeArray<UnsafeArrayOpt<const UTF8Char>> strs)
{
	if (!this->VectorValid(vec))
		return -1;
	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> newStrs = CopyStrs(strs);

	Math::RectAreaDbl bounds;
	Bool updated = false;
	bounds = vec->GetBounds();
	if (this->vectorList.GetCount() == 0)
	{
		this->min = bounds.min;
		this->max = bounds.max;
		updated = true;
	}
	else
	{
		if (this->min.x > bounds.min.x)
		{
			this->min.x = bounds.min.x;
			updated = true;
		}
		if (this->min.y > bounds.min.y)
		{
			this->min.y = bounds.min.y;
			updated = true;
		}
		if (this->max.x < bounds.max.x)
		{
			this->max.x = bounds.max.x;
			updated = true;
		}
		if (this->max.y < bounds.max.y)
		{
			this->max.y = bounds.max.y;
			updated = true;
		}
	}

	UIntOS index = this->vectorList.Add(vec);
	this->strList.Add(newStrs);
	if (updated)
		this->UpdateMapRate();
	return (Int64)index;
}

Int64 Map::VectorLayer::AddVector2(NN<Math::Geometry::Vector2D> vec, NN<Data::ArrayListStringNN> strs)
{
	if (!this->VectorValid(vec))
		return -1;
	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> newStrs = CopyStrs(strs);

	Math::RectAreaDbl bounds;
	Bool updated = false;
	bounds = vec->GetBounds();
	if (this->vectorList.GetCount() == 0)
	{
		this->min = bounds.min;
		this->max = bounds.max;
		updated = true;
	}
	else
	{
		if (this->min.x > bounds.min.x)
		{
			this->min.x = bounds.min.x;
			updated = true;
		}
		if (this->min.y > bounds.min.y)
		{
			this->min.y = bounds.min.y;
			updated = true;
		}
		if (this->max.x < bounds.max.x)
		{
			this->max.x = bounds.max.x;
			updated = true;
		}
		if (this->max.y < bounds.max.y)
		{
			this->max.y = bounds.max.y;
			updated = true;
		}
	}

	UIntOS id = this->vectorList.Add(vec);
	this->strList.Add(newStrs);
	if (updated)
		this->UpdateMapRate();
	return (Int64)id;
}

Bool Map::VectorLayer::SplitPolyline(Math::Coord2DDbl pt)
{
	Math::Coord2DDbl nearPt;
	Int64 objId;
	if (this->layerType != Map::DRAW_LAYER_POLYLINE)
		return false;
	NN<GetObjectSess> sess = this->BeginGetObject();
	objId = this->GetNearestObjectId(sess, pt, nearPt);
	this->EndGetObject(sess);
	if (objId < 0)
		return false;

	NN<Math::Geometry::Polyline> pl;
	if (Optional<Math::Geometry::Polyline>::ConvertFrom(this->vectorList.GetItem((UIntOS)objId)).SetTo(pl))
	{
		NN<Math::Geometry::Polyline> pl2;
		if (pl->SplitByPoint(pt).SetTo(pl2))
		{
			this->vectorList.Add(pl2);
			this->strList.Add(CopyStrs(this->strList.GetItemNoCheck((UIntOS)objId)));
		}
	}
	return false;
}

void Map::VectorLayer::OptimizePolylinePath()
{
	if (this->layerType != Map::DRAW_LAYER_POLYLINE)
		return;
	UnsafeArray<UnsafeArrayOpt<const UTF8Char>> tmpStr;
	NN<Math::Geometry::Polyline> tmpPL;
	NN<Math::Geometry::LineString> tmpLS;

	Math::Coord2DDbl pt;
	Math::Coord2DDbl nearPt;
	UnsafeArray<Math::Coord2DDbl> points;
	UIntOS nPoints;
	Int32 ix;
	Int32 iy;
	Int32 nix;
	Int32 niy;
	Int64 objId;

	Int32 loopCnt = 3;
	NN<GetObjectSess> sess = this->BeginGetObject();
	Bool found = true;
	while (found)
	{
		found = false;
		if (loopCnt-- <= 0)
		{
			break;
		}

		UIntOS i = this->vectorList.GetCount();
		while (i-- > 0)
		{
			tmpStr = this->strList.GetItemNoCheck(i);
			this->strList.RemoveAt(i);
			if (Optional<Math::Geometry::Polyline>::ConvertFrom(this->vectorList.RemoveAt(i)).SetTo(tmpPL) && tmpPL->GetItem(0).SetTo(tmpLS))
			{
				points = tmpLS->GetPointList(nPoints);
				pt = *points;
				objId = this->GetNearestObjectId(sess, pt, nearPt);
				if (objId >= 0)
				{
					ix = (Int32)(pt.x * 200000.0);
					iy = (Int32)(pt.y * 200000.0);
					nix = (Int32)(nearPt.x * 200000.0);
					niy = (Int32)(nearPt.y * 200000.0);
					if (ix == nix && iy == niy)
					{
						NN<Math::Geometry::Polyline> pl;
						NN<Math::Geometry::Polyline> pl2;
						if (Optional<Math::Geometry::Polyline>::ConvertFrom(this->vectorList.GetItem((UIntOS)objId)).SetTo(pl) && pl->SplitByPoint(pt).SetTo(pl2))
						{
							this->vectorList.Add(pl2);
							this->strList.Add(CopyStrs(this->strList.GetItemNoCheck((UIntOS)objId)));
							found = true;
						}
					}
				}

				pt = points[nPoints - 1];
				objId = this->GetNearestObjectId(sess, pt, nearPt);
				if (objId >= 0)
				{
					ix = (Int32)(pt.x * 200000.0);
					iy = (Int32)(pt.y * 200000.0);
					nix = (Int32)(nearPt.x * 200000.0);
					niy = (Int32)(nearPt.y * 200000.0);
					if (ix == nix && iy == niy)
					{
						NN<Math::Geometry::Polyline> pl;
						NN<Math::Geometry::Polyline> pl2;
						if (Optional<Math::Geometry::Polyline>::ConvertFrom(this->vectorList.GetItem((UIntOS)objId)).SetTo(pl) && pl->SplitByPoint(pt).SetTo(pl2))
						{
							this->vectorList.Add(pl2);
							this->strList.Add(CopyStrs(this->strList.GetItemNoCheck((UIntOS)objId)));
							found = true;
						}
					}
				}
				this->strList.Add(tmpStr);
				this->vectorList.Add(tmpPL);
			}
		}
	}
/*(	Bool found = true;
	while (found)
	{
		found = false;
		objIds->Clear();
		lyr->GetAllObjectIds(objIds, &nameArr);
		i = objIds->GetCount();
		while (i-- > 0)
		{
			Math::Polyline *pl = lyr->RemoveVector(objIds->GetItem(i));
		}
	}*/
	this->EndGetObject(sess);
}

void Map::VectorLayer::ReplaceVector(Int64 id, NN<Math::Geometry::Vector2D> vec)
{
	if (this->vectorList.GetCount() <= (UInt64)id)
	{
		this->vectorList.Add(vec);
	}
	else
	{
		this->vectorList.GetItem((UIntOS)id).Delete();
		this->vectorList.SetItem((UIntOS)id, vec);
	}
}

Bool Map::VectorLayer::DeleteVector(Int64 id)
{
	if ((UInt64)id < this->vectorList.GetCount())
	{
		this->vectorList.RemoveAt((UIntOS)(UInt64)id).Delete();
		UnsafeArray<UnsafeArrayOpt<const UTF8Char>> strs;
		if (this->strList.RemoveAt((UIntOS)(UInt64)id).SetTo(strs))
		{
			UnsafeArray<const UTF8Char> nns;
			UIntOS j = 0;
			while (j < this->strCnt)
			{
				if (strs[j].SetTo(nns))
				{
					MemFreeArr(nns);
					break;
				}
				j++;
			}
			MemFreeArr(strs);
		}
		return true;
	}
	return false;
}

void Map::VectorLayer::ConvCoordinateSystem(NN<Math::CSys::CoordinateSystem> destCsys)
{
	Math::CSys::CoordinateSystemConverter converter(this->csys, destCsys);
	Data::ArrayIterator<NN<Math::Geometry::Vector2D>> it = this->vectorList.Iterator();
	while (it.HasNext())
	{
		it.Next()->Convert(converter);
	}

	this->min = converter.Convert2D(this->min);
	this->max = converter.Convert2D(this->max);
	this->UpdateMapRate();

	this->csys.Delete();
	this->csys = destCsys;
}

void Map::VectorLayer::SwapXY()
{
	Data::ArrayIterator<NN<Math::Geometry::Vector2D>> it = this->vectorList.Iterator();
	while (it.HasNext())
	{
		it.Next()->SwapXY();
	}
	this->min = this->min.SwapXY();
	this->max = this->max.SwapXY();
}
