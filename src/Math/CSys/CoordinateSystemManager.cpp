#include "Stdafx.h"
#include "MyMemory.h"
#include "IO/FileStream.h"
#include "Math/Math_C.h"
#include "Math/CSys/CassiniSoldnerCoordinateSystem.h"
#include "Math/CSys/CoordinateSystemManager.h"
#include "Math/CSys/GeographicCoordinateSystem.h"
#include "Math/CSys/MercatorProjectedCoordinateSystem.h"
#include "Math/CSys/Mercator1SPProjectedCoordinateSystem.h"
#include "Math/CSys/PolyconicProjectedCoordinateSystem.h"
#include "Text/Encoding.h"
#include "Text/MyString.h"
#include "Text/MyStringFloat.h"

#define VERBOSE
#if defined(VERBOSE)
#include <stdio.h>
#endif

Math::CSys::CoordinateSystemManager::SpheroidInfo Math::CSys::CoordinateSystemManager::spheroidSRID[] = {
//	{srid, Math::EarthEllipsoid::EarthEllipsoidType, name}
	{7001, Math::EarthEllipsoid::EET_AIRY1830,       UTF8STRC("Airy 1830")},
	{7002, Math::EarthEllipsoid::EET_AIRYM1849,      UTF8STRC("Airy Modified 1849")},
	{7003, Math::EarthEllipsoid::EET_AUSTRALIAN1966, UTF8STRC("Australian National Spheroid")},
	{7004, Math::EarthEllipsoid::EET_BESSEL1841,     UTF8STRC("Bessel 1841")},
	{7005, Math::EarthEllipsoid::EET_BESSELMOD,      UTF8STRC("Bessel Modified")},
	{7006, Math::EarthEllipsoid::EET_BESSELNAMIBIA,  UTF8STRC("Bessel Namibia")},
	{7007, Math::EarthEllipsoid::EET_CLARKE1858,     UTF8STRC("Clarke 1858")},
	{7008, Math::EarthEllipsoid::EET_CLARKE1866,     UTF8STRC("Clarke 1866")},
	{7009, Math::EarthEllipsoid::EET_CLARKE1866M,    UTF8STRC("Clarke 1866 Michigan")},
	{7010, Math::EarthEllipsoid::EET_CLARKE1880B,    UTF8STRC("Clarke 1880 (Benoit)")},
	{7011, Math::EarthEllipsoid::EET_CLARKE1880I,    UTF8STRC("Clarke 1880 (IGN)")},
	{7012, Math::EarthEllipsoid::EET_CLARKE1880R,    UTF8STRC("Clarke 1880 (RGS)")},
	{7013, Math::EarthEllipsoid::EET_CLARKE1880A,    UTF8STRC("Clarke 1880 (Arc)")},
	{7014, Math::EarthEllipsoid::EET_CLARKE1880S,    UTF8STRC("Clarke 1880 (SGA 1922)")},
	{7015, Math::EarthEllipsoid::EET_EVEREST1830A,   UTF8STRC("Everest 1830 (1937 Adjustment)")},
	{7016, Math::EarthEllipsoid::EET_EVEREST1830N,   UTF8STRC("Everest 1830 (1967 Definition)")},
	{7018, Math::EarthEllipsoid::EET_EVEREST1830M,   UTF8STRC("Everest 1830 Modified")},
	{7019, Math::EarthEllipsoid::EET_GRS80,          UTF8STRC("GRS 1980")},
	{7022, Math::EarthEllipsoid::EET_INTL1924,       UTF8STRC("International 1924")},
	{7030, Math::EarthEllipsoid::EET_WGS84,          UTF8STRC("WGS 84")},
	{7050, Math::EarthEllipsoid::EET_SAM1969,        UTF8STRC("GRS 1967 Modified")},
};

