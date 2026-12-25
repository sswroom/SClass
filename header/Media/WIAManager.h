//require wiaguid.lib
#ifndef _SM_MEDIA_WIAMANAGER
#define _SM_MEDIA_WIAMANAGER
#include "Data/ArrayListStringNN.h"

namespace Media
{
	class WIADevice;

	class WIAManager
	{
	private:
		void *pWiaDevMgr;
		NN<Data::ArrayListStringNN> devNames;
		NN<Data::ArrayListStringNN> devIds;
	public:
		WIAManager();
		~WIAManager();

		UIntOS GetDeviceCount();
		Optional<Text::String> GetDeviceName(UIntOS index);
		Optional<WIADevice> CreateDevice(UIntOS index);
	};

	class WIADevice
	{
	private:
		void *pWiaItem;
	public:
		WIADevice(void *pWiaItem);
		~WIADevice();
	};
}
#endif