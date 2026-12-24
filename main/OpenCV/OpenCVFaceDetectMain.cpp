#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/Core.h"
#include "Exporter/GUIJPGExporter.h"
#include "IO/ConsoleWriter.h"
#include "IO/FileStream.h"
#include "IO/IniFile.h"
#include "IO/Path.h"
#include "Media/ImageList.h"
#include "Media/ImageUtil_C.h"
#include "Media/StaticImage.h"
#include "Media/VideoCaptureMgr.h"
#include "Media/CS/CSConverter.h"
#include "Media/Decoder/FFMPEGDecoder.h"
#include "Media/OpenCV/OCVFrameFeeder.h"
#include "Media/OpenCV/OCVObjectDetector.h"
#include "Media/OpenCV/OCVUtil.h"
#include "Text/MyString.h"

UIntOS lastCnt;
IntOS rangeLeft;
IntOS rangeTop;
IntOS rangeRight;
IntOS rangeBottom;
UInt32 preferedFormat;
UIntOS preferedWidth;
UIntOS preferedHeight;
Optional<Media::CS::CSConverter> csConv;
Optional<Exporter::GUIJPGExporter> exporter;

void __stdcall OnDetectResult(AnyType userObj, UIntOS objCnt, UnsafeArrayOpt<const Media::OpenCV::OCVObjectDetector::ObjectRect> objRects, NN<Media::FrameInfo> frInfo, UnsafeArray<UnsafeArray<UInt8>> imgData)
{
	NN<IO::ConsoleWriter> console = userObj.GetNN<IO::ConsoleWriter>();
	UnsafeArray<const Media::OpenCV::OCVObjectDetector::ObjectRect> nnobjRects;
	UIntOS thisCnt = objCnt;
	if (objRects.SetTo(nnobjRects))
	{
		if (rangeLeft < rangeRight && rangeTop < rangeBottom)
		{
			UIntOS i = 0;
			thisCnt = 0;
			while (i < objCnt)
			{
				if (nnobjRects[i].left <= rangeRight && nnobjRects[i].right >= rangeLeft && nnobjRects[i].top <= rangeBottom && nnobjRects[i].bottom >= rangeTop)
				{
					thisCnt++;
				}
				i++;
			}
		}
		if ((lastCnt < thisCnt))
		{
			Text::StringBuilderUTF8 sb;
			sb.AppendC(UTF8STRC("People detected, cnt = "));
			sb.AppendUIntOS(thisCnt);
			console->WriteLine(sb.ToCString());

			Media::ColorProfile srgb(Media::ColorProfile::CPT_SRGB);
			if (csConv.IsNull())
			{
				csConv = Media::CS::CSConverter::NewConverter(frInfo->fourcc, frInfo->storeBPP, frInfo->pf, frInfo->color, 0, 32, Media::PF_B8G8R8A8, srgb, frInfo->yuvType, nullptr);
			}
			NN<Exporter::GUIJPGExporter> nnexporter;
			if (!exporter.SetTo(nnexporter))
			{
				NEW_CLASSNN(nnexporter, Exporter::GUIJPGExporter());
				exporter = nnexporter;
			}
			NN<Media::CS::CSConverter> nncsConv;
			if (csConv.SetTo(nncsConv))
			{
				NN<Media::StaticImage> simg;
				Data::DateTime dt;
				UTF8Char sbuff[512];
				UnsafeArray<UTF8Char> sptr;
				NEW_CLASSNN(simg, Media::StaticImage(frInfo->dispSize, 0, 32, Media::PF_B8G8R8A8, 0, srgb, frInfo->yuvType, Media::AT_IGNORE_ALPHA, frInfo->ycOfst));
				nncsConv->ConvertV2(imgData, simg->data, frInfo->dispSize.x, frInfo->dispSize.y, frInfo->storeSize.x, frInfo->storeSize.y, (IntOS)frInfo->dispSize.x * 4, Media::FT_NON_INTERLACE, frInfo->ycOfst);
				UIntOS i = 0;
				while (i < objCnt)
				{
					ImageUtil_DrawRectNA32(simg->data.Ptr() + (IntOS)frInfo->dispSize.x * 4 * nnobjRects[i].top + nnobjRects[i].left * 4, (UIntOS)(nnobjRects[i].right - nnobjRects[i].left), (UIntOS)(nnobjRects[i].bottom - nnobjRects[i].top), frInfo->dispSize.x * 4, 0xffff0000);
					i++;
				}
				Media::ImageList imgList(CSTR("ImageCapture"));
				imgList.AddImage(simg, 0);

				sptr = IO::Path::GetProcessFileName(sbuff).Or(sbuff);
				sptr = IO::Path::AppendPath(sbuff, sptr, CSTR("People_"));
				dt.SetCurrTime();
				sptr = dt.ToString(sptr, "yyyyMMdd_HHmmssfff");
				sptr = Text::StrConcatC(sptr, UTF8STRC(".jpg"));
				IO::FileStream fs(CSTRZP(sbuff, sptr), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
				nnexporter->ExportFile(fs, CSTRZP(sbuff, sptr), imgList, nullptr);
			}		
		}
	}
	lastCnt = thisCnt;
}

Optional<Media::VideoCapturer> OpenCapture(UIntOS defIndex)
{
	Optional<Media::VideoCapturer> capture = nullptr;
	NN<Media::VideoCapturer> nncapture;
	NN<Media::VideoCaptureMgr> videoCap;
	Data::ArrayListNN<Media::VideoCaptureMgr::DeviceInfo> devList;
	UIntOS i;
	UIntOS j;
	NN<Media::VideoCaptureMgr::DeviceInfo> dev;
	NEW_CLASSNN(videoCap, Media::VideoCaptureMgr());
	videoCap->GetDeviceList(devList);
	if (devList.GetCount())
	{
		UnsafeArray<Media::VideoCapturer::VideoFormat> formats;
		formats = MemAllocArr(Media::VideoCapturer::VideoFormat, 512);
		i = 0;
		j = 512;
		while (i < j)
		{
			formats[i].info.InitFrameInfo();
			formats[i].info.Clear();
			formats[i].frameRateDenorm = 0;
			formats[i].frameRateNorm = 0;
			i++;
		}
		if (devList.GetItem(defIndex).SetTo(dev))
		{
			capture = videoCap->CreateDevice(dev->devType, dev->devId);
			if (!capture.SetTo(nncapture) || nncapture->GetSupportedFormats(formats, 512) <= 0)
			{
				capture.Delete();
			}
		}
		if (capture.IsNull())
		{
			i = 0;
			j = devList.GetCount();
			while (i < j)
			{
				if (defIndex != i)
				{
					dev = devList.GetItemNoCheck(i);
					capture = videoCap->CreateDevice(dev->devType, dev->devId);
					if (capture.SetTo(nncapture) && nncapture->GetSupportedFormats(formats, 512) > 0)
					{
						break;
					}
					capture.Delete();
				}
				i++;
			}
		}

		i = 0;
		j = 512;
		while (i < j)
		{
			formats[i].info.DeinitFrameInfo();
			i++;
		}
		MemFreeArr(formats);
	}
	videoCap->FreeDeviceList(devList);
	videoCap.Delete();
	return capture;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	NN<Media::VideoCapturer> capture;
	NN<IO::ConsoleWriter> console;
	UIntOS defIndex;
	lastCnt = 0;
	IntOS frameSkip;

	Media::Decoder::FFMPEGDecoder::Enable();

	NEW_CLASSNN(console, IO::ConsoleWriter());
	UIntOS argc;
	UnsafeArray<UnsafeArray<UTF8Char>> argv = progCtrl->GetCommandLines(progCtrl, argc);
	if (argc >= 2)
	{
		defIndex = Text::StrToUIntOS(argv[1]);
	}
	else
	{
		defIndex = 0;
	}

	rangeLeft = 0;
	rangeTop = 0;
	rangeRight = 0;
	rangeBottom = 0;
	preferedFormat = 0;
	preferedWidth = 0;
	preferedHeight = 0;
	frameSkip = 0;
	csConv = nullptr;
	exporter = nullptr;

	NN<IO::ConfigFile> cfg;
	if (IO::IniFile::ParseProgConfig(0).SetTo(cfg))
	{
		NN<Text::String> s;
		if (cfg->GetValue(CSTR("FrameSkip")).SetTo(s))
		{
			frameSkip = s->ToIntOS();
		}
		if (cfg->GetValue(CSTR("RangeLeft")).SetTo(s))
		{
			rangeLeft = s->ToIntOS();
		}
		if (cfg->GetValue(CSTR("RangeTop")).SetTo(s))
		{
			rangeTop = s->ToIntOS();
		}
		if (cfg->GetValue(CSTR("RangeRight")).SetTo(s))
		{
			rangeRight = s->ToIntOS();
		}
		if (cfg->GetValue(CSTR("RangeBottom")).SetTo(s))
		{
			rangeBottom = s->ToIntOS();
		}
		if (cfg->GetValue(CSTR("PreferedFormat")).SetTo(s))
		{
			if (s->leng == 4)
			preferedFormat = *(UInt32*)s->v.Ptr();
		}
		if (cfg->GetValue(CSTR("PreferedWidth")).SetTo(s))
		{
			preferedWidth = s->ToUIntOS();
		}
		if (cfg->GetValue(CSTR("PreferedHeight")).SetTo(s))
		{
			preferedHeight = s->ToUIntOS();
		}
		cfg.Delete();
	}

	console->WriteLine(CSTR("Starting OpenCVPeopleCounting"));
	if (OpenCapture(defIndex).SetTo(capture))
	{
		Text::StringBuilderUTF8 sb;
		capture->GetInfo(sb);
		console->WriteLine(sb.ToCString());

		NN<Media::OpenCV::OCVObjectDetector> objDetect;
		NEW_CLASSNN(objDetect, Media::OpenCV::OCVObjectDetector((const UTF8Char*)"haarcascades", (const UTF8Char*)"haarcascade_frontalface_alt.xml"));
		if (objDetect->IsError())
		{
			console->WriteLine(CSTR("Error in initializing object detector"));
		}
		else
		{
			NN<Media::OpenCV::OCVFrameFeeder> feeder;
			NEW_CLASSNN(feeder, Media::OpenCV::OCVFrameFeeder(objDetect, capture));
			feeder->SetFrameSkip(frameSkip);
			feeder->SetPreferedFormat(preferedFormat, preferedWidth, preferedHeight);
			objDetect->HandleDetectResult(OnDetectResult, console);
			if (!feeder->Start())
			{
				console->WriteLine(CSTR("Error in starting feeder"));
			}
			else
			{
				console->WriteLine(CSTR("Inited"));
				progCtrl->WaitForExit(progCtrl);
				console->WriteLine(CSTR("Exiting"));
			}
			feeder.Delete();
		}
		objDetect.Delete();
		capture.Delete();
	}
	else
	{
		console->WriteLine(CSTR("Error in opening video capture"));
	}
	csConv.Delete();
	exporter.Delete();
	
	console.Delete();
	return 0;
}
