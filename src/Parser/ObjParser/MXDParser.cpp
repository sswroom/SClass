#include "Stdafx.h"
#include "Data/ArrayListNN.hpp"
#include "Data/ByteBuffer.h"
#include "IO/DirectoryPackage.h"
#include "IO/PackageFile.h"
#include "IO/Path.h"
#include "Map/MapEnv.h"
#include "Map/MapLayerCollection.h"
#include "MyMemory.h"
#include "Math/ArcGISPRJParser.h"
#include "Parser/ObjParser/MXDParser.h"
#include "Parser/ParserList.h"
#include "Text/MyString.h"
#include "Text/MyStringW.h"

static Bool MXDParser_IsGDBPath(Text::CStringNN path)
{
	UIntOS len = path.leng;
	if (len < 4)
		return false;
	return path.v[len - 4] == '.' &&
		(path.v[len - 3] == 'g' || path.v[len - 3] == 'G') &&
		(path.v[len - 2] == 'd' || path.v[len - 2] == 'D') &&
		(path.v[len - 1] == 'b' || path.v[len - 1] == 'B');
}

static Bool MXDParser_ResolveGDBPath(Text::CStringNN mxdName, Text::CStringNN sourcePath, UnsafeArray<UTF8Char> resolvedPath, OutParam<UIntOS> resolvedLen)
{
	UTF8Char mxdPath[4096];
	UnsafeArray<UTF8Char> mxdEnd = Text::StrConcatC(mxdPath, mxdName.v, mxdName.leng);
	UIntOS mxdLen = (UIntOS)(mxdEnd - mxdPath);
	UIntOS folderLen = 0;
	UIntOS baseOfst = 0;
	UIntOS i = 0;
	while (i < mxdLen)
	{
		if (mxdPath[i] == '/' || mxdPath[i] == '\\')
			folderLen = i + 1;
		i++;
	}
	i = 0;
	while (i < sourcePath.leng)
	{
		if (sourcePath.v[i] == '/' || sourcePath.v[i] == '\\')
			baseOfst = i + 1;
		i++;
	}

	if (IO::Path::IsDirectoryExist(sourcePath))
	{
		MemCopyNO(resolvedPath.Ptr(), sourcePath.v.Ptr(), sourcePath.leng);
		resolvedPath[sourcePath.leng] = 0;
		resolvedLen.Set(sourcePath.leng);
		return true;
	}
	if (folderLen == 0 || baseOfst >= sourcePath.leng)
		return false;

	MemCopyNO(resolvedPath.Ptr(), mxdPath, folderLen);
	resolvedPath[folderLen] = 0;
	UnsafeArray<UTF8Char> endPtr = IO::Path::AppendPath(resolvedPath, resolvedPath + folderLen, Text::CStringNN(sourcePath.v + baseOfst, sourcePath.leng - baseOfst));
	*endPtr = 0;
	resolvedLen.Set((UIntOS)(endPtr - resolvedPath));
	return IO::Path::IsDirectoryExist(Text::CStringNN(resolvedPath, (UIntOS)(endPtr - resolvedPath)));
}

static Optional<Math::CSys::CoordinateSystem> MXDParser_ParseCoordinateSystem(Text::CStringNN mxdName, Data::ByteBuffer &mapsBuff)
{
	UIntOS mapsSize = mapsBuff.GetSize();
	UnsafeArray<const UTF8Char> mapsData = UnsafeArray<const UTF8Char>::ConvertFrom(mapsBuff.Arr());
	UIntOS i = 0;
	while (i + 7 <= mapsSize)
	{
		if (Text::StrStartsWithC(mapsData + i, mapsSize - i, UTF8STRC("PROJCS[")) ||
			Text::StrStartsWithC(mapsData + i, mapsSize - i, UTF8STRC("GEOGCS[")))
		{
			Int32 depth = 0;
			Bool inQuote = false;
			UIntOS j = i;
			while (j < mapsSize)
			{
				UTF8Char c = mapsData[j];
				if (c == '"')
				{
					if (inQuote && j + 1 < mapsSize && mapsData[j + 1] == '"')
					{
						j += 2;
						continue;
					}
					inQuote = !inQuote;
				}
				else if (!inQuote && c == '[')
				{
					depth++;
				}
				else if (!inQuote && c == ']')
				{
					depth--;
					if (depth == 0)
					{
						UIntOS wktLen = j - i + 1;
						Data::ByteBuffer wktBuff(wktLen + 1);
						MemCopyNO(wktBuff.Arr().Ptr(), mapsData.Ptr() + i, wktLen);
						wktBuff[wktLen] = 0;
						Math::ArcGISPRJParser prjParser;
						return prjParser.ParsePRJBuff(mxdName, UnsafeArray<UTF8Char>::ConvertFrom(wktBuff.Arr()), wktLen, 0);
					}
				}
				j++;
			}
			return nullptr;
		}
		i++;
	}
	return nullptr;
}

