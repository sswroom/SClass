#include "Stdafx.h"
#include "Core/Core.h"
#include "SSWR/OrganWeb/OrganWebCommon.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	SSWR::OrganWeb::UserFileInfo file;
	Data::Timestamp deleted(CSTR("2026-01-01T00:00:00Z"), 0);
	file.deleteTime = nullptr;
	if (file.IsDeleteExpired(deleted.AddDay(31)))
		return 1;
	file.deleteTime = deleted;
	if (file.IsDeleteExpired(Data::Timestamp(deleted.AddDay(30).ToTicks() - 1, 0)))
		return 2;
	if (file.IsDeleteExpired(deleted.AddDay(30)))
		return 3;
	if (!file.IsDeleteExpired(deleted.AddDay(30).AddMS(1)))
		return 4;
	if (!file.IsDeleteExpired(Data::Timestamp(CSTR("2026-01-31T08:00:00.001+08:00"), 0)))
		return 5;
	file.deleteTime = nullptr;
	if (file.IsDeleteExpired(deleted.AddDay(365)))
		return 6;
	return 0;
}