Math::CSys::CoordinateSystemManager::DatumInfo Math::CSys::CoordinateSystemManager::datumSRID[] = {
//	{srid, spheroid,"name", x0, y0, z0, cX, cY, cZ, xAngle, yAngle, zAngle, scale},
	{1025,  7050,  UTF8STRC("Taiwan_Datum_1967"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
	{1026,  7019,  UTF8STRC("Taiwan_Datum_1997"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
	{1207,  7022,  UTF8STRC("Macao_1920"), -2361554.788, 5417536.177, 2391608.926, -202.865, -303.990, -155.873, -34.079, 76.126, 32.660, 6.096, Math::Unit::Angle::AU_ARCSECOND},
	{6236,  7022,  UTF8STRC("Hu_Tzu_Shan_1950"), 0, 0, 0, -637, -549, -203, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
	{6326,  7030,  UTF8STRC("WGS_1984"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
	{6600,  7012,  UTF8STRC("Anguilla_1957"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
	{6601,  7012,  UTF8STRC("Antigua_1943"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
	{6602,  7012,  UTF8STRC("Dominica_1945"), 0, 0, 0, 725, 685, 536, 0, 0, 0, 0, Math::Unit::Angle::AU_ARCSECOND},
	{6603,  7012,  UTF8STRC("Grenada_1953"), 0, 0, 0, 72, 213.7, 93, 0, 0, 0, 0, Math::Unit::Angle::AU_ARCSECOND},
	{6611,  7022,  UTF8STRC("Hong_Kong_1980"), 0, 0, 0, -162.619, -276.959, -161.764, 0.067753, -2.24365, -1.15883, -1.09425, Math::Unit::Angle::AU_ARCSECOND},
	{6738,  7007,  UTF8STRC("Hong_Kong_1963"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
};

Math::CSys::CoordinateSystemManager::GeogcsSRInfo Math::CSys::CoordinateSystemManager::geogcsSRID[] = {
//	{srid,  datum, name,    primem,   unit},
	{3821,  1025,  UTF8STRC("TWD67"), CoordinateSystem::PT_GREENWICH, CoordinateSystem::UT_DEGREE, 0.0174532925199433, true},
	{3824,  1026,  UTF8STRC("TWD97"), CoordinateSystem::PT_GREENWICH, CoordinateSystem::UT_DEGREE, 0.0174532925199433, true},
	{4236,  6236,  UTF8STRC("Hu Tzu Shan 1950"), CoordinateSystem::PT_GREENWICH, CoordinateSystem::UT_DEGREE, 0.0174532925199433, true},
	{4326,  6326,  UTF8STRC("WGS 84"), CoordinateSystem::PT_GREENWICH, CoordinateSystem::UT_DEGREE, 0.0174532925199433, true},
	{4600,  6600,  UTF8STRC("Anguilla 1957"), CoordinateSystem::PT_GREENWICH, CoordinateSystem::UT_DEGREE, 0.0174532925199433, true},
	{4601,  6601,  UTF8STRC("Antigua 1943"), CoordinateSystem::PT_GREENWICH, CoordinateSystem::UT_DEGREE, 0.0174532925199433, true},
	{4602,  6602,  UTF8STRC("Dominica 1945"), CoordinateSystem::PT_GREENWICH, CoordinateSystem::UT_DEGREE, 0.0174532925199433, true},
	{4603,  6603,  UTF8STRC("Grenada 1953"), CoordinateSystem::PT_GREENWICH, CoordinateSystem::UT_DEGREE, 0.0174532925199433, true},
	{4611,  6611,  UTF8STRC("Hong Kong 1980"), CoordinateSystem::PT_GREENWICH, CoordinateSystem::UT_DEGREE, 0.0174532925199433, true},
	{4738,  6738,  UTF8STRC("Hong Kong 1963"), CoordinateSystem::PT_GREENWICH, CoordinateSystem::UT_DEGREE, 0.0174532925199433, true},
	{8428,  1207,  UTF8STRC("Macau_2009"), CoordinateSystem::PT_GREENWICH, CoordinateSystem::UT_DEGREE, 0.0174532925199433, true},
};

Math::CSys::CoordinateSystemManager::ProjcsSRInfo Math::CSys::CoordinateSystemManager::projcsSRID[] = {
//	{srid,   geogcsSRID, csysType, projName, falseEasting, falseNorthing, centralMeridian, latitudeOfOrigin, scaleFactor, unit};
	{2000,   4600, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Anguilla 1957 / British West Indies Grid"), 400000, 0, -62, 0, 0.9995, CoordinateSystem::UT_METRE},
	{2001,   4601, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Antigua 1943 / British West Indies Grid"), 400000, 0, -62, 0, 0.9995, CoordinateSystem::UT_METRE},
	{2002,   4602, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Dominica 1945 / British West Indies Grid"), 400000, 0, -62, 0, 0.9995, CoordinateSystem::UT_METRE},
	{2003,   4603, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Grenada 1953 / British West Indies Grid"), 400000, 0, -62, 0, 0.9995, CoordinateSystem::UT_METRE},
	{2326,   4611, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Hong Kong 1980 Grid System"), 836694.05, 819069.80, 114.17855555555555555555555555556, 22.312133333333333333333333333333, 1, CoordinateSystem::UT_METRE},
	{3407,   4738, CoordinateSystem::CoordinateSystemType::CassiniSoldner,    UTF8STRC("Hong Kong 1963 Grid System"), 132033.92, 62565.96, 114.178555555556, 22.3121333333333, 1, CoordinateSystem::UT_CLARKE_FOOT},
	{3825,   3824, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("TWD97 / TM2 zone 119"), 250000.00, 0.00, 119.0, 0, 0.9999, CoordinateSystem::UT_METRE},
	{3826,   3824, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("TWD97 / TM2 zone 121"), 250000.00, 0.00, 121.0, 0, 0.9999, CoordinateSystem::UT_METRE},
	{3827,   3821, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("TWD67 / TM2 zone 119"), 250000.00, 0.00, 121.0, 0, 0.9999, CoordinateSystem::UT_METRE},
	{3828,   3821, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("TWD67 / TM2 zone 121"), 250000.00, 0.00, 121.0, 0, 0.9999, CoordinateSystem::UT_METRE},
	{3857,   4326, CoordinateSystem::CoordinateSystemType::Mercator1SPProjected, UTF8STRC("WGS 84 / Pseudo-Mercator"), 0, 0, 0, 0, 1, CoordinateSystem::UT_METRE},
	{8432,   8428, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Macau Grid"), 20000.00, 20000.00, 113.53646944444444444444444444444, 22.21239722222222222222222222222222, 1, CoordinateSystem::UT_METRE},
	{102100, 4326, CoordinateSystem::CoordinateSystemType::Mercator1SPProjected, UTF8STRC("WGS 84 / Pseudo-Mercator"), 0, 0, 0, 0, 1, CoordinateSystem::UT_METRE},
	{102140, 4611, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Hong Kong 1980 Grid System"), 836694.05, 819069.80, 114.17855555555555555555555555556, 22.312133333333333333333333333333, 1, CoordinateSystem::UT_METRE},
	{900913, 4326, CoordinateSystem::CoordinateSystemType::Mercator1SPProjected, UTF8STRC("Google_Maps_Global_Mercator"), 0, 0, 0, 0, 1, CoordinateSystem::UT_METRE},
};

Math::CSys::CoordinateSystemManager::SpatialRefInfo Math::CSys::CoordinateSystemManager::srInfoList[] = {
//	{id,     csysType, projName};
	{1025,   SRT_DATUM,  OT_EPSG,  "Taiwan_Datum_1967"},
	{1026,   SRT_DATUM,  OT_EPSG,  "Taiwan_Datum_1997"},
	{2000,   SRT_PROJCS, OT_EPSG,  "Anguilla 1957 / British West Indies Grid"},
	{2001,   SRT_PROJCS, OT_EPSG,  "Antigua 1943 / British West Indies Grid"},
	{2002,   SRT_PROJCS, OT_EPSG,  "Dominica 1945 / British West Indies Grid"},
	{2003,   SRT_PROJCS, OT_EPSG,  "Grenada 1953 / British West IndMath::CoordinateSystem::CoordinateSystemType::GEOGRAPHICruger CM 114E"},
	{2326,   SRT_PROJCS, OT_EPSG,  "Hong Kong 1980 Grid System", 113.76, 22.13, 114.51, 22.58},
	{3407,   SRT_PROJCS, OT_EPSG,  "Hong Kong 1963 Grid System", -9642.96, -3600.1, 244224.61, 160078.49},
	{3821,   SRT_GEOGCS, OT_EPSG,  "TWD67", 114.32, 17.36, 123.61, 26.96},
	{3824,   SRT_GEOGCS, OT_EPSG,  "TWD97", 114.32, 17.36, 123.61, 26.96},
	{3825,   SRT_PROJCS, OT_EPSG,  "TWD97 / TM2 zone 119", 114.32, 17.36, 123.61, 26.96},
	{3826,   SRT_PROJCS, OT_EPSG,  "TWD97 / TM2 zone 121", 114.32, 17.36, 123.61, 26.96},
	{3827,   SRT_PROJCS, OT_EPSG,  "TWD67 / TM2 zone 119", 119.25, 23.13, 119.78, 23.82},
	{3828,   SRT_PROJCS, OT_EPSG,  "TWD67 / TM2 zone 121", 119.99, 21.87, 122.06, 25.34},
	{3857,   SRT_PROJCS, OT_EPSG,  "WGS 84 / Pseudo-Mercator", -180.0, -85.05113, -180.0, -85.05113},
	{4236,   SRT_GEOGCS, OT_EPSG,  "Hu Tzu Shan 1950", 119.25, 21.87, 122.06, 25.34},
	{4326,   SRT_GEOGCS, OT_EPSG,  "WGS 84", -180.0, -90.0, 180.0, 90.0},
	{4600,   SRT_GEOGCS, OT_EPSG,  "Anguilla 1957", -63.22, 18.11, -62.92, 18.33},
	{4601,   SRT_GEOGCS, OT_EPSG,  "Antigua 1943", -61.95, 16.94, -61.61, 17.22},
	{4602,   SRT_GEOGCS, OT_EPSG,  "Dominica 1945", -61.55, 15.14, -61.2, 15.69},
	{4603,   SRT_GEOGCS, OT_EPSG,  "Grenada 1953", -61.84, 11.94, -61.54, 12.29},
	{4611,   SRT_GEOGCS, OT_EPSG,  "Hong Kong 1980", 113.76, 22.13, 114.51, 22.58},
	{4738,   SRT_GEOGCS, OT_EPSG,  "Hong Kong 1963", 113.76, 22.13, 114.51, 22.58},
	{6236,   SRT_DATUM,  OT_EPSG,  "Hu_Tzu_Shan_1950", 119.25, 21.87, 122.06, 25.34},
	{6326,   SRT_DATUM,  OT_EPSG,  "WGS_1984"},
	{6600,   SRT_DATUM,  OT_EPSG,  "Anguilla_1957"},
	{6601,   SRT_DATUM,  OT_EPSG,  "Antigua_1943"},
	{6602,   SRT_DATUM,  OT_EPSG,  "Dominica_1945"},
	{6603,   SRT_DATUM,  OT_EPSG,  "Grenada_1953"},
	{6611,   SRT_DATUM,  OT_EPSG,  "Hong_Kong_1980"},
	{6738,   SRT_DATUM,  OT_EPSG,  "Hong_Kong_1963"},
	{7007,   SRT_SPHERO, OT_EPSG,  "Clarke 1858"},
	{7012,   SRT_SPHERO, OT_EPSG,  "Clarke 1880 (RGS)"},
	{7019,   SRT_SPHERO, OT_EPSG,  "GRS 1980"},
	{7022,   SRT_SPHERO, OT_EPSG,  "International 1924"},
	{7030,   SRT_SPHERO, OT_EPSG,  "WGS 84"},
	{7050,   SRT_SPHERO, OT_EPSG,  "GRS 1967 Modified"},
	{8428,   SRT_GEOGCS, OT_EPSG,  "Macau_2009"},
	{8432,   SRT_PROJCS, OT_EPSG,  "Macau Grid", 113.52, 22.06, 113.68, 22.23},
	{8901,   SRT_PRIMEM, OT_EPSG,  "Greenwich"},
	{9001,   SRT_UNIT,   OT_EPSG,  "metre"},
	{9005,   SRT_UNIT,   OT_EPSG,  "Clarke's foot"},
	{9122,   SRT_UNIT,   OT_EPSG,  "degree"},
	{102100, SRT_PROJCS, OT_EPSG,  "WGS 84 / Pseudo-Mercator", -180.0, -85.05113, -180.0, -85.05113},
	{102140, SRT_PROJCS, OT_EPSG,  "Hong Kong 1980 Grid System", 113.76, 22.13, 114.51, 22.58},
	{900913, SRT_PROJCS, OT_EPSG,  "Google Maps Global Mercator", -180.0, -85.05113, -180.0, -85.05113},
};

Math::CSys::CoordinateSystemManager::DatumInfo Math::CSys::CoordinateSystemManager::datumList[] = {
//	{srid, spheroid,"name", x0, y0, z0, cX, cY, cZ, xAngle, yAngle, zAngle, scale},
	{0,     0,     UTF8STRC("AIRY_1830"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
	{6600,  7012,  UTF8STRC("Anguilla_1957"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
	{6601,  7012,  UTF8STRC("Antigua_1943"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
	{0,     0,     UTF8STRC("Beijing_1954"), 0, 0, 0, 15.8, -154.4, -82.3, 0, 0, 0, 0, Math::Unit::Angle::AU_ARCSECOND},
	{6602,  7012,  UTF8STRC("Dominica_1945"), 0, 0, 0, 725, 685, 536, 0, 0, 0, 0, Math::Unit::Angle::AU_ARCSECOND},
	{6603,  7012,  UTF8STRC("Grenada_1953"), 0, 0, 0, 72, 213.7, 93, 0, 0, 0, 0, Math::Unit::Angle::AU_ARCSECOND},
	{0,     0,     UTF8STRC("CGCS2000"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
	{0,     0,     UTF8STRC("HONGKONG"), 0, 0, 0, -162.619, -276.959, -161.764, 0.067753 / 0.999998905754, -2.243648 / 0.999998905754, -1.158828 / 0.999998905754, -1.094246, Math::Unit::Angle::AU_ARCSECOND},
	{6611,  7022,  UTF8STRC("Hong_Kong_1980"), 0, 0, 0, -162.619, -276.959, -161.764, 0.067753 / 0.999998905754, -2.243648 / 0.999998905754, -1.158828 / 0.999998905754, -1.094246, Math::Unit::Angle::AU_ARCSECOND},
	{6236,  7022,  UTF8STRC("Hu_Tzu_Shan_1950"), 637, -549, -203, 0, 0, 0, 0, Math::Unit::Angle::AU_ARCSECOND},
	{1207,  7022,  UTF8STRC("Macau_2009"), -2361554.788, 5417536.177, 2391608.926, -202.865, -303.990, -155.873, -34.079, 76.126, 32.660, 6.096, Math::Unit::Angle::AU_ARCSECOND},
	{0,     0,     UTF8STRC("Montserrat_1958"), 0, 0, 0, 174, 159, 365, 0, 0, 0, 0, Math::Unit::Angle::AU_ARCSECOND},
	{0,     0,     UTF8STRC("St_Kitts_1955"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
	{0,     0,     UTF8STRC("St_Lucia_1955"), 0, 0, 0, -149, 128, 296, 0, 0, 0, 0, Math::Unit::Angle::AU_ARCSECOND},
	{0,     0,     UTF8STRC("St_Lucia_1955"), 0, 0, 0, 195.671, 332.517, 274.607, 0, 0, 0, 0, Math::Unit::Angle::AU_ARCSECOND},
	{1025,  7050,  UTF8STRC("Taiwan_1967"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_ARCSECOND},
	{1026,  7019,  UTF8STRC("Taiwan_1997"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
	{6326,  7030,  UTF8STRC("WGS_1984"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, Math::Unit::Angle::AU_RADIAN},
};

Math::CSys::CoordinateSystemManager::GeographicCSysInfo Math::CSys::CoordinateSystemManager::csysList[] = {
//	{"srid","geoName", datumName, eet},
	{4001, UTF8STRC("AIRY_1830"), UTF8STRC("AIRY_1830"), Math::EarthEllipsoid::EET_AIRY1830},
	{4002, UTF8STRC("AIRY_1830M"), UTF8STRC("AIRY_1830"), Math::EarthEllipsoid::EET_AIRY1830M},
	{4600, UTF8STRC("Anguilla 1957"), UTF8STRC("Anguilla_1957"), Math::EarthEllipsoid::EET_CLARKE1880R},
	{4601, UTF8STRC("Antigua 1943"), UTF8STRC("Antigua_1943"), Math::EarthEllipsoid::EET_CLARKE1880R},
	{4214, UTF8STRC("Beijing 1954"), UTF8STRC("Beijing_1954"), Math::EarthEllipsoid::EET_KRASSOVSKY1940},
	{4490, UTF8STRC("CGCS2000"), UTF8STRC("CGCS2000"), Math::EarthEllipsoid::EET_INTL1924},
	{4602, UTF8STRC("Dominica 1945"), UTF8STRC("Dominica_1945"), Math::EarthEllipsoid::EET_CLARKE1880R},
	{4603, UTF8STRC("Grenada 1953"), UTF8STRC("Grenada_1953"), Math::EarthEllipsoid::EET_CLARKE1880R},
	{4739, UTF8STRC("HONGKONG"), UTF8STRC("D_HONGKONG"), Math::EarthEllipsoid::EET_INTL1924},
	{4611, UTF8STRC("Hong Kong 1980"), UTF8STRC("Hong_Kong_1980"), Math::EarthEllipsoid::EET_INTL1924},
	{4236, UTF8STRC("Hu Tzu Shan 1950"), UTF8STRC("Hu_Tzu_Shan_1950"), Math::EarthEllipsoid::EET_INTL1924},
	{8428, UTF8STRC("Macau_2009"), UTF8STRC("Macau_2009"), Math::EarthEllipsoid::EET_INTL1924},
	{4604, UTF8STRC("Montserrat 1958"), UTF8STRC("Montserrat_1958"), Math::EarthEllipsoid::EET_CLARKE1880R},
	{4605, UTF8STRC("St. Kitts 1955"), UTF8STRC("St_Kitts_1955"), Math::EarthEllipsoid::EET_CLARKE1880R},
	{4606, UTF8STRC("St. Lucia 1955"), UTF8STRC("St_Lucia_1955"), Math::EarthEllipsoid::EET_CLARKE1880R},
	{4607, UTF8STRC("St. Vincent 1945"), UTF8STRC("St_Vincent_1945"), Math::EarthEllipsoid::EET_CLARKE1880R},
	{3821, UTF8STRC("Taiwan_1967"), UTF8STRC("Taiwan_1967"), Math::EarthEllipsoid::EET_SAM1969},
	{3824, UTF8STRC("Taiwan_1997"), UTF8STRC("Taiwan_1997"), Math::EarthEllipsoid::EET_GRS80},
	{4326, UTF8STRC("WGS 84"), UTF8STRC("WGS_1984"), Math::EarthEllipsoid::EET_WGS84},
	{4326, UTF8STRC("WGS_1984"), UTF8STRC("WGS_1984"), Math::EarthEllipsoid::EET_WGS84}
};

Math::CSys::CoordinateSystemManager::ProjectedCSysInfo Math::CSys::CoordinateSystemManager::pcsysList[] = {
//	{srid, projName, falseEasting, falseNorthing, centralMeridian, latitudeOfOrigin, scaleFactor, geoName};
	{2000, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Anguilla 1957 / British West Indies Grid"), 400000, 0, -62, 0, 0.9995, CoordinateSystem::UT_METRE, UTF8STRC("Anguilla 1957")},
	{2001, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Antigua 1943 / British West Indies Grid"), 400000, 0, -62, 0, 0.9995, CoordinateSystem::UT_METRE, UTF8STRC("Antigua 1943")},
	{2435, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Beijing 1954 / 3-degree Gauss-Kruger CM 114E"), 500000, 0, 114, 0, 1, CoordinateSystem::UT_METRE, UTF8STRC("Beijing 1954")},
	{2002, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Dominica 1945 / British West Indies Grid"), 400000, 0, -62, 0, 0.9995, CoordinateSystem::UT_METRE, UTF8STRC("Dominica 1945")},
	{2003, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Grenada 1953 / British West Indies Grid"), 400000, 0, -62, 0, 0.9995, CoordinateSystem::UT_METRE, UTF8STRC("Grenada 1953")},
	{3407, CoordinateSystem::CoordinateSystemType::CassiniSoldner,    UTF8STRC("Hong Kong 1963 Grid System"), 132033.92, 62565.96, 114.178555555556, 22.3121333333333, 1, CoordinateSystem::UT_CLARKE_FOOT, UTF8STRC("Hong Kong 1963")},
	{2326, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Hong Kong 1980 Grid System"), 836694.05, 819069.80, 114.17855555555555555555555555556, 22.312133333333333333333333333333, 1, CoordinateSystem::UT_METRE, UTF8STRC("Hong Kong 1980")},
	{29900, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Irish National Grid"), 200000, 250000, -8, 53.5, 1.000035, CoordinateSystem::UT_METRE, UTF8STRC("AIRY_1830M")},
	{8432, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Macau Grid"), 20000.00, 20000.00, 113.53646944444444444444444444444, 22.21239722222222222222222222222222, 1, CoordinateSystem::UT_METRE, UTF8STRC("Macau_2009")},
	{2004, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Montserrat 1958 / British West Indies Grid"), 400000, 0, -62, 0, 0.9995, CoordinateSystem::UT_METRE, UTF8STRC("Montserrat 1958")},
	{2005, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("St. Kitts 1955 / British West Indies Grid"), 400000, 0, -62, 0, 0.9995, CoordinateSystem::UT_METRE, UTF8STRC("St. Kitts 1955")},
	{2006, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("St. Lucia 1955 / British West Indies Grid"), 400000, 0, -62, 0, 0.9995, CoordinateSystem::UT_METRE, UTF8STRC("St. Lucia 1955")},
	{2006, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("St. Vincent 45 / British West Indies Grid"), 400000, 0, -62, 0, 0.9995, CoordinateSystem::UT_METRE, UTF8STRC("St. Vincent 1945")},
	{3827, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Taiwan 1967 Grid Zone 119"), 250000.00, 0.00, 119.0, 0, 0.9999, CoordinateSystem::UT_METRE, UTF8STRC("Taiwan_1967")},
	{3828, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Taiwan 1967 Grid Zone 121"), 250000.00, 0.00, 121.0, 0, 0.9999, CoordinateSystem::UT_METRE, UTF8STRC("Taiwan_1967")},
	{3825, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Taiwan 1997 Grid Zone 119"), 250000.00, 0.00, 119.0, 0, 0.9999, CoordinateSystem::UT_METRE, UTF8STRC("Taiwan_1997")},
	{3826, CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("Taiwan 1997 Grid Zone 121"), 250000.00, 0.00, 121.0, 0, 0.9999, CoordinateSystem::UT_METRE, UTF8STRC("Taiwan_1997")},
	{0,    CoordinateSystem::CoordinateSystemType::MercatorProjected, UTF8STRC("UK National Grid"), 400000, -100000, -2, 49, 0.9996012717, CoordinateSystem::UT_METRE, UTF8STRC("AIRY_1830")},
	{3857, CoordinateSystem::CoordinateSystemType::Mercator1SPProjected, UTF8STRC("WGS 84 / Pseudo-Mercator"), 0, 0, 0, 0, 1, CoordinateSystem::UT_METRE, UTF8STRC("WGS 84")}
};

Optional<const Math::CSys::CoordinateSystemManager::SpatialRefInfo> Math::CSys::CoordinateSystemManager::SRGetSpatialRef(UInt32 epsgId)
{
	IntOS i = 0;
	IntOS j = (IntOS)(sizeof(srInfoList) / sizeof(srInfoList[0])) - 1;
	IntOS k;
	while (i <= j)
	{
		k = (i + j) >> 1;
		if (srInfoList[k].srid > epsgId)
		{
			j = k - 1;
		}
		else if (srInfoList[k].srid < epsgId)
		{
			i = k + 1;
		}
		else
		{
			return &srInfoList[k];
		}
	}
#if defined(VERBOSE)
	printf("SRGetSpatialRef(%d) not found\r\n", epsgId);
#endif
	return nullptr;
}

UIntOS Math::CSys::CoordinateSystemManager::SRGetSpatialRefCount()
{
	return sizeof(srInfoList) / sizeof(srInfoList[0]);
}

Optional<const Math::CSys::CoordinateSystemManager::SpatialRefInfo> Math::CSys::CoordinateSystemManager::SRGetSpatialRefByIndex(UIntOS index)
{
	if (index >= SRGetSpatialRefCount())
		return nullptr;
	return &srInfoList[index];
}

Optional<const Math::CSys::CoordinateSystemManager::SpatialRefInfo> Math::CSys::CoordinateSystemManager::SRGetSpatialRefPrev(UInt32 epsgId)
{
	IntOS i = 0;
	IntOS j = (IntOS)(sizeof(srInfoList) / sizeof(srInfoList[0])) - 1;
	IntOS k;
	while (i <= j)
	{
		k = (i + j) >> 1;
		if (srInfoList[k].srid > epsgId)
		{
			j = k - 1;
		}
		else if (srInfoList[k].srid < epsgId)
		{
			i = k + 1;
		}
		else
		{
			if (k > 0)
			{
				return &srInfoList[k - 1];
			}
			return nullptr;
		}
	}
#if defined(VERBOSE)
	printf("SRGetSpatialRefPrev(%d) not found\r\n", epsgId);
#endif
	return nullptr;
}

Optional<const Math::CSys::CoordinateSystemManager::SpatialRefInfo> Math::CSys::CoordinateSystemManager::SRGetSpatialRefNext(UInt32 epsgId)
{
	IntOS lastInd;
	IntOS i = 0;
	IntOS j = lastInd = (IntOS)(sizeof(srInfoList) / sizeof(srInfoList[0])) - 1;
	IntOS k;
	while (i <= j)
	{
		k = (i + j) >> 1;
		if (srInfoList[k].srid > epsgId)
		{
			j = k - 1;
		}
		else if (srInfoList[k].srid < epsgId)
		{
			i = k + 1;
		}
		else
		{
			if (k < lastInd)
			{
				return &srInfoList[k + 1];
			}
			return nullptr;
		}
	}
#if defined(VERBOSE)
	printf("SRGetSpatialRefNext(%d) not found\r\n", epsgId);
#endif
	return nullptr;
}

Optional<const Math::CSys::CoordinateSystemManager::SpheroidInfo> Math::CSys::CoordinateSystemManager::SRGetSpheroid(UInt32 epsgId)
{
	IntOS i = 0;
	IntOS j = (IntOS)(sizeof(spheroidSRID) / sizeof(spheroidSRID[0])) - 1;
	IntOS k;
	while (i <= j)
	{
		k = (i + j) >> 1;
		if (spheroidSRID[k].srid > epsgId)
		{
			j = k - 1;
		}
		else if (spheroidSRID[k].srid < epsgId)
		{
			i = k + 1;
		}
		else
		{
			return &spheroidSRID[k];
		}
	}
#if defined(VERBOSE)
	printf("SRGetSpheroid(%d) not found\r\n", epsgId);
#endif
	return nullptr;
}

Optional<const Math::CSys::CoordinateSystemManager::DatumInfo> Math::CSys::CoordinateSystemManager::SRGetDatum(UInt32 epsgId)
{
	IntOS i = 0;
	IntOS j = (IntOS)(sizeof(datumSRID) / sizeof(datumSRID[0])) - 1;
	IntOS k;
	while (i <= j)
	{
		k = (i + j) >> 1;
		if (datumSRID[k].srid > epsgId)
		{
			j = k - 1;
		}
		else if (datumSRID[k].srid < epsgId)
		{
			i = k + 1;
		}
		else
		{
			return &datumSRID[k];
		}
	}
#if defined(VERBOSE)
	printf("SRGetDatum(%d) not found\r\n", epsgId);
#endif
	return nullptr;
}

Optional<const Math::CSys::CoordinateSystemManager::GeogcsSRInfo> Math::CSys::CoordinateSystemManager::SRGetGeogcsInfo(UInt32 epsgId)
{
	IntOS i = 0;
	IntOS j = (IntOS)(sizeof(geogcsSRID) / sizeof(geogcsSRID[0])) - 1;
	IntOS k;
	while (i <= j)
	{
		k = (i + j) >> 1;
		if (geogcsSRID[k].srid > epsgId)
		{
			j = k - 1;
		}
		else if (geogcsSRID[k].srid < epsgId)
		{
			i = k + 1;
		}
		else
		{
			return &geogcsSRID[k];
		}
	}
#if defined(VERBOSE)
	printf("SRGetGeogcsInfo(%d) not found\r\n", epsgId);
#endif
	return nullptr;
}

Optional<const Math::CSys::CoordinateSystemManager::ProjcsSRInfo> Math::CSys::CoordinateSystemManager::SRGetProjcsInfo(UInt32 epsgId)
{
	IntOS i = 0;
	IntOS j = (IntOS)(sizeof(projcsSRID) / sizeof(projcsSRID[0])) - 1;
	IntOS k;
	while (i <= j)
	{
		k = (i + j) >> 1;
		if (projcsSRID[k].srid > epsgId)
		{
			j = k - 1;
		}
		else if (projcsSRID[k].srid < epsgId)
		{
			i = k + 1;
		}
		else
		{
			return &projcsSRID[k];
		}
	}
#if defined(VERBOSE)
	printf("SRGetProjcsInfo(%d) not found\r\n", epsgId);
#endif
	return nullptr;
}

Bool Math::CSys::CoordinateSystemManager::SRAxisReversed(UInt32 epsgId)
{
	NN<const CoordinateSystemManager::SpatialRefInfo> info;
	if (SRGetSpatialRef(epsgId).SetTo(info))
	{
		if (info->srType == SRT_GEOGCS)
		{
			NN<const GeogcsSRInfo> geogcs;
			if (SRGetGeogcsInfo(epsgId).SetTo(geogcs))
			{
				return geogcs->reverseAxis;
			}
		}
	}
	return false;
}

Optional<Math::CSys::CoordinateSystem> Math::CSys::CoordinateSystemManager::SRCreateCSys(UInt32 epsgId)
{
	NN<const CoordinateSystemManager::SpatialRefInfo> info;
	if (SRGetSpatialRef(epsgId).SetTo(info))
	{
		Optional<CoordinateSystem> csys = nullptr;
		if (info->srType == SRT_PROJCS)
		{
			csys = SRCreateProjCSys(epsgId);
		}
		else if (info->srType == SRT_GEOGCS)
		{
			csys = SRCreateGeogCSys(epsgId);
		}
		return csys;
	}
#if defined(VERBOSE)
	printf("Unsupported SRID:%d\r\n", epsgId);
#endif
	return nullptr;
}

NN<Math::CSys::CoordinateSystem> Math::CSys::CoordinateSystemManager::SRCreateCSysOrDef(UInt32 epsgId)
{
	NN<CoordinateSystem> csys;
	if (SRCreateCSys(epsgId).SetTo(csys))
		return csys;
	else
		return CreateWGS84Csys();
}

Optional<Math::CSys::ProjectedCoordinateSystem> Math::CSys::CoordinateSystemManager::SRCreateProjCSys(UInt32 epsgId)
{
	NN<const CoordinateSystemManager::ProjcsSRInfo> projcs;
	if (!SRGetProjcsInfo(epsgId).SetTo(projcs))
	{
		return nullptr;
	}
	NN<GeographicCoordinateSystem> gcsys;
	if (!SRCreateGeogCSys(projcs->geogcsSRID).SetTo(gcsys))
	{
		return nullptr;
	}
	NN<ProjectedCoordinateSystem> csys;
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrUInt32(Text::StrConcatC(sbuff, UTF8STRC("EPSG:")), epsgId);
	if (projcs->csysType == CoordinateSystem::CoordinateSystemType::MercatorProjected || projcs->csysType == CoordinateSystem::CoordinateSystemType::GausskrugerProjected)
	{
		NEW_CLASSNN(csys, MercatorProjectedCoordinateSystem(CSTRZP(sbuff, sptr), projcs->srid, Text::CStringZ(projcs->projName, projcs->projNameLen), projcs->falseEasting, projcs->falseNorthing, projcs->centralMeridian, projcs->latitudeOfOrigin, projcs->scaleFactor, gcsys, projcs->unit));
		return csys;
	}
	else if (projcs->csysType == CoordinateSystem::CoordinateSystemType::Mercator1SPProjected)
	{
		NEW_CLASSNN(csys, Mercator1SPProjectedCoordinateSystem(CSTRZP(sbuff, sptr), projcs->srid, Text::CStringZ(projcs->projName, projcs->projNameLen), projcs->falseEasting, projcs->falseNorthing, projcs->centralMeridian, projcs->latitudeOfOrigin, projcs->scaleFactor, gcsys, projcs->unit));
		return csys;
	}
	else if (projcs->csysType == CoordinateSystem::CoordinateSystemType::CassiniSoldner)
	{
		NEW_CLASSNN(csys, CassiniSoldnerCoordinateSystem(CSTRZP(sbuff, sptr), projcs->srid, Text::CStringZ(projcs->projName, projcs->projNameLen), projcs->falseEasting, projcs->falseNorthing, projcs->centralMeridian, projcs->latitudeOfOrigin, projcs->scaleFactor, gcsys, projcs->unit));
		return csys;
	}
	gcsys.Delete();
	return nullptr;
}

Optional<Math::CSys::GeographicCoordinateSystem> Math::CSys::CoordinateSystemManager::SRCreateGeogCSys(UInt32 epsgId)
{
	NN<const CoordinateSystemManager::GeogcsSRInfo> geogcs;
	if (!SRGetGeogcsInfo(epsgId).SetTo(geogcs))
	{
		return nullptr;
	}
	NN<const CoordinateSystemManager::DatumInfo> datum;
	if (!SRGetDatum(geogcs->datum).SetTo(datum))
	{
		return nullptr;
	}
	NN<const CoordinateSystemManager::SpheroidInfo> spheroid;
	if (!SRGetSpheroid(datum->spheroid).SetTo(spheroid))
	{
		return nullptr;
	}
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	NN<GeographicCoordinateSystem> csys;
	sptr = Text::StrUInt32(Text::StrConcatC(sbuff, UTF8STRC("EPSG:")), epsgId);
	Math::EarthEllipsoid ellipsoid(spheroid->eet);
	GeographicCoordinateSystem::DatumData1 data;
	FillDatumData(data, datum, Text::CStringZ(datum->datumName, datum->datumNameLen), ellipsoid, spheroid);
	NEW_CLASSNN(csys, GeographicCoordinateSystem(CSTRZP(sbuff, sptr), epsgId, Text::CStringZ(geogcs->name, geogcs->nameLen), data, geogcs->primem, geogcs->unit));
	return csys;
}

Optional<Math::CSys::CoordinateSystem> Math::CSys::CoordinateSystemManager::CreateFromName(Text::CStringNZ name, OptOut<Bool> axisInvertable)
{
	axisInvertable.Set(false);
	if (name.StartsWith(UTF8STRC("EPSG:")))
	{
		UInt32 epsgId = Text::StrToUInt32(&name.v[5]);
		return SRCreateCSys(epsgId);
	}
	else if (name.StartsWith(UTF8STRC("urn:ogc:def:crs:EPSG::")))
	{
		UInt32 epsgId = Text::StrToUInt32(&name.v[22]);
		if (axisInvertable.IsNotNull()) axisInvertable.SetNoCheck(SRAxisReversed(epsgId));
		return SRCreateCSys(epsgId);
	}
	else if (name.StartsWith(UTF8STRC("urn:x-ogc:def:crs:EPSG:")))
	{
		UInt32 epsgId = Text::StrToUInt32(&name.v[23]);
		if (axisInvertable.IsNotNull()) axisInvertable.SetNoCheck(SRAxisReversed(epsgId));
		return SRCreateCSys(epsgId);
	}
	else if (name.StartsWith(UTF8STRC("http://www.opengis.net/gml/srs/epsg.xml#")))
	{
		UInt32 epsgId = Text::StrToUInt32(&name.v[40]);
		return SRCreateCSys(epsgId);
	}
	else if (name.Equals(UTF8STRC("urn:ogc:def:crs:OGC:1.3:CRS84")))
	{
		return CreateGeogCoordinateSystem(name, CoordinateSystemManager::GeoCoordSysTypeGetName(CoordinateSystemManager::GCST_WGS84));
	}
	else if (name.Equals(UTF8STRC("CRS:84")))
	{
		return CreateGeogCoordinateSystem(name, CoordinateSystemManager::GeoCoordSysTypeGetName(CoordinateSystemManager::GCST_WGS84));
	}
	return nullptr;
}

NN<Math::CSys::CoordinateSystem> Math::CSys::CoordinateSystemManager::CreateFromNameOrDef(Text::CStringNZ name)
{
	Bool axisInvertable;
	NN<CoordinateSystem> csys;
	if (CreateFromName(name, axisInvertable).SetTo(csys))
		return csys;
	else
		return CreateWGS84Csys();
}

Optional<const Math::CSys::CoordinateSystemManager::DatumInfo> Math::CSys::CoordinateSystemManager::GetDatumInfoByName(Text::CStringNZ name)
{
	if (name.StartsWith(CSTR("D_")))
	{
		name = name.Substring(2);
	}
	IntOS i = 0;
	IntOS j = (IntOS)(sizeof(datumList) / sizeof(datumList[0])) - 1;
	IntOS k;
	IntOS l;
	while (i <= j)
	{
		k = (i + j) >> 1;
		l = Text::StrCompareICaseC(datumList[k].datumName, datumList[k].datumNameLen, name.v, name.leng);
		if (l > 0)
		{
			j = k - 1;
		}
		else if (l < 0)
		{
			i = k + 1;
		}
		else
		{
			return datumList[k];
		}
	}
	return nullptr;
}

void Math::CSys::CoordinateSystemManager::FillDatumData(NN<GeographicCoordinateSystem::DatumData1> data, Optional<const CoordinateSystemManager::DatumInfo> datum, Text::CStringNZ name, NN<Math::EarthEllipsoid> ee, Optional<const SpheroidInfo> spheroid)
{
	NN<const CoordinateSystemManager::DatumInfo> nndatum;
	NN<const SpheroidInfo> nnspheroid;
	if (datum.SetTo(nndatum))
	{
		data->srid = nndatum->srid;
		data->spheroid.ellipsoid = ee;
		data->spheroid.srid = nndatum->spheroid;
		if (spheroid.SetTo(nnspheroid))
		{
			data->spheroid.name = nnspheroid->name;
			data->spheroid.nameLen = nnspheroid->nameLen;
		}
		else
		{
			data->spheroid.name = nndatum->datumName;
			data->spheroid.nameLen = nndatum->datumNameLen;
		}
		data->name = nndatum->datumName;
		data->nameLen = nndatum->datumNameLen;
		data->x0 = nndatum->x0;
		data->y0 = nndatum->y0;
		data->z0 = nndatum->z0;
		data->cX = nndatum->cX;
		data->cY = nndatum->cY;
		data->cZ = nndatum->cZ;
		data->xAngle = nndatum->xAngle;
		data->yAngle = nndatum->yAngle;
		data->zAngle = nndatum->zAngle;
		data->scale = nndatum->scale;
		data->aunit = nndatum->aunit;
	}
	else
	{
		data->srid = 0;
		data->spheroid.ellipsoid = ee;
		data->spheroid.srid = 0;
		data->spheroid.name = name.v;
		data->spheroid.nameLen = name.leng;
		data->name = name.v;
		data->nameLen = name.leng;
		data->x0 = 0;
		data->y0 = 0;
		data->z0 = 0;
		data->cX = 0;
		data->cY = 0;
		data->cZ = 0;
		data->xAngle = 0;
		data->yAngle = 0;
		data->zAngle = 0;
		data->scale = 0;
		data->aunit = Math::Unit::Angle::AU_RADIAN;
	}
}

Optional<Math::CSys::ProjectedCoordinateSystem> Math::CSys::CoordinateSystemManager::CreateProjCoordinateSystemDefName(CoordinateSystemManager::ProjCoordSysType pcst)
{
	Text::CStringZ name;
	if (!CoordinateSystemManager::ProjCoordSysTypeGetName(pcst).SetTo(name))
		return nullptr;
	return CreateProjCoordinateSystem(name, name);
}

NN<Math::CSys::CoordinateSystem> Math::CSys::CoordinateSystemManager::CreateProjCoordinateSystemDefNameOrDef(ProjCoordSysType pcst)
{
	NN<CoordinateSystem> csys;
	if (!Optional<CoordinateSystem>(CreateProjCoordinateSystemDefName(pcst)).SetTo(csys))
		csys = CreateWGS84Csys();
	return csys;
}

Optional<Math::CSys::ProjectedCoordinateSystem> Math::CSys::CoordinateSystemManager::CreateProjCoordinateSystem(Text::CStringNZ sourceName, Text::CStringNZ projName)
{
	NN<const CoordinateSystemManager::ProjectedCSysInfo> coord;
	NN<GeographicCoordinateSystem> gcs;
	NN<ProjectedCoordinateSystem> csys;
	if (!GetProjCoordinateSystemInfo(projName).SetTo(coord))
	{
		return nullptr;
	}
	if (!CoordinateSystemManager::CreateGeogCoordinateSystem(sourceName, Text::CStringZ(coord->geoName, coord->geoNameLen)).SetTo(gcs))
	{
		return nullptr;
	}
	if (coord->csysType == CoordinateSystem::CoordinateSystemType::MercatorProjected)
	{
		NEW_CLASSNN(csys, MercatorProjectedCoordinateSystem(sourceName, coord->srid, Text::CStringZ(coord->projName, coord->projNameLen), coord->falseEasting, coord->falseNorthing, coord->centralMeridian, coord->latitudeOfOrigin, coord->scaleFactor, gcs, coord->unitType));
		return csys;
	}
	else if (coord->csysType == CoordinateSystem::CoordinateSystemType::Mercator1SPProjected)
	{
		NEW_CLASSNN(csys, Mercator1SPProjectedCoordinateSystem(sourceName, coord->srid, Text::CStringZ(coord->projName, coord->projNameLen), coord->falseEasting, coord->falseNorthing, coord->centralMeridian, coord->latitudeOfOrigin, coord->scaleFactor, gcs, coord->unitType));
		return csys;
	}
	else if (coord->csysType == CoordinateSystem::CoordinateSystemType::PolyconicProjected)
	{
		NEW_CLASSNN(csys, PolyconicProjectedCoordinateSystem(sourceName, coord->srid, Text::CStringZ(coord->projName, coord->projNameLen), coord->falseEasting, coord->falseNorthing, coord->centralMeridian, coord->latitudeOfOrigin, coord->scaleFactor, gcs, coord->unitType));
		return csys;
	}
	else if (coord->csysType == CoordinateSystem::CoordinateSystemType::CassiniSoldner)
	{
		NEW_CLASSNN(csys, CassiniSoldnerCoordinateSystem(sourceName, coord->srid, Text::CStringZ(coord->projName, coord->projNameLen), coord->falseEasting, coord->falseNorthing, coord->centralMeridian, coord->latitudeOfOrigin, coord->scaleFactor, gcs, coord->unitType));
		return csys;
	}
	return nullptr;
}

UIntOS Math::CSys::CoordinateSystemManager::GetProjCoordinateSystems(NN<Data::ArrayListNative<ProjCoordSysType>> csysList)
{
	UIntOS initCnt = csysList->GetCount();
	CoordinateSystemManager::ProjCoordSysType pcst = CoordinateSystemManager::PCST_FIRST;
	while (pcst <= CoordinateSystemManager::PCST_LAST)
	{
		csysList->Add(pcst);
		pcst = (CoordinateSystemManager::ProjCoordSysType)(pcst + 1);
	}
	return csysList->GetCount() - initCnt;
}

UIntOS Math::CSys::CoordinateSystemManager::GetProjCoordinateSystemNames(NN<Data::ArrayListArr<const UTF8Char>> nameList)
{
	UIntOS i = 0;
	UIntOS j = (sizeof(pcsysList) / sizeof(pcsysList[0]));
	while (i < j)
	{
		nameList->Add(pcsysList[i].projName);
		i++;
	}
	return j;
}

Optional<const Math::CSys::CoordinateSystemManager::ProjectedCSysInfo> Math::CSys::CoordinateSystemManager::GetProjCoordinateSystemInfo(Text::CStringNZ name)
{
	IntOS i = 0;
	IntOS j = (IntOS)(sizeof(pcsysList) / sizeof(pcsysList[0])) - 1;
	IntOS k;
	IntOS l;
	while (i <= j)
	{
		k = (i + j) >> 1;
		l = Text::StrCompareICaseC(pcsysList[k].projName, pcsysList[k].projNameLen, name.v, name.leng);
		if (l > 0)
		{
			j = k - 1;
		}
		else if (l < 0)
		{
			i = k + 1;
		}
		else
		{
			return &pcsysList[k];
		}
	}
	return nullptr;
}


Optional<Math::CSys::GeographicCoordinateSystem> Math::CSys::CoordinateSystemManager::CreateGeogCoordinateSystemDefName(GeoCoordSysType gcst)
{
	Text::CStringZ name = CoordinateSystemManager::GeoCoordSysTypeGetName(gcst);
	return CreateGeogCoordinateSystem(name, name);
}

Optional<Math::CSys::GeographicCoordinateSystem> Math::CSys::CoordinateSystemManager::CreateGeogCoordinateSystem(Text::CStringNZ sourceName, Text::CStringNZ geoName)
{
	NN<GeographicCoordinateSystem> csys;
	NN<const CoordinateSystemManager::GeographicCSysInfo> coord;
	if (!GetGeogCoordinateSystemInfo(geoName).SetTo(coord))
	{
		return nullptr;
	}
	NN<const CoordinateSystemManager::DatumInfo> datum;
	if (!GetDatumInfoByName(Text::CStringZ(coord->datumName, coord->datumNameLen)).SetTo(datum))
	{
		return nullptr;
	}
	Math::EarthEllipsoid ellipsoid(coord->eet);
	GeographicCoordinateSystem::DatumData1 data;
	FillDatumData(data, datum, Text::CStringZ(coord->datumName, coord->datumNameLen), ellipsoid, SRGetSpheroid(datum->spheroid));
	NEW_CLASSNN(csys, GeographicCoordinateSystem(sourceName, coord->srid, Text::CStringZ(coord->geoName, coord->geoNameLen), data, GeographicCoordinateSystem::PT_GREENWICH, GeographicCoordinateSystem::UT_DEGREE));
	return csys;
}

UIntOS Math::CSys::CoordinateSystemManager::GetGeogCoordinateSystems(NN<Data::ArrayListNative<GeoCoordSysType>> csysList)
{
	UIntOS initCnt = csysList->GetCount();
	csysList->Add(GCST_WGS84);
	return csysList->GetCount() - initCnt;
}

Optional<const Math::CSys::CoordinateSystemManager::GeographicCSysInfo> Math::CSys::CoordinateSystemManager::GetGeogCoordinateSystemInfo(Text::CStringNZ name)
{
	IntOS i = 0;
	IntOS j = (IntOS)(sizeof(csysList) / sizeof(csysList[0])) - 1;
	IntOS k;
	IntOS l;
	while (i <= j)
	{
		k = (i + j) >> 1;
		l = Text::StrCompareICaseC(csysList[k].geoName, csysList[k].geoNameLen, name.v, name.leng);
		if (l > 0)
		{
			j = k - 1;
		}
		else if (l < 0)
		{
			i = k + 1;
		}
		else
		{
			return &csysList[k];
		}
	}
	return nullptr;
}

NN<Math::CSys::GeographicCoordinateSystem> Math::CSys::CoordinateSystemManager::CreateWGS84Csys()
{
	NN<GeographicCoordinateSystem> csys;
	NN<const CoordinateSystemManager::DatumInfo> datum = NN<const CoordinateSystemManager::DatumInfo>::FromPtr(GetDatumInfoByName(CSTR("WGS_1984")).OrNull());
	Math::EarthEllipsoid ellipsoid(Math::EarthEllipsoid::EET_WGS84);
	GeographicCoordinateSystem::DatumData1 data;
	FillDatumData(data, datum, CSTR("WGS_1984"), ellipsoid, SRGetSpheroid(datum->spheroid));
	NEW_CLASSNN(csys, GeographicCoordinateSystem(CSTR("WGS_1984"), 4326, CSTR("WGS_1984"), data, GeographicCoordinateSystem::PT_GREENWICH, GeographicCoordinateSystem::UT_DEGREE));
	return csys;

}

NN<Math::CSys::CoordinateSystem> Math::CSys::CoordinateSystemManager::CreateCsysByCoord(Math::Coord2DDbl coord)
{
	if (coord.x >= 793241 && coord.x <= 870617.61 && coord.y >= 799018.15 && coord.y < 848909.8)
	{
		return SRCreateCSysOrDef(2326);
	}
	else if (coord.x >= -180 && coord.x <= 180 && coord.y >= -90 && coord.y <= 90)
	{
		return CreateWGS84Csys();
	}
	else
	{
		printf("CoordinateSystemManager: CreateCsysByCoord unknown position: %lf, %lf\r\n", coord.x, coord.y);
		return CreateWGS84Csys();
	}
}

Text::CStringZ Math::CSys::CoordinateSystemManager::GeoCoordSysTypeGetName(GeoCoordSysType gcst)
{
	switch (gcst)
	{
	case CoordinateSystemManager::GCST_CGCS2000:
		return CSTR("CGCS2000");
	case CoordinateSystemManager::GCST_MACAU2009:
		return CSTR("Macau_2009");
	case CoordinateSystemManager::GCST_HK1980:
		return CSTR("HONGKONG");
	case CoordinateSystemManager::GCST_WGS84:
	default:
		return CSTR("WGS_1984");
	}
}

Text::CString Math::CSys::CoordinateSystemManager::ProjCoordSysTypeGetName(ProjCoordSysType pcst)
{
	switch (pcst)
	{
	case PCST_HK80:
		return CSTR("Hong Kong 1980 Grid System");
	case PCST_HK63:
		return CSTR("Hong Kong 1963 Grid System");
	case PCST_UK_NATIONAL_GRID:
		return CSTR("UK National Grid");
	case PCST_IRISH_NATIONAL_GRID:
		return CSTR("Irish National Grid");
	case PCST_MACAU_GRID:
		return CSTR("Macau Grid");
	case PCST_TWD67:
		return CSTR("Taiwan 1967 Grid");
	case PCST_TWD97:
		return CSTR("Taiwan 1997 Grid");
	case PCST_WEB_MERCATOR:
		return CSTR("WGS 84 / Pseudo-Mercator");
	}
	return nullptr;
}
