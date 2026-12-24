#include "Stdafx.h"
#include "MyMemory.h"
#include "DB/ColDef.h"
#include "Map/DrawMapServiceLayer.h"
#include "Map/ScaledMapView.h"
#include "Math/CSys/CoordinateSystemManager.h"
#include "Math/Geometry/VectorImage.h"
#include "Sync/MutexUsage.h"
#include "Sync/SimpleThread.h"
#include "Sync/ThreadUtil.h"
#include "Text/MyString.h"
//f#define VERBOSE

UInt32 __stdcall Map::DrawMapServiceLayer::TaskThread(AnyType userObj)
{
	Math::RectAreaDbl bounds;
	NN<Media::ImageList> imgList;
	Math::Size2DDbl size;
	Double dpi;
	NN<Map::DrawMapServiceLayer> me = userObj.GetNN<Map::DrawMapServiceLayer>();
	Int64 thisId = 0;
	{
		Text::StringBuilderUTF8 sb;
		Sync::Event evt;
		me->threadEvt = evt;
		me->threadRunning = true;
		while (!me->threadToStop)
		{
			while (thisId != me->dispId)
			{
				Sync::MutexUsage mutUsage(me->dispMut);
				thisId = me->dispId;
				bounds = me->dispBounds;
				size = me->dispSize;
				dpi = me->dispDPI;
				mutUsage.EndUse();
				sb.ClearStr();
				if (me->mapService->DrawMap(bounds, (UInt32)Double2Int32(size.x), (UInt32)Double2Int32(size.y), dpi, &sb).SetTo(imgList))
				{
					mutUsage.BeginUse();
					if (me->dispId == thisId)
					{
#ifdef VERBOSE						
						NN<Media::Image> img;
						if (imgList->GetImage2(0, nullptr).SetTo(img) && img->GetImageType() == Media::ImageType::Raster)
						{
							NN<Media::RasterImage> rimg = NN<Media::RasterImage>::ConvertFrom(img);
							printf("DrawMapServiceLayer: atype = %s, pf = %s\r\n", Media::AlphaTypeGetName(rimg->info.atype).v.Ptr(), Media::PixelFormatGetName(rimg->info.pf).v.Ptr());
						}
#endif
						NEW_CLASSOPT(me->dispImage, Media::SharedImage(imgList, nullptr));
						me->dispImageURL = Text::String::New(sb.ToCString());
						me->dispLoaded = true;
						mutUsage.ReplaceMutex(me->updMut);
						UIntOS i = me->updHdlrs.GetCount();
						while (i-- > 0)
						{
							Data::CallbackStorage<Map::MapRenderer::UpdatedHandler> cb = me->updHdlrs.GetItem(i);
							cb.func(cb.userObj);
						}
					}
					else
					{
						me->lastImage.Delete();
						OPTSTR_DEL(me->lastImageURL);
						me->lastId = thisId;
						me->lastBounds = bounds;
						me->lastSize = size;
						me->lastDPI = dpi;
						NEW_CLASSOPT(me->lastImage, Media::SharedImage(imgList, nullptr));
						me->lastImageURL = Text::String::New(sb.ToCString());
						mutUsage.ReplaceMutex(me->updMut);
						UIntOS i = me->updHdlrs.GetCount();
						while (i-- > 0)
						{
							Data::CallbackStorage<Map::MapRenderer::UpdatedHandler> cb = me->updHdlrs.GetItem(i);
							cb.func(cb.userObj);
						}
					}
				}
			}
			me->threadEvt->Wait(1000);
		}
	}
	me->threadRunning = false;
	return 0;
}

void Map::DrawMapServiceLayer::ClearDisp()
{
	if (this->dispImage.NotNull())
	{
		this->lastImage.Delete();
		OPTSTR_DEL(this->lastImageURL);
		this->lastBounds = this->dispBounds;
		this->lastSize = this->dispSize;
		this->lastDPI = this->dispDPI;
		this->lastId = this->dispId;
		this->lastImage = this->dispImage;
		this->lastImageURL = this->dispImageURL;
		this->dispImage = nullptr;
		this->dispImageURL = nullptr;
		this->dispLoaded = true;
	}
}

Map::DrawMapServiceLayer::DrawMapServiceLayer(NN<Map::DrawMapService> mapService) : Map::MapDrawLayer(mapService->GetName(), 0, nullptr, mapService->GetCoordinateSystem()->Clone())
{
	this->mapService = mapService;
	this->dispBounds = mapService->GetInitBounds();
	this->dispSize = Math::Size2DDbl(640, 480);
	this->dispDPI = 96.0;
	this->dispId = 0;
	this->dispImage = nullptr;
	this->dispImageURL = nullptr;
	this->dispLoaded = true;
	this->lastBounds = this->dispBounds;
	this->lastSize = this->dispSize;
	this->lastDPI = this->dispDPI;
	this->lastId = 0;
	this->lastImage = nullptr;
	this->lastImageURL = nullptr;
	this->failReason = Map::MapDrawLayer::FailReason::IdNotFound;

	this->threadRunning = false;
	this->threadToStop = false;
	Sync::ThreadUtil::Create(TaskThread, this);
	while (!this->threadRunning)
	{
		Sync::SimpleThread::Sleep(1);
	}
}

