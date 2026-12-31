#include "Stdafx.h"
#include "MyMemory.h"
#include "IO/GPSNMEA.h"
#include "Math/Math_C.h"
#include "Sync/RWMutexUsage.h"
#include "Sync/SimpleThread.h"
#include "Sync/ThreadUtil.h"
#include "Text/MyString.h"
#include "Text/MyStringFloat.h"
#include "Text/StringBuilderUTF8.h"
#include "Text/UTF8Reader.h"

void IO::GPSNMEA::ParseUnknownCmd(Text::CStringZ cmd)
{
}

IO::GPSNMEA::ParseStatus IO::GPSNMEA::ParseNMEALine(Text::CStringZ line, NN<Map::GPSTrack::GPSRecord3> record, NN<SateRecord> sateRec)
{
	Text::CStringNZ sarr[32];
	UIntOS scnt;
	if (line.leng <= 3)
	{
		return ParseStatus::NotNMEA;
	}
	if (line.v[line.leng - 3] != '*' || line.v[0] != '$')
	{
		return ParseStatus::NotNMEA;
	}
	else
	{
		UTF8Char c = 0;
		UnsafeArray<const UTF8Char> sptr2 = &line.v[1];
		while (sptr2 < &line.v[line.leng - 3])
		{
			c = c ^ *sptr2++;
		}
		if (c != Text::StrHex2UInt8C(&line.v[line.leng - 2]))
		{
			return ParseStatus::NotNMEA;
		}
	}

	if (line.StartsWith(UTF8STRC("$GPGGA")))
	{
		scnt = line.Split(sarr, 32, ',');
		if (scnt >= 15)
		{
			record->valid = sarr[6].ToInt32() != 0;
			record->nSateUsed = (UInt8)sarr[7].ToUInt32();
			if (record->valid)
			{
				record->altitude = sarr[9].ToDoubleOr(0);
			}
		}
		return ParseStatus::Handled;
	}
	else if (line.StartsWith(UTF8STRC("$GPGSA")))
	{
		scnt = line.Split(sarr, 32, ',');
		if (scnt >= 18)
		{
			UInt8 nSateGPS = 0;
			UInt8 nSateSBAS = 0;
			UInt8 nSateGLO = 0;
			UInt32 prn;
			UIntOS i = 15;
			while (i-- > 3)
			{
				if (sarr[i].leng != 0)
				{
					prn = sarr[i].ToUInt32();
					if (prn <= 32)
					{
						nSateGPS++;
					}
					else if (prn <= 64)
					{
						nSateSBAS++;
					}
					else if (prn <= 96)
					{
						nSateGLO++;
					}
				}
			}
			record->nSateUsedGPS = nSateGPS;
			record->nSateUsedSBAS = nSateSBAS;
			record->nSateUsedGLO = nSateGLO;
		}
		return ParseStatus::Handled;
	}
	else if (line.StartsWith(UTF8STRC("$GPGSV")))
	{
		scnt = line.Split(sarr, 32, ',');
		if (scnt >= 4)
		{
			UInt32 nSateView = sarr[3].ToUInt32();
			if (nSateView > record->nSateViewGPS)
			{
				record->nSateViewGPS = (UInt8)nSateView;
			}
			if (nSateView == record->nSateViewGPS)
			{
				UIntOS i = 4;
				UIntOS j;
				while (i + 4 < scnt)
				{
					j = sateRec->sateCnt;
					sateRec->sates[j].sateType = SateType::GPS;
					sateRec->sates[j].prn = (UInt8)sarr[i].ToUInt32();
					sateRec->sates[j].elev = (UInt8)sarr[i + 1].ToUInt32();
					sarr[i + 2].ToUInt16S(sateRec->sates[j].azimuth, 0);
					if (sarr[i + 3].leng > 0)
					{
						sateRec->sates[j].snr = (Int8)sarr[i + 3].ToInt32();
					}
					else
					{
						sateRec->sates[j].snr = -1;
					}

					sateRec->sateCnt++;
					i += 4;
				}
			}
		}
		return ParseStatus::Handled;
	}
	else if (line.StartsWith(UTF8STRC("$GLGSV")))
	{
		scnt = line.Split(sarr, 32, ',');
		if (scnt >= 4)
		{
			record->nSateViewGLO = (UInt8)sarr[3].ToUInt32();
		}
		return ParseStatus::Handled;
	}
	else if (line.StartsWith(UTF8STRC("$GAGSV")))
	{
		scnt = line.Split(sarr, 32, ',');
		if (scnt >= 4)
		{
			record->nSateViewGA = (UInt8)sarr[3].ToUInt32();
		}
		return ParseStatus::Handled;
	}
	else if (line.StartsWith(UTF8STRC("$GQGSV")))
	{
		scnt = line.Split(sarr, 32, ',');
		if (scnt >= 4)
		{
			record->nSateViewQZSS = (UInt8)sarr[3].ToUInt32();
		}
		return ParseStatus::Handled;
	}
	else if (line.StartsWith(UTF8STRC("$GBGSV")))
	{
		scnt = line.Split(sarr, 32, ',');
		if (scnt >= 4)
		{
			record->nSateViewBD = (UInt8)sarr[3].ToUInt32();
		}
		return ParseStatus::Handled;
	}
	else if (line.StartsWith(UTF8STRC("$BDGSV")))
	{
		scnt = line.Split(sarr, 32, ',');
		if (scnt >= 4)
		{
			record->nSateViewBD = (UInt8)sarr[3].ToUInt32();
		}
		return ParseStatus::Handled;
	}
	else if (line.StartsWith(UTF8STRC("$GPVTG")))
	{
		scnt = line.Split(sarr, 32, ',');
		return ParseStatus::Handled;
	}
	else if (line.StartsWith(UTF8STRC("$GPRMC")))
	{
		scnt = line.Split(sarr, 32, ',');
		if (scnt >= 12)
		{
			Int32 d;
			Int32 d2;
			Int32 d3;
			Double t;
			Int32 it;
			Int32 t2;
			Int32 t3;
			Int32 deg;
			Double ddeg;
			record->speed = sarr[7].ToDoubleOr(0);
			record->heading = sarr[8].ToDoubleOr(0);
			record->valid = (sarr[2].leng > 0 && sarr[2].v[0] == 'A');
			d = sarr[9].ToInt32();
			t = sarr[1].ToDoubleOr(0);
			it = (Int32)t;
			d2 = d / 100;
			d3 = d2 / 100;
			t2 = it / 100;
			t3 = t2 / 100;

			Data::DateTime dt;
			dt.SetCurrTimeUTC();
			dt.SetYear((UInt16)(dt.GetYear() - 5));
			Data::TimeInstant minTime = dt.ToInstant();
			dt.SetCurrTimeUTC();
			dt.SetYear((UInt16)(dt.GetYear() + 1));
			Data::TimeInstant maxTime = dt.ToInstant();

			dt.SetValue((UInt16)((d % 100) + 2000), d2 % 100, d3, t3, t2 % 100, it % 100, Double2Int32((t - it) * 1000));
			record->recTime = dt.ToInstant();
			while (record->recTime < minTime)
			{
				record->recTime.sec += 619315200; //7168 days
			}
			while (record->recTime > maxTime)
			{
				record->recTime.sec -= 619315200; //7168 days
			}

			if (sarr[4].leng > 0 && (sarr[4].v[0] == 'N' || sarr[4].v[0] == 'S') && sarr[6].leng > 0 && (sarr[6].v[0] == 'E' || sarr[6].v[0] == 'W'))
			{
				ddeg = sarr[3].ToDoubleOrNAN();
				deg = (Int32)(ddeg / 100);
				ddeg = deg + (ddeg - deg * 100) / 60;
				if (sarr[4].v[0] == 'S')
				{
					ddeg = -ddeg;
				}
				record->pos.SetLat(ddeg);

				ddeg = sarr[5].ToDoubleOrNAN();
				deg = (Int32)(ddeg / 100);
				ddeg = deg + (ddeg - deg * 100) / 60;
				if (sarr[6].leng > 0 && sarr[6].v[0] == 'W')
				{
					ddeg = -ddeg;
				}
				record->pos.SetLon(ddeg);
			}
			return ParseStatus::NewRecord;
		}
		else
		{
			return ParseStatus::Unsupported;
		}
	}
	else
	{
		return ParseStatus::Unsupported;
	}
}