static void MXDParser_AddGDBLayers(NN<Map::MapEnv> env, NN<Parser::ParserList> parsers, Text::CStringNN mxdName, Data::ByteBuffer &mapsBuff)
{
	Data::ArrayListNN<Text::String> processedPaths;
	UIntOS mapsSize = mapsBuff.GetSize();
	UnsafeArray<const UInt8> mapsData = mapsBuff.Arr();
	UIntOS i = 0;
	while (i + 8 <= mapsSize)
	{
		if (mapsData[i] == '.' && mapsData[i + 1] == 0 &&
			(mapsData[i + 2] == 'g' || mapsData[i + 2] == 'G') && mapsData[i + 3] == 0 &&
			(mapsData[i + 4] == 'd' || mapsData[i + 4] == 'D') && mapsData[i + 5] == 0 &&
			(mapsData[i + 6] == 'b' || mapsData[i + 6] == 'B') && mapsData[i + 7] == 0)
		{
			UIntOS pathStart = i;
			while (pathStart >= 2 && (mapsData[pathStart - 2] != 0 || mapsData[pathStart - 1] != 0))
			{
				pathStart -= 2;
			}
			UIntOS pathEnd = i + 8;
			while (pathEnd + 1 < mapsSize && (mapsData[pathEnd] != 0 || mapsData[pathEnd + 1] != 0))
			{
				pathEnd += 2;
			}
			if (pathEnd > pathStart && (pathEnd - pathStart) / 2 < 2048)
			{
				UTF8Char sourcePathBuff[4096];
				UnsafeArray<UTF8Char> sourcePathEnd = Text::StrUTF16LE_UTF8C(UARR(sourcePathBuff), mapsData + pathStart, (pathEnd - pathStart) / 2);
				UIntOS sourcePathLen = (UIntOS)(sourcePathEnd - sourcePathBuff);
				Bool hasSeparator = false;
				UIntOS k = 0;
				while (k < sourcePathLen)
				{
					if (sourcePathBuff[k] == '/' || sourcePathBuff[k] == '\\')
					{
						hasSeparator = true;
						break;
					}
					k++;
				}
				if (hasSeparator && MXDParser_IsGDBPath(Text::CStringNN(sourcePathBuff, sourcePathLen)))
				{
					UTF8Char resolvedPath[4096];
					UIntOS resolvedLen;
					if (MXDParser_ResolveGDBPath(mxdName, Text::CStringNN(sourcePathBuff, sourcePathLen), resolvedPath, resolvedLen))
					{
						Bool isDuplicate = false;
						UIntOS pathCnt = processedPaths.GetCount();
						while (pathCnt-- > 0)
						{
							NN<Text::String> processedPath = processedPaths.GetItemNoCheck(pathCnt);
							if (Text::StrEqualsC(processedPath->v, processedPath->leng, resolvedPath, resolvedLen))
							{
								isDuplicate = true;
								break;
							}
						}
						if (!isDuplicate)
						{
							processedPaths.Add(Text::String::New(resolvedPath, resolvedLen));
							NN<IO::DirectoryPackage> gdbPkg;
							NEW_CLASSNN(gdbPkg, IO::DirectoryPackage(Text::CStringNN(resolvedPath, resolvedLen)));
							NN<IO::ParsedObject> parsed;
							Optional<IO::ParsedObject> parsedObj = parsers->ParseObjectType(gdbPkg, IO::ParserType::MapLayer);
							gdbPkg.Delete();
							if (parsedObj.SetTo(parsed))
							{
								if (parsed->GetParserType() == IO::ParserType::MapLayer)
								{
									NN<Map::MapDrawLayer> layer = NN<Map::MapDrawLayer>::ConvertFrom(parsed);
									if (layer->GetObjectClass() == Map::MapDrawLayer::OC_MAP_LAYER_COLL)
									{
										NN<Map::MapLayerCollection> layerColl = NN<Map::MapLayerCollection>::ConvertFrom(layer);
										UIntOS baseOfst = 0;
										k = 0;
										while (k < resolvedLen)
										{
											if (resolvedPath[k] == '/' || resolvedPath[k] == '\\')
												baseOfst = k + 1;
											k++;
										}
										UIntOS groupNameLen = resolvedLen - baseOfst;
										if (groupNameLen >= 4 && MXDParser_IsGDBPath(Text::CStringNN(&resolvedPath[baseOfst], groupNameLen)))
											groupNameLen -= 4;
										if (layerColl->GetCount() > 0)
										{
											NN<Map::MapEnv::GroupItem> group = env->AddGroup(nullptr, Text::CStringNN(&resolvedPath[baseOfst], groupNameLen));
											while (layerColl->GetCount() > 0)
											{
												NN<Map::MapDrawLayer> subLayer;
												if (layerColl->RemoveAt(0).SetTo(subLayer))
												{
													env->AddLayer(group, subLayer, true);
												}
											}
										}
										layerColl.Delete();
									}
									else
									{
										env->AddLayer(nullptr, layer, true);
									}
								}
								else
								{
									parsed.Delete();
								}
							}
						}
					}
				}
			}
			i = pathEnd;
		}
		else
		{
			i += 2;
		}
	}
	UIntOS pathCnt = processedPaths.GetCount();
	while (pathCnt-- > 0)
	{
		processedPaths.GetItemNoCheck(pathCnt)->Release();
	}
}