Map::DrawMapServiceLayer::~DrawMapServiceLayer()
{
	Sync::MutexUsage mutUsage(this->updMut);
	this->updHdlrs.Clear();
	mutUsage.EndUse();

	this->threadToStop = true;
	this->threadEvt->Set();
	while (this->threadRunning)
	{
		Sync::SimpleThread::Sleep(1);
	}
	this->ClearDisp();
	this->lastImage.Delete();
	OPTSTR_DEL(this->lastImageURL);
	this->mapService.Delete();
}

void Map::DrawMapServiceLayer::SetCurrScale(Double scale)
{
}

NN<Map::MapView> Map::DrawMapServiceLayer::CreateMapView(Math::Size2DDbl scnSize)
{
	NN<Map::MapView> view;
	NEW_CLASSNN(view, Map::ScaledMapView(this->dispSize, this->dispBounds.GetCenter(), Map::ScaledMapView::CalcScale(this->dispBounds, this->dispSize, this->dispDPI, this->csys->IsProjected()), this->csys->IsProjected()));
	return view;
}

Map::DrawLayerType Map::DrawMapServiceLayer::GetLayerType() const
{
	return Map::DRAW_LAYER_IMAGE;
}

UIntOS Map::DrawMapServiceLayer::GetAllObjectIds(NN<Data::ArrayListInt64> outArr, OptOut<Optional<NameArray>> nameArr)
{
	return 0;
}

UIntOS Map::DrawMapServiceLayer::GetObjectIds(NN<Data::ArrayListInt64> outArr, OptOut<Optional<NameArray>> nameArr, Double mapRate, Math::RectArea<Int32> rect, Bool keepEmpty)
{
	return this->GetObjectIdsMapXY(outArr, nameArr, rect.ToDouble() / mapRate, keepEmpty);
}

UIntOS Map::DrawMapServiceLayer::GetObjectIdsMapXY(NN<Data::ArrayListInt64> outArr, OptOut<Optional<NameArray>> nameArr, Math::RectAreaDbl rect, Bool keepEmpty)
{
	Sync::MutexUsage mutUsage(this->dispMut);
	if (this->dispBounds == rect)
	{
		if (this->dispImage.NotNull())
		{
			outArr->Add(this->dispId);
			return 1;
		}
		else if (this->lastImage.NotNull())
		{
			outArr->Add(this->lastId);
			return 1;
		}
		else
		{
			return 0;
		}
	}
	else
	{
		this->ClearDisp();
		this->dispBounds = rect;
		this->dispId++;
		this->dispLoaded = false;
		if (this->lastImage.NotNull())
		{
			outArr->Add(this->lastId);
			return 1;
		}
		else
		{
			outArr->Add(this->dispId);
			return 1;
		}
	}
}

Int64 Map::DrawMapServiceLayer::GetObjectIdMax() const
{
	return 0;
}

UIntOS Map::DrawMapServiceLayer::GetRecordCnt() const
{
	return 0;
}

void Map::DrawMapServiceLayer::ReleaseNameArr(Optional<NameArray> nameArr)
{
}

Bool Map::DrawMapServiceLayer::GetString(NN<Text::StringBuilderUTF8> sb, Optional<NameArray> nameArr, Int64 id, UIntOS strIndex)
{
	switch (strIndex)
	{
	case 0:
		sb->AppendI64(id);
		return true;
	}
	return false;
}

UIntOS Map::DrawMapServiceLayer::GetColumnCnt() const
{
	return 1;
}

UnsafeArrayOpt<UTF8Char> Map::DrawMapServiceLayer::GetColumnName(UnsafeArray<UTF8Char> buff, UIntOS colIndex) const
{
	switch (colIndex)
	{
	case 0:
		return Text::StrConcatC(buff, UTF8STRC("id"));
	}
	return nullptr;
}

DB::DBUtil::ColType Map::DrawMapServiceLayer::GetColumnType(UIntOS colIndex, OptOut<UIntOS> colSize) const
{
	switch (colIndex)
	{
	case 0:
		colSize.Set(20);
		return DB::DBUtil::CT_Int64;
	}
	return DB::DBUtil::CT_Unknown;
}

Bool Map::DrawMapServiceLayer::GetColumnDef(UIntOS colIndex, NN<DB::ColDef> colDef) const
{
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	UIntOS colSize;
	switch (colIndex)
	{
	case 0:
		colDef->SetPK(true);
		sbuff[0] = 0;
		sptr = this->GetColumnName(sbuff, colIndex).Or(sbuff);
		colDef->SetColName(CSTRZP(sbuff, sptr));
		colDef->SetColType(this->GetColumnType(colIndex, colSize));
		colDef->SetColSize(colSize);
		colDef->SetColDP(0);
		colDef->SetNotNull(true);
		colDef->SetAutoIncNone();
		return true;
	}
	return false;
}