UInt32 __stdcall IO::GPSNMEA::NMEAThread(AnyType userObj)
{
	NN<IO::GPSNMEA> me = userObj.GetNN<IO::GPSNMEA>();
	UTF8Char sbuff[8200];
	UnsafeArray<UTF8Char> sptr;
	Map::GPSTrack::GPSRecord3 record;
	SateRecord sateRec;

	MemClear(&record, sizeof(record));
	MemClear(&sateRec, sizeof(sateRec));
	me->threadRunning = true;
	{
		Text::UTF8Reader reader(me->stm);

		while (!me->threadToStop)
		{
			if (reader.ReadLine(sbuff, 8192).SetTo(sptr) && (sptr - sbuff) > 3)
			{
				if (me->cmdHdlr)
				{
					me->cmdHdlr(me->cmdHdlrObj, sbuff, (UIntOS)(sptr - sbuff));
				}
				ParseStatus ps = ParseNMEALine(CSTRZP(sbuff, sptr), record, sateRec);
				switch (ps)
				{
				case ParseStatus::NotNMEA:
					break;
				case ParseStatus::Unsupported:
					me->ParseUnknownCmd(CSTRZP(sbuff, sptr));
					break;
				case ParseStatus::NewRecord:
					{
						Sync::RWMutexUsage mutUsage(me->hdlrMut, false);
						UIntOS i = me->hdlrList.GetCount();
						while (i-- > 0)
						{
							Data::CallbackStorage<LocationHandler> cb = me->hdlrList.GetItem(i);
							cb.func(cb.userObj, record, Data::DataArray<SateStatus>(sateRec.sates, sateRec.sateCnt));
						}
						mutUsage.EndUse();
						MemClear(&record, sizeof(record));
						sateRec.sateCnt = 0;
						break;
					}
				case ParseStatus::Handled:
				default:
					break;
				}
			}
			else
			{
				Sync::SimpleThread::Sleep(10);
			}
		}
	}
	me->threadRunning = false;
	return 0;
}

