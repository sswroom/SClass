#include "Stdafx.h"
#include "Media/KTX2Decoder.h"
#include "Sync/Mutex.h"
#include "Sync/MutexUsage.h"
#include "basisu_transcoder.h"

Optional<Media::StaticImage> Media::KTX2Decoder::Decode(Data::ByteArrayR data)
{
	if (data.GetSize() == 0 || data.GetSize() > 536870912) return nullptr;
	static Sync::Mutex initMutex;
	static Bool initialized = false;
	{
		Sync::MutexUsage usage(initMutex);
		if (!initialized)
		{
			basist::basisu_transcoder_init();
			initialized = true;
		}
	}
	basist::ktx2_transcoder transcoder;
	if (!transcoder.init(data.Arr().Ptr(), (UInt32)data.GetSize()) || transcoder.get_faces() != 1 ||
		transcoder.get_layers() > 1 || transcoder.get_header().m_pixel_depth != 0) return nullptr;
	UIntOS width = transcoder.get_width();
	UIntOS height = transcoder.get_height();
	if (width == 0 || height == 0 || width > 536870912 / 4 || height > 536870912 / 4 / width ||
		!transcoder.start_transcoding() || transcoder.is_video()) return nullptr;
	NN<Media::StaticImage> image;
	NEW_CLASSNN(image, Media::StaticImage(Math::Size2D<UIntOS>(width, height), 0, 32, Media::PF_B8G8R8A8, 0,
		Media::ColorProfile(Media::ColorProfile::CPT_SRGB), Media::ColorProfile::YUVT_UNKNOWN,
		transcoder.get_has_alpha() ? Media::AT_ALPHA : Media::AT_ALPHA_ALL_FF, Media::YCOFST_C_CENTER_LEFT));
	if (!transcoder.transcode_image_level(0, 0, 0, image->data.Ptr(), (UInt32)(width * height), basist::transcoder_texture_format::cTFRGBA32))
	{
		image.Delete();
		return nullptr;
	}
	for (UIntOS i = 0; i < width * height; i++)
	{
		UInt8 red = image->data[i * 4];
		image->data[i * 4] = image->data[i * 4 + 2];
		image->data[i * 4 + 2] = red;
	}
	return image;
}