UInt32 Map::DrawMapServiceLayer::GetCodePage() const
{
	return 0;
}

Bool Map::DrawMapServiceLayer::GetBounds(OutParam<Math::RectAreaDbl> bounds) const
{
	return this->mapService->GetBounds(bounds);
}

void Map::DrawMapServiceLayer::SetDispSize(Math::Size2DDbl size, Double dpi)
{
	Sync::MutexUsage mutUsage(this->dispMut);
	if (this->dispSize != size || this->dispDPI != dpi)
	{
		this->ClearDisp();
		this->dispSize = size;
		this->dispDPI = dpi;
		this->dispId++;
		this->dispLoaded = false;
	}	
}

NN<Map::GetObjectSess> Map::DrawMapServiceLayer::BeginGetObject()
{
	return NN<GetObjectSess>::ConvertFrom(NN<DrawMapServiceLayer>(*this));
}

void Map::DrawMapServiceLayer::EndGetObject(NN<GetObjectSess> session)
{
}

Optional<Math::Geometry::Vector2D> Map::DrawMapServiceLayer::GetNewVectorById(NN<GetObjectSess> session, Int64 id)
{
	Sync::MutexUsage mutUsage(this->dispMut);
	NN<Media::SharedImage> shimg;
	if (this->dispId == id)
	{
		if (this->dispImage.SetTo(shimg))
		{
			NN<Math::Geometry::Vector2D> vec;
			NEW_CLASSNN(vec, Math::Geometry::VectorImage(this->csys->GetSRID(), shimg, this->dispBounds.min, this->dispBounds.max, this->dispBounds.GetSize(), false, this->dispImageURL, 0, 0));
			return vec;
		}
		else
		{
			this->failReason = this->dispLoaded ? Map::MapDrawLayer::FailReason::IdNotFound : Map::MapDrawLayer::FailReason::ItemLoading;
		}
	}
	else if (this->lastId == id && this->lastImage.SetTo(shimg))
	{
		NN<Math::Geometry::Vector2D> vec;
		NEW_CLASSNN(vec, Math::Geometry::VectorImage(this->csys->GetSRID(), shimg, this->lastBounds.min, this->lastBounds.max, this->lastBounds.GetSize(), false, this->lastImageURL, 0, 0));
		return vec;
	}
	else
	{
		this->failReason = Map::MapDrawLayer::FailReason::IdNotFound;
	}
	return nullptr;
}

Map::MapDrawLayer::FailReason Map::DrawMapServiceLayer::GetFailReason() const
{
	return this->failReason;
}

void Map::DrawMapServiceLayer::WaitForLoad(Data::Duration maxWaitTime)
{
	Data::Duration waitTime = 0;
	while (!this->dispLoaded && waitTime < maxWaitTime)
	{
		Sync::SimpleThread::Sleep(100);
		waitTime += 100;
	}
}

UIntOS Map::DrawMapServiceLayer::GetGeomCol() const
{
	return INVALID_INDEX;
}

Map::MapDrawLayer::ObjectClass Map::DrawMapServiceLayer::GetObjectClass() const
{
	return Map::MapDrawLayer::OC_DRAW_MAP_SERVICE_LAYER;
}

Bool Map::DrawMapServiceLayer::CanQuery()
{
	return this->mapService->CanQuery();
}

Bool Map::DrawMapServiceLayer::QueryInfos(Math::Coord2DDbl coord, NN<Data::ArrayListNN<Math::Geometry::Vector2D>> vecList, NN<Data::ArrayListNative<UIntOS>> valueOfstList, NN<Data::ArrayListStringNN> nameList, NN<Data::ArrayListNN<Text::String>> valueList)
{
	return this->mapService->QueryInfos(coord, this->dispBounds, (UInt32)Double2Int32(this->dispSize.x), (UInt32)Double2Int32(this->dispSize.y), this->dispDPI, vecList, valueOfstList, nameList, valueList);
}

void Map::DrawMapServiceLayer::AddUpdatedHandler(Map::MapRenderer::UpdatedHandler hdlr, AnyType obj)
{
	Sync::MutexUsage mutUsage(this->updMut);
	this->updHdlrs.Add({hdlr, obj});
}

void Map::DrawMapServiceLayer::RemoveUpdatedHandler(Map::MapRenderer::UpdatedHandler hdlr, AnyType obj)
{
	UIntOS i;
	Sync::MutexUsage mutUsage(this->updMut);
	i = this->updHdlrs.GetCount();
	while (i-- > 0)
	{
		Data::CallbackStorage<Map::MapRenderer::UpdatedHandler> cb = this->updHdlrs.GetItem(i);
		if (cb.func == hdlr && cb.userObj == obj)
		{
			this->updHdlrs.RemoveAt(i);
		}
	}
}

NN<Map::DrawMapService> Map::DrawMapServiceLayer::GetDrawMapService()
{
	return this->mapService;
}