IO::GPSNMEA::GPSNMEA(NN<IO::Stream> stm, Bool relStm)
{
	this->stm = stm;
	this->relStm = relStm;
	this->cmdHdlr = 0;
	this->cmdHdlrObj = 0;
	this->threadRunning = false;
	this->threadToStop = false;

	Sync::ThreadUtil::Create(NMEAThread, this);
	while (!this->threadRunning)
	{
		Sync::SimpleThread::Sleep(10);
	}
}

IO::GPSNMEA::~GPSNMEA()
{
	this->threadToStop = true;
	this->stm->Close();
	while (this->threadRunning)
	{
		Sync::SimpleThread::Sleep(10);
	}
	if (this->relStm)
	{
		this->stm.Delete();
		this->relStm = false;
	}
}

Bool IO::GPSNMEA::IsDown()
{
	return this->stm->IsDown();
}

void IO::GPSNMEA::RegisterLocationHandler(LocationHandler hdlr, AnyType userObj)
{
	Sync::RWMutexUsage mutUsage(this->hdlrMut, true);
	this->hdlrList.Add({hdlr, userObj});
}

void IO::GPSNMEA::UnregisterLocationHandler(LocationHandler hdlr, AnyType userObj)
{
	Sync::RWMutexUsage mutUsage(this->hdlrMut, true);
	UIntOS i = this->hdlrList.GetCount();
	while (i-- > 0)
	{
		Data::CallbackStorage<LocationHandler> cb = this->hdlrList.GetItem(i);
		if (cb.func == hdlr && cb.userObj == userObj)
		{
			this->hdlrList.RemoveAt(i);
			break;
		}
	}
}

void IO::GPSNMEA::ErrorRecover()
{
	this->stm->Recover();
}

Map::LocationService::ServiceType IO::GPSNMEA::GetServiceType()
{
	return Map::LocationService::ST_NMEA;
}

void IO::GPSNMEA::HandleCommand(CommandHandler cmdHdlr, AnyType userObj)
{
	this->cmdHdlrObj = userObj;
	this->cmdHdlr = cmdHdlr;
}

UIntOS IO::GPSNMEA::GenNMEACommand(Text::CStringNZ cmd, UnsafeArray<UInt8> buff)
{
	UIntOS size;
	UInt8 chk;
	UIntOS i;
	if (cmd.leng == 0 || cmd.v[0] != '$')
		return 0;
	size = (UIntOS)(cmd.ConcatTo(buff) - buff);
	i = size;
	chk = 0;
	while (i-- > 1)
	{
		chk ^= buff[i];
	}
	buff[size] = '*';
	Text::StrHexByte(&buff[size + 1], chk);
	buff[size + 3] = 13;
	buff[size + 4] = 10;
	return size + 5;
}

NN<Map::GPSTrack> IO::GPSNMEA::NMEA2Track(NN<IO::Stream> stm, Text::CStringZ sourceName)
{
	NN<Map::GPSTrack> trk;
	Map::GPSTrack::GPSRecord3 record;
	SateRecord sateRec;
	Text::StringBuilderUTF8 sb;
	ParseStatus ps;
	MemClear(&record, sizeof(record));
	MemClear(&sateRec, sizeof(sateRec));
	NEW_CLASSNN(trk, Map::GPSTrack(sourceName, true, 65001, sourceName));
	Text::UTF8Reader reader(stm);
	while (true)
	{
		sb.ClearStr();
		if (!reader.ReadLine(sb, 1024))
		{
			break;
		}
		ps = ParseNMEALine(sb.ToCString(), record, sateRec);
		if (ps == ParseStatus::NewRecord)
		{
			trk->AddRecord(record);
			MemClear(&record, sizeof(record));
		}
	}
	return trk;
}