Parser::ObjParser::MXDParser::MXDParser()
{
	this->parsers = nullptr;
}

Parser::ObjParser::MXDParser::~MXDParser()
{
}

Int32 Parser::ObjParser::MXDParser::GetName()
{
	return *(Int32*)"MXDP";
}

void Parser::ObjParser::MXDParser::SetParserList(Optional<Parser::ParserList> parsers)
{
	this->parsers = parsers;
}

void Parser::ObjParser::MXDParser::PrepareSelector(NN<IO::FileSelector> selector, IO::ParserType t)
{
	if (t == IO::ParserType::Unknown || t == IO::ParserType::MapEnv)
	{
		selector->AddFilter(CSTR("*.mxd"), CSTR("ArcMap Document"));
	}
}

IO::ParserType Parser::ObjParser::MXDParser::GetParserType()
{
	return IO::ParserType::MapEnv;
}

Optional<IO::ParsedObject> Parser::ObjParser::MXDParser::ParseObject(NN<IO::ParsedObject> pobj, Optional<IO::PackageFile> pkgFile, IO::ParserType targetType)
{
	NN<Parser::ParserList> parsers;
	if (!this->parsers.SetTo(parsers) || pobj->GetParserType() != IO::ParserType::PackageFile ||
		(targetType != IO::ParserType::Unknown && targetType != IO::ParserType::MapEnv))
	{
		return nullptr;
	}

	NN<IO::PackageFile> pkg = NN<IO::PackageFile>::ConvertFrom(pobj);
	NN<Text::String> sourceName = pobj->GetSourceNameObj();
	NN<IO::StreamData> mapsFd;
	if (!pkg->GetItemStmDataNew(CSTR("Maps")).SetTo(mapsFd))
	{
		return nullptr;
	}
	UInt64 mapsSize = mapsFd->GetDataSize();
	if (mapsSize == 0 || mapsSize > 536870912)
	{
		mapsFd.Delete();
		return nullptr;
	}
	Data::ByteBuffer mapsBuff((UIntOS)mapsSize);
	if (mapsFd->GetRealData(0, mapsSize, mapsBuff) != mapsSize)
	{
		mapsFd.Delete();
		return nullptr;
	}
	mapsFd.Delete();

	NN<Math::CSys::CoordinateSystem> csys;
	if (!MXDParser_ParseCoordinateSystem(sourceName->ToCString(), mapsBuff).SetTo(csys))
	{
		return nullptr;
	}
	NN<Map::MapEnv> env;
	NEW_CLASSNN(env, Map::MapEnv(sourceName->ToCString(), 0xffffffff, csys));
	MXDParser_AddGDBLayers(env, parsers, sourceName->ToCString(), mapsBuff);
	return env;
}
