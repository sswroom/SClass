#include "Stdafx.h"
#include "Data/ArrayListICaseStringNN.h"
#include "Data/FastMapNative.hpp"
#include "Data/StringMapNN.hpp"
#include "Data/Sort/ArtificialQuickSort.h"
#include "IO/Path.h"
#include "IO/StmData/FileData.h"
#include "IO/StmData/MemoryDataRef.h"
#include "Map/GPSTrack.h"
#include "Map/MapDrawLayer.h"
#include "Math/CSys/CoordinateSystemManager.h"
#include "Media/AudioSource.h"
#include "Media/MediaFile.h"
#include "Media/PhotoInfo.h"
#include "Net/WebServer/HTTPServerUtil.h"
#include "SSWR/OrganWeb/OrganWebAPIController.h"
#include "SSWR/OrganWeb/OrganWebEnv.h"
#include "SSWR/OrganWeb/OrganWebSession.h"
#include "Text/JSONUtil.h"
#include "Text/JSText.h"
#include "Text/UTF8Reader.h"

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcLang(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	NN<IO::ConfigFile> lang;
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	if (me->env->LangGet(req).SetTo(lang))
	{
		Data::ArrayListStringNN keys;
		NN<Text::String> key;
		lang->GetKeys(CSTR(""), keys);
		Data::ArrayIterator<NN<Text::String>> it = keys.Iterator();
		while (it.HasNext())
		{
			key = it.Next();
			json.ObjectAddStrOpt(key->ToCString(), lang->GetValue(key));
		}
	}
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcLoginInfo(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	NN<WebUserInfo> user;
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	json.ObjectAddBool(CSTR("isMobile"), env.isMobile);
	json.ObjectAddInt32(CSTR("scnWidth"), (Int32)env.scnWidth);
	json.ObjectAddUInt64(CSTR("previewSize"), GetPreviewSize());
	json.ObjectAddInt32(CSTR("pickObjType"), (Int32)env.pickObjType);
	if (env.user.SetTo(user))
	{
		NN<Data::ArrayListInt32> pickObjs;
		if (env.pickObjType == PickObjType::Group && env.pickObjs.SetTo(pickObjs))
		{
			json.ObjectBeginArray(CSTR("pickObjsGroup"));
			UIntOS i = 0;
			UIntOS j = pickObjs->GetCount();
			Sync::RWMutexUsage mutUsage;
			NN<GroupInfo> group;
			while (i < j)
			{
				if (me->env->GroupGet(mutUsage, pickObjs->GetItem(i)).SetTo(group))
				{
					json.ArrayBeginObject();
					me->AppendGroupDispInfo(json, group);
					json.ObjectEnd();
					mutUsage.EndUse();
				}
				i++;
			}
			json.ArrayEnd();
		}
		else if (env.pickObjType == PickObjType::Species && env.pickObjs.SetTo(pickObjs))
		{
			json.ObjectBeginArray(CSTR("pickObjsSpecies"));
			UIntOS i = 0;
			UIntOS j = pickObjs->GetCount();
			Sync::RWMutexUsage mutUsage;
			Optional<BookInfo> selectedBook = nullptr;
			if (user->userType == UserType::Admin)
			{
				selectedBook = me->env->BookGetSelected(mutUsage);
			}
			NN<SpeciesInfo> sp;
			while (i < j)
			{
				if (me->env->SpeciesGet(mutUsage, pickObjs->GetItem(i)).SetTo(sp))
				{
					json.ArrayBeginObject();
					me->AppendSpeciesDispInfo(json, sp, mutUsage, selectedBook);
					json.ObjectEnd();
					mutUsage.EndUse();
				}
				i++;
			}
			json.ArrayEnd();
		}
		else if (env.pickObjType == PickObjType::UserFile && env.pickObjs.SetTo(pickObjs) && pickObjs->GetCount() > 0)
		{
			json.ObjectBeginArray(CSTR("pickObjsUserFile"));
			Sync::RWMutexUsage mutUsage;
			Sync::RWMutexUsage spMutUsage;
			NN<UserFileInfo> userFile;
			NN<SpeciesInfo> sp;
			UIntOS i = 0;
			UIntOS j = pickObjs->GetCount();
			while (i < j)
			{
				if (me->env->UserfileGet(mutUsage, pickObjs->GetItem(i)).SetTo(userFile) && me->env->SpeciesGet(mutUsage, userFile->speciesId).SetTo(sp))
				{
					json.ArrayBeginObject();
					me->AppendUserFileDispInfo(json, userFile, sp, user);
					json.ObjectEnd();
					mutUsage.EndUse();
				}
				i++;
			}
			json.ArrayEnd();
		}
		json.ObjectBeginObject(CSTR("user"));
		AppendUser(json, user);
		json.ObjectEnd();
		if (user->userType == UserType::Admin)
		{
			Sync::RWMutexUsage mutUsage;
			NN<BookInfo> book;
			json.ObjectAddInt32(CSTR("selectedBook"), me->env->BookGetSelected(mutUsage).SetTo(book)?book->id:0);
		}
	}
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcLogin(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	Text::CStringNN msg;
	if (env.user.NotNull())
	{
		msg = CSTR("ok");
	}
	else
	{
		UTF8Char sbuff[128];
		UnsafeArray<UTF8Char> sptr;
		req->ParseHTTPForm();
		NN<Text::String> userName;
		NN<Text::String> pwd;
		if (!req->GetHTTPFormStr(CSTR("userName")).SetTo(userName) || userName->leng == 0)
		{
			msg = CSTR("Username is missing");
		}
		else if (!req->GetHTTPFormStr(CSTR("password")).SetTo(pwd) || pwd->leng == 0)
		{
			msg = CSTR("Password is missing");
		}
		else
		{
			Sync::RWMutexUsage mutUsage;
			NN<WebUserInfo> user;
			sptr = me->env->PasswordEnc(sbuff, pwd->ToCString());
			env.user = me->env->UserGetByName(mutUsage, userName).OrNull();
			if (env.user.SetTo(user) && user->pwd.SetTo(pwd) && pwd->Equals(sbuff, (UIntOS)(sptr - sbuff)))
			{
				mutUsage.EndUse();
				NN<Net::WebServer::WebSession> sess = me->sessMgr->CreateSession(req, resp);
				NN<Data::DateTime> t;
				NN<Data::ArrayListInt32> pickObjs;
				NEW_CLASSNN(t, Data::DateTime());
				NEW_CLASSNN(pickObjs, Data::ArrayListInt32());
				sess->SetValuePtr(CSTR("LastUseTime"), t);
				sess->SetValuePtr(CSTR("User"), user);
				sess->SetValuePtr(CSTR("PickObjs"), pickObjs);
				sess->SetValueInt32(CSTR("PickObjType"), 0);
				sess->EndUse();
				msg = CSTR("ok");
			}
			else
			{
				msg = CSTR("Invalid username or password");
			}
		}
	}
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	json.ObjectAddStr(CSTR("status"), msg);
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcLogout(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);

	me->sessMgr->DeleteSession(req, resp);
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	json.ObjectAddStr(CSTR("status"), CSTR("ok"));
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcCateList(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	Sync::RWMutexUsage mutUsage;
	NN<WebUserInfo> user;
	Bool notAdmin = (!env.user.SetTo(user) || user->userType != UserType::Admin);
	NN<Data::ReadingListNN<CategoryInfo>> cateList = me->env->CateGetList(mutUsage);
	NN<CategoryInfo> cate;
	Text::JSONBuilder json(Text::JSONBuilder::OT_ARRAY);
	UIntOS i = 0;
	UIntOS j = cateList->GetCount();
	while (i < j)
	{
		cate = cateList->GetItemNoCheck(i);
		if ((cate->flags & 1) == 0 || !notAdmin)
		{
			json.ArrayBeginObject();
			json.ObjectAddInt32(CSTR("cateId"), cate->cateId);
			json.ObjectAddStr(CSTR("chiName"), cate->chiName);
			json.ObjectAddStr(CSTR("dirName"), cate->dirName);
			json.ObjectAddInt32(CSTR("flags"), cate->flags);
			json.ObjectEnd();
		}
		i++;
	}
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcCate(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);

	Sync::RWMutexUsage mutUsage;
	NN<CategoryInfo> cate;
	NN<GroupInfo> group;
	NN<Text::String> cateName;
	Int32 cateId;
	NN<WebUserInfo> user;
	if ((req->GetQueryValue(CSTR("cateName")).SetTo(cateName) && me->env->CateGetByName(mutUsage, cateName).SetTo(cate)) ||
		(req->GetQueryValueI32(CSTR("id"), cateId) && me->env->CateGet(mutUsage, cateId).SetTo(cate)))
	{
		Bool notAdmin = (!env.user.SetTo(user) || user->userType != UserType::Admin);
		if ((cate->flags & 1) && notAdmin)
		{
			return resp->ResponseError(req, Net::WebStatus::SC_NOT_FOUND);
		}
		Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
		json.ObjectAddInt32(CSTR("cateId"), cate->cateId);
		json.ObjectAddStr(CSTR("chiName"), cate->chiName);
		json.ObjectAddStr(CSTR("dirName"), cate->dirName);
		json.ObjectBeginArray(CSTR("groups"));
		UIntOS i = 0;
		UIntOS j = cate->groups.GetCount();
		while (i < j)
		{
			group = cate->groups.GetItemNoCheck(i);
			me->env->CalcGroupCount(mutUsage, group);
			if (!notAdmin || (group->totalCount > 0 && (group->flags & 1) == 0))
			{
				json.ArrayBeginObject();
				me->AppendGroupInfo(json, group);
				json.ObjectEnd();
			}
			i++;
		}
		json.ArrayEnd();
		return me->ResponseJSON(req, resp, 0, json.Build());
	}
	else
	{
		return resp->ResponseError(req, Net::WebStatus::SC_NOT_FOUND);
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcYearList(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	Text::JSONBuilder json(Text::JSONBuilder::OT_ARRAY);
	NN<WebUserInfo> user;
	if (env.user.SetTo(user))
	{
		Data::DateTime dt;
		IntOS endIndex = (IntOS)user->userFileIndex.GetCount();
		IntOS startIndex;
		Int64 currTime = user->userFileIndex.GetItem((UIntOS)endIndex - 1);
		Int64 thisTicks;
		if (endIndex > 0)
		{
			dt.ToUTCTime();
			while (true)
			{
				dt.SetTicks(currTime);
				dt.SetValue(dt.GetYear(), 1, 1, 0, 0, 0, 0);
				thisTicks = dt.ToTicks();
				startIndex = user->userFileIndex.SortedIndexOf(thisTicks);
				if (startIndex < 0)
				{
					startIndex = ~startIndex;
				}
				else
				{
					while (startIndex > 0 && user->userFileIndex.GetItem((UIntOS)startIndex - 1) == thisTicks)
					{
						startIndex--;
					}
				}
				json.ArrayAddInt32((Int32)dt.GetYear());
				if (startIndex <= 0)
					break;
				endIndex = startIndex;
				currTime = user->userFileIndex.GetItem((UIntOS)endIndex - 1);
			}
		}
	}
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcDayList(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);
	req->ParseHTTPForm();
	Int32 year;
	Int32 tzQhr = 0;
	req->GetHTTPFormInt32(CSTR("tzQhr"), tzQhr);
	if (req->GetHTTPFormInt32(CSTR("year"), year) && env.user.SetTo(user))
	{
		Data::DateTime dt;
		Data::DateTime dt2;
		Text::JSONBuilder json(Text::JSONBuilder::OT_ARRAY);

		Sync::RWMutexUsage mutUsage;
		Int64 startTime;
		Int64 endTime;
		IntOS startIndex;
		IntOS endIndex;
		dt.SetTimeZoneQHR((Int8)tzQhr);
		dt.SetValue((UInt16)(year + 1), 1, 1, 0, 0, 0, 0);
		endTime = dt.ToTicks();
		dt.SetValue(year, 1, 1, 0, 0, 0, 0);
		startTime = dt.ToTicks();

		startIndex = user->userFileIndex.SortedIndexOf(startTime);
		if (startIndex < 0)
		{
			startIndex = ~startIndex;
		}
		else
		{
			while (startIndex > 0 && user->userFileIndex.GetItem((UIntOS)startIndex - 1) == startTime)
			{
				startIndex--;
			}
		}
		endIndex = user->userFileIndex.SortedIndexOf(endTime);
		if (endIndex < 0)
		{
			endIndex = ~endIndex;
		}
		else
		{
			while (endIndex > 0 && user->userFileIndex.GetItem((UIntOS)endIndex - 1) == endTime)
			{
				endIndex--;
			}
		}
		UInt8 month = 0;
		UInt8 day = 0;
		IntOS dayStartIndex = 0;
		NN<UserFileInfo> userFile;
		NN<SpeciesInfo> sp;
		Text::StringBuilderUTF8 sb;
		Data::ArrayListStringNN locList;
		NN<Text::String> unkLoc = Text::String::New(UTF8STRC("?"));
		IntOS si;

		while (startIndex < endIndex)
		{
			dt.SetTicks(user->userFileIndex.GetItem((UIntOS)startIndex));
			if (dt.GetMonth() != month || dt.GetDay() != day)
			{
				if (month != 0 && day != 0)
				{
					userFile = user->userFileObj.GetItemNoCheck((UIntOS)(dayStartIndex + startIndex) >> 1);
					if (me->env->SpeciesGet(mutUsage, userFile->speciesId).SetTo(sp))
					{
						json.ArrayBeginObject();
						json.ObjectAddInt64(CSTR("day"), Data::Date(year, month, day).GetTotalDays());
						json.ObjectAddInt32(CSTR("photoSpId"), userFile->speciesId);
						json.ObjectAddInt32(CSTR("photoCateId"), sp->cateId);
						json.ObjectAddInt32(CSTR("photoFileId"), userFile->id);
						json.ObjectAddInt32(CSTR("count"), (Int32)(startIndex - dayStartIndex));
						json.ObjectBeginArray(CSTR("locs"));
						Data::ArrayIterator<NN<Text::String>> it = locList.Iterator();
						while (it.HasNext())
						{
							json.ArrayAddStr(it.Next());
						}
						json.ArrayEnd();
						json.ObjectEnd();
					}
				}

				month = dt.GetMonth();
				day = dt.GetDay();
				dayStartIndex = startIndex;
				locList.Clear();
			}

			NN<Text::String> locName = unkLoc;
			userFile = user->userFileObj.GetItemNoCheck((UIntOS)startIndex);
			userFile->location.SetTo(locName);
			si = locList.SortedIndexOf(locName);
			if (si < 0)
			{
				locList.SortedInsert(locName);
			}

			startIndex++;
		}
		if (month != 0 && day != 0)
		{
			userFile = user->userFileObj.GetItemNoCheck((UIntOS)(dayStartIndex + startIndex) >> 1);
			if (me->env->SpeciesGet(mutUsage, userFile->speciesId).SetTo(sp))
			{
				json.ArrayBeginObject();
				json.ObjectAddInt64(CSTR("day"), Data::Date(year, month, day).GetTotalDays());
				json.ObjectAddInt32(CSTR("photoSpId"), userFile->speciesId);
				json.ObjectAddInt32(CSTR("photoCateId"), sp->cateId);
				json.ObjectAddInt32(CSTR("photoFileId"), userFile->id);
				json.ObjectAddInt32(CSTR("count"), (Int32)(startIndex - dayStartIndex));
				json.ObjectBeginArray(CSTR("locs"));
				Data::ArrayIterator<NN<Text::String>> it = locList.Iterator();
				while (it.HasNext())
				{
					json.ArrayAddStr(it.Next());
				}
				json.ArrayEnd();
				json.ObjectEnd();
			}
		}
		mutUsage.EndUse();
		unkLoc->Release();
		return me->ResponseJSON(req, resp, 0, json.Build());
	}
	else
	{
		return me->ResponseJSON(req, resp, 0, CSTR("[]"));
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcDayDetail(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	req->ParseHTTPForm();
	NN<WebUserInfo> user;
	Int32 d;
	Int32 tzQhr = 0;
	req->GetHTTPFormInt32(CSTR("tzQhr"), tzQhr);
	if (env.user.SetTo(user) && req->GetHTTPFormInt32(CSTR("d"), d))
	{
		Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
		Data::DateTime dt;
		dt.SetTicks(d * 86400000LL);
		dt.SetTimeZoneQHR((Int8)tzQhr);

		Sync::RWMutexUsage mutUsage;
		Int64 startTime;
		Int64 endTime;
		IntOS startIndex;
		IntOS endIndex;
		Text::StringBuilderUTF8 sb;
		startTime = dt.ToTicks();
		endTime = startTime + 86400000LL;

		startIndex = user->userFileIndex.SortedIndexOf(startTime);
		if (startIndex < 0)
		{
			startIndex = ~startIndex;
		}
		else
		{
			while (startIndex > 0 && user->userFileIndex.GetItem((UIntOS)startIndex - 1) == startTime)
			{
				startIndex--;
			}
		}
		endIndex = user->userFileIndex.SortedIndexOf(endTime);
		if (endIndex < 0)
		{
			endIndex = ~endIndex;
		}
		else
		{
			while (endIndex > 0 && user->userFileIndex.GetItem((UIntOS)endIndex - 1) == endTime)
			{
				endIndex--;
			}
		}
		NN<UserFileInfo> userFile;
		NN<SpeciesInfo> sp;
		Data::ArrayListInt32 spList;
		IntOS si;
		json.ObjectBeginArray(CSTR("userFiles"));
			
		while (startIndex < endIndex)
		{
			userFile = user->userFileObj.GetItemNoCheck((UIntOS)startIndex);
			if (me->env->SpeciesGet(mutUsage, userFile->speciesId).SetTo(sp))
			{
				si = spList.SortedIndexOf(userFile->speciesId);
				if (si < 0)
				{
					spList.Insert((UIntOS)~si, userFile->speciesId);
				}

				json.ArrayBeginObject();
				json.ObjectAddInt32(CSTR("id"), userFile->id);
				json.ObjectAddInt32(CSTR("index"), (Int32)startIndex);
				json.ObjectAddStr(CSTR("oriFileName"), userFile->oriFileName);
				json.ObjectAddInt64(CSTR("fileTimeTicks"), userFile->fileTimeTicks);
				json.ObjectAddFloat64(CSTR("lat"), userFile->lat);
				json.ObjectAddFloat64(CSTR("lon"), userFile->lon);
				json.ObjectAddInt32(CSTR("webuserId"), userFile->webuserId);
				json.ObjectAddInt32(CSTR("speciesId"), userFile->speciesId);
				json.ObjectAddInt64(CSTR("captureTimeTicks"), userFile->captureTimeTicks);
				json.ObjectAddInt32(CSTR("rotType"), userFile->rotType);
				json.ObjectAddFloat64(CSTR("cropLeft"), userFile->cropLeft);
				json.ObjectAddFloat64(CSTR("cropTop"), userFile->cropTop);
				json.ObjectAddFloat64(CSTR("cropRight"), userFile->cropRight);
				json.ObjectAddFloat64(CSTR("cropBottom"), userFile->cropBottom);
				json.ObjectAddStrOpt(CSTR("descript"), userFile->descript);
				json.ObjectAddStrOpt(CSTR("location"), userFile->location);
				json.ObjectAddStrOpt(CSTR("camera"), userFile->camera);
				json.ObjectAddInt32(CSTR("locType"), (Int32)userFile->locType);
				json.ObjectAddInt32(CSTR("cateId"), sp->cateId);
				json.ObjectEnd();
			}
			startIndex++;
		}
		json.ArrayEnd();
		json.ObjectBeginArray(CSTR("dataFiles"));
		me->AppendDataFiles(json, user->gpsDataFiles, startTime, endTime, false);
		me->AppendDataFiles(json, user->tempDataFiles, startTime, endTime, false);
		json.ArrayEnd();
		if (user->userType == UserType::Admin)
		{
			json.ObjectBeginArray(CSTR("spList"));
			UIntOS i = 0;
			UIntOS j = spList.GetCount();
			while (i < j)
			{
				if (me->env->SpeciesGet(mutUsage, spList.GetItem(i)).SetTo(sp))
				{
					json.ArrayBeginObject();
					me->AppendSpeciesInfo(json, sp, mutUsage);
					json.ObjectEnd();
				}
				i++;
			}
			json.ArrayEnd();
		}
		return me->ResponseJSON(req, resp, 0, json.Build());
	}
	else
	{
		return me->ResponseJSON(req, resp, 0, CSTR("{}"));
	}

}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcDeletedPhotos(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<OrganWebAPIController> me = NN<OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	NN<WebUserInfo> user;
	if (!env.user.SetTo(user))
	{
		resp->ResponseError(req, Net::WebStatus::SC_UNAUTHORIZED);
		return true;
	}
	Sync::RWMutexUsage mutUsage;
	Data::ArrayListNN<UserFileInfo> files;
	me->env->UserfileGetDeletedList(mutUsage, user->id, files);
	Text::JSONBuilder json(Text::JSONBuilder::OT_ARRAY);
	Data::Timestamp now = Data::Timestamp::UtcNow();
	UIntOS i = 0;
	while (i < files.GetCount())
	{
		NN<UserFileInfo> file = files.GetItemNoCheck(i++);
		NN<SpeciesInfo> species;
		json.ArrayBeginObject();
		json.ObjectAddInt32(CSTR("id"), file->id);
		json.ObjectAddStr(CSTR("oriFileName"), file->oriFileName);
		json.ObjectAddInt32(CSTR("speciesId"), file->speciesId);
		if (me->env->SpeciesGet(mutUsage, file->speciesId).SetTo(species))
			json.ObjectAddInt32(CSTR("cateId"), species->cateId);
		json.ObjectAddInt64(CSTR("captureTimeTicks"), file->captureTimeTicks);
		json.ObjectAddInt64(CSTR("deleteTimeTicks"), file->deleteTime.ToTicks());
		json.ObjectAddInt64(CSTR("purgeTimeTicks"), file->deleteTime.AddDay(30).ToTicks());
		json.ObjectAddBool(CSTR("canRestore"), !file->IsDeleteExpired(now) && me->env->SpeciesGet(mutUsage, file->speciesId).NotNull());
		json.ObjectEnd();
	}
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPhotoDelete(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<OrganWebAPIController> me = NN<OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	NN<WebUserInfo> user;
	Int32 id;
	Int32 day;
	Int32 tzQhr;
	req->ParseHTTPForm();
	if (env.user.SetTo(user) && req->GetHTTPFormInt32(CSTR("fileId"), id) &&
		req->GetHTTPFormInt32(CSTR("d"), day) && req->GetHTTPFormInt32(CSTR("tzQhr"), tzQhr) &&
		tzQhr >= -48 && tzQhr <= 56)
	{
		Data::DateTime dt;
		dt.SetTicks(day * 86400000LL);
		dt.SetTimeZoneQHR((Int8)tzQhr);
		Sync::RWMutexUsage mutUsage;
		if (me->env->UserfileDelete(mutUsage, id, user->id, dt.ToTicks(), dt.ToTicks() + 86400000LL))
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\":\"ok\"}"));
	}
	return me->ResponseJSON(req, resp, 0, CSTR("{\"status\":\"failed\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPhotoRestore(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<OrganWebAPIController> me = NN<OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	NN<WebUserInfo> user;
	Int32 id;
	req->ParseHTTPForm();
	if (env.user.SetTo(user) && req->GetHTTPFormInt32(CSTR("fileId"), id))
	{
		Sync::RWMutexUsage mutUsage;
		if (me->env->UserfileRestore(mutUsage, id, user->id))
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\":\"ok\"}"));
	}
	return me->ResponseJSON(req, resp, 0, CSTR("{\"status\":\"failed\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcBookList(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	Sync::RWMutexUsage mutUsage;
	Data::ArrayListNN<BookInfo> bookList;
	NN<BookInfo> book;
	Text::JSONBuilder json(Text::JSONBuilder::OT_ARRAY);
	me->env->BookGetList(mutUsage, bookList);

	UIntOS i = 0;
	UIntOS j = bookList.GetCount();
	while (i < j)
	{
		book = bookList.GetItemNoCheck(i);
		json.ArrayBeginObject();
		json.ObjectAddInt32(CSTR("id"), book->id);
		json.ObjectAddUInt64(CSTR("speciesCount"), book->species.GetCount());
		json.ObjectAddInt32(CSTR("userfileId"), book->userfileId);
		json.ObjectAddInt64(CSTR("publishDateTicks"), book->publishDate);
		json.ObjectAddStr(CSTR("author"), book->author);
		json.ObjectAddStr(CSTR("title"), book->title);
		json.ObjectAddStr(CSTR("press"), book->press);
		json.ObjectAddStrOpt(CSTR("url"), book->url);
		json.ObjectEnd();

		i++;
	}
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcBookSelect(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	Text::CStringNN json;
	NN<WebUserInfo> user;
	if (env.user.SetTo(user) && user->userType == UserType::Admin)
	{
		req->ParseHTTPForm();
		Sync::RWMutexUsage mutUsage;
		Int32 id;
		if (req->GetHTTPFormInt32(CSTR("id"), id))
		{
			NN<BookInfo> book;
			if (me->env->BookGet(mutUsage, id).SetTo(book))
			{
				me->env->BookSelect(book);
				json = CSTR("{\"status\":\"ok\"}");
			}
			else
			{
				json = CSTR("{\"status\":\"id invalid\"}");
			}
		}
		else
		{
			json = CSTR("{\"status\":\"id not found\"}");
		}
	}
	else
	{
		json = CSTR("{\"status\":\"access denied\"}");
	}
	return me->ResponseJSON(req, resp, 0, json);
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcBookUnselect(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);
	if (env.user.SetTo(user) && user->userType == UserType::Admin)
	{
		me->env->BookSelect(nullptr);
	}
	return me->ResponseJSON(req, resp, 0, CSTR("{}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcBookAdd(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);
	Text::CStringNN msg;
	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
	{
		msg = CSTR("Access denied");
	}
	else
	{
		NN<Text::String> title;
		NN<Text::String> author;
		NN<Text::String> press;
		NN<Text::String> pubDate;
		NN<Text::String> url;
		req->ParseHTTPForm();
		Data::Timestamp ts;
		if (!req->GetHTTPFormStr(CSTR("title")).SetTo(title) || title->leng == 0)
		{
			msg = CSTR("Book Name is empty");
		}
		else if (!req->GetHTTPFormStr(CSTR("author")).SetTo(author) || author->leng == 0)
		{
			msg = CSTR("Author is empty");
		}
		else if (!req->GetHTTPFormStr(CSTR("press")).SetTo(press) || press->leng == 0)
		{
			msg = CSTR("Press is empty");
		}
		else if (!req->GetHTTPFormStr(CSTR("pubDate")).SetTo(pubDate) || (ts = Data::Timestamp(pubDate->ToCString(), 0)).IsNull())
		{
			msg = CSTR("Publish Date is not valid");
		}
		else if (!req->GetHTTPFormStr(CSTR("url")).SetTo(url) || (url->leng > 0 && !url->StartsWith(UTF8STRC("http://")) && !url->StartsWith(UTF8STRC("https://"))))
		{
			msg = CSTR("URL is not valid");
		}
		else
		{
			Sync::RWMutexUsage mutUsage;
			if (me->env->BookAdd(mutUsage, title, author, press, ts, url).NotNull())
			{
				msg = CSTR("ok");
			}
			else
			{
				msg = CSTR("Error in adding book");
			}
		}
	}
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	json.ObjectAddStr(CSTR("status"), msg);
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcBookDetail(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	Sync::RWMutexUsage mutUsage;
	Int32 bookId;
	NN<BookInfo> book;
	NN<WebUserInfo> user;
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	if (req->GetQueryValueI32(CSTR("id"), bookId) && me->env->BookGet(mutUsage, bookId).SetTo(book))
	{
		json.ObjectAddInt32(CSTR("id"), book->id);
		json.ObjectAddUInt64(CSTR("speciesCount"), book->species.GetCount());
		json.ObjectAddInt32(CSTR("userfileId"), book->userfileId);
		json.ObjectAddInt64(CSTR("publishDateTicks"), book->publishDate);
		json.ObjectAddStr(CSTR("author"), book->author);
		json.ObjectAddStr(CSTR("title"), book->title);
		json.ObjectAddStr(CSTR("press"), book->press);
		json.ObjectAddStrOpt(CSTR("url"), book->url);
		if (book->userfileId != 0)
		{
			NN<UserFileInfo> userFile;
			if (me->env->UserfileGet(mutUsage, book->userfileId).SetTo(userFile))
			{
				NN<SpeciesInfo> sp;
				if (me->env->SpeciesGet(mutUsage, userFile->speciesId).SetTo(sp))
				{
					json.ObjectBeginObject(CSTR("userfile"));
					json.ObjectAddInt32(CSTR("id"), userFile->id);
					json.ObjectAddInt32(CSTR("speciesId"), userFile->speciesId);
					json.ObjectAddInt32(CSTR("cateId"), sp->cateId);
					json.ObjectEnd();
				}
			}
		}
		if (env.user.SetTo(user) && user->userType == UserType::Admin)
		{
			json.ObjectAddBool(CSTR("hasFile"), me->env->BookFileExist(book));
		}

		json.ObjectBeginArray(CSTR("species"));
		UIntOS i = 0;
		UIntOS j = book->species.GetCount();
		while (i < j)
		{
			NN<BookSpInfo> bookSp = book->species.GetItemNoCheck(i);
			NN<SpeciesInfo> species;
			if (me->env->SpeciesGet(mutUsage, bookSp->speciesId).SetTo(species))
			{
				json.ArrayBeginObject();
				json.ObjectAddStr(CSTR("dispName"), bookSp->dispName);
				me->AppendSpeciesInfo(json, species, mutUsage);
				json.ObjectEnd();
			}
			i++;
		}
		json.ArrayEnd();
	}
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcBookPhoto(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);
	Text::CStringNN msg;
	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
	{
		msg = CSTR("Access denied");
	}
	else
	{
		Int32 bookId;
		Int32 fileId;
		req->ParseHTTPForm();
		if (!req->GetHTTPFormInt32(CSTR("bookId"), bookId))
		{
			msg = CSTR("Book Id is empty");
		}
		else if (!req->GetHTTPFormInt32(CSTR("fileId"), fileId))
		{
			msg = CSTR("File Id is empty");
		}
		else
		{
			Sync::RWMutexUsage mutUsage;
			if (me->env->BookSetPhoto(mutUsage, bookId, fileId))
			{
				msg = CSTR("ok");
			}
			else
			{
				msg = CSTR("Error in setting book photo");
			}
		}
	}
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	json.ObjectAddStr(CSTR("status"), msg);
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcBookPDF(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);

	Int32 id;
	if (req->GetQueryValueI32(CSTR("id"), id))
	{
		UTF8Char sbuff[512];
		UnsafeArray<UTF8Char> sptr;
		NN<BookInfo> book;
		Sync::RWMutexUsage mutUsage;
		if (!env.user.SetTo(user) || user->userType != UserType::Admin)
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_UNAUTHORIZED);
			return true;
		}
		else if (!me->env->BookGet(mutUsage, id).SetTo(book))
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}

		sptr = me->env->BookGetPath(sbuff, book->id);
		IO::FileStream fs(CSTRZP(sbuff, sptr), IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
		UInt64 fileLen = fs.GetLength();
		if (fileLen <= 16)
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;

		}
		mutUsage.EndUse();

		resp->AddDefHeaders(req);
		resp->AddContentType(CSTR("application/pdf"));
		resp->AddContentLength(fileLen);
		UIntOS readSize;
		UInt64 sizeLeft = fileLen;
		while (sizeLeft > 0)
		{
			readSize = fs.Read(BYTEARR(sbuff));
			if (readSize <= 0)
			{
				break;
			}

			resp->Write(Data::ByteArrayR(sbuff, readSize));
			sizeLeft -= readSize;
		}
		return true;
	}
	else
	{
		resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		return true;
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcSpecies(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);

	Int32 id;
	Int32 cateId;
	if (req->GetQueryValueI32(CSTR("id"), id) &&
		req->GetQueryValueI32(CSTR("cateId"), cateId))
	{
		UIntOS i;
		UIntOS j;
		UTF8Char sbuff[512];
		UnsafeArray<UTF8Char> sptr;
		UnsafeArray<UTF8Char> sptr2;
		Text::StringBuilderUTF8 sb;
		NN<SpeciesInfo> species;
		NN<GroupInfo> group;
		NN<CategoryInfo> cate;
		NN<BookInfo> book;
		NN<UserFileInfo> userFile;
		NN<WebFileInfo> wfile;
		NN<WebUserInfo> user;

		Sync::RWMutexUsage mutUsage;
		if (!me->env->SpeciesGet(mutUsage, id).SetTo(species) || species->cateId != cateId)
		{
			mutUsage.EndUse();
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		}

		Bool notAdmin = (!env.user.SetTo(user) || user->userType != UserType::Admin);
		if (!me->env->GroupGet(mutUsage, species->groupId).SetTo(group) || group->cateId != cateId || (me->env->GroupIsAdmin(group) && notAdmin))
		{
			mutUsage.EndUse();
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		}
		if (!me->env->CateGet(mutUsage, group->cateId).SetTo(cate) || ((cate->flags & 1) && notAdmin))
		{
			mutUsage.EndUse();
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		}

		Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
		json.ObjectBeginObject(CSTR("cate"));
		json.ObjectAddInt32(CSTR("cateId"), cate->cateId);
		json.ObjectAddStr(CSTR("chiName"), cate->chiName);
		json.ObjectAddStr(CSTR("dirName"), cate->dirName);
		json.ObjectAddInt32(CSTR("flags"), cate->flags);
		json.ObjectEnd();

		json.ObjectBeginObject(CSTR("species"));
		me->AppendSpeciesInfo(json, species, mutUsage);
		json.ObjectBeginArray(CSTR("files"));
		Data::ArrayListNN<UserFileInfo> fileList;
		fileList.AddAll(species->files);
		if (env.user.NotNull())
		{
			UserFileDescComparator comparator(env);
			Data::Sort::ArtificialQuickSort::Sort<NN<UserFileInfo>>(fileList, comparator);
		}
		i = 0;
		j = fileList.GetCount();
		while (i < j)
		{
			userFile = fileList.GetItemNoCheck(i);
			json.ArrayBeginObject();
			json.ObjectAddInt32(CSTR("id"), userFile->id);
			json.ObjectAddInt64(CSTR("captureTimeTicks"), userFile->captureTimeTicks);
			json.ObjectAddInt64(CSTR("fileTimeTicks"), userFile->fileTimeTicks);
			json.ObjectAddStrOpt(CSTR("tag"), userFile->tag);
			if (env.user.SetTo(user) && (user->userType == UserType::Admin || userFile->webuserId == user->id))
			{
				json.ObjectAddBool(CSTR("canViewDetails"), true);
				json.ObjectAddStrOpt(CSTR("descript"), userFile->descript);
				if (userFile->webuserId == user->id)
				{
					json.ObjectAddStrOpt(CSTR("location"), userFile->location);
					json.ObjectAddStr(CSTR("oriFileName"), userFile->oriFileName);
				}
				json.ObjectAddFloat64(CSTR("lat"), userFile->lat);
				json.ObjectAddFloat64(CSTR("lon"), userFile->lon);
			}
			json.ObjectEnd();
			i++;
		}
		json.ArrayEnd();

		json.ObjectBeginArray(CSTR("wfiles"));
		i = 0;
		j = species->wfiles.GetCount();
		while (i < j)
		{
			wfile = species->wfiles.GetItemNoCheck(i);
			json.ArrayBeginObject();
			json.ObjectAddInt32(CSTR("id"), wfile->id);
			json.ObjectAddStrOpt(CSTR("tag"), wfile->tag);
			if (env.user.SetTo(user) && user->userType == UserType::Admin)
			{
				json.ObjectAddStr(CSTR("location"), wfile->location);
			}
			json.ObjectAddStr(CSTR("srcUrl"), wfile->srcUrl);
			json.ObjectEnd();

			i++;
		}
		json.ArrayEnd();

		json.ObjectBeginArray(CSTR("webfiles"));
		sptr = cate->srcDir->ConcatTo(sbuff);
		if (IO::Path::PATH_SEPERATOR != '\\')
		{
			Text::StrReplace(sbuff, '\\', IO::Path::PATH_SEPERATOR);
		}
		sptr = species->dirName->ConcatTo(sptr);
		*sptr++ = IO::Path::PATH_SEPERATOR;
		Data::ArrayListICaseStringNN localFiles;
		NN<IO::Path::FindFileSession> findSess;
		IO::Path::PathType pathType;
		sptr2 = Text::StrConcatC(sptr, IO::Path::ALL_FILES, IO::Path::ALL_FILES_LEN);
		if (IO::Path::FindFile(CSTRZP(sbuff, sptr2)).SetTo(findSess))
		{
			while (IO::Path::FindNextFile(sptr, findSess, 0, pathType, 0).SetTo(sptr2))
			{
				UIntOS len = (UIntOS)(sptr2 - sptr);
				if (pathType == IO::Path::PathType::File && (Text::StrEndsWithICaseC(sptr, len, UTF8STRC(".JPG")) || Text::StrEndsWithICaseC(sptr, len, UTF8STRC(".PCX")) || Text::StrEndsWithICaseC(sptr, len, UTF8STRC(".TIF"))))
					localFiles.SortedInsert(Text::String::New(sptr, len - 4));
			}
			IO::Path::FindFileClose(findSess);
		}
		sptr2 = Text::StrConcatC(sptr, UTF8STRC("web.txt"));
		if (IO::Path::GetPathType(CSTRZP(sbuff, sptr2)) == IO::Path::PathType::File)
		{
			Text::PString sarr[4];
			IO::FileStream fs(CSTRZP(sbuff, sptr2), IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Sequential);
			Text::UTF8Reader reader(fs);
			sb.ClearStr();
			while (reader.ReadLine(sb, 4096))
			{
				if (Text::StrSplitP(sarr, 4, sb, '\t') == 3)
				{
					json.ArrayBeginObject();
					json.ObjectAddStr(CSTR("refUrl"), sarr[2].ToCString());
					sptr2 = Text::StrConcatC(sptr, UTF8STRC("web"));
					*sptr2++ = IO::Path::PATH_SEPERATOR;
					sptr2 = Text::StrConcatC(sptr2, sarr[0].v, sarr[0].leng);
					i = Text::StrLastIndexOfCharC(sptr, (UIntOS)(sptr2 - sptr), '.');
					if (i != INVALID_INDEX)
					{
						sptr[i] = 0;
						sptr2 = &sptr[i];
					}
					json.ObjectAddStr(CSTR("fileName"), CSTRZP(sptr, sptr2));
					json.ObjectEnd();
				}
				sb.ClearStr();
			}
		}
		json.ArrayEnd();
		json.ObjectBeginArray(CSTR("localfiles"));
		i = 0;
		while (i < localFiles.GetCount())
		{
			NN<Text::String> fileName = localFiles.GetItemNoCheck(i);
			json.ArrayAddStr(fileName->ToCString());
			fileName->Release();
			i++;
		}
		json.ArrayEnd();

		json.ObjectEnd();

		json.ObjectAddBool(CSTR("isPublic"), me->env->GroupIsPublic(mutUsage, group->id));
		json.ObjectBeginArray(CSTR("groups"));
		me->AppendLocator(json, mutUsage, group, cate);
		json.ArrayEnd();
		if (env.user.SetTo(user) && user->userType == UserType::Admin && me->env->BookGetSelected(mutUsage).SetTo(book))
		{
			json.ObjectBeginObject(CSTR("selectedBook"));
			json.ObjectAddInt32(CSTR("id"), book->id);
			json.ObjectAddStr(CSTR("title"), book->title);
			json.ObjectEnd();
		}
		mutUsage.EndUse();
		return me->ResponseJSON(req, resp, 0, json.Build());
	}
	else
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPhotoDetail(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	req->ParseHTTPForm();
	Int32 id;
	Int32 cateId;
	Int32 fileId;
	if (req->GetHTTPFormInt32(CSTR("id"), id) &&
		req->GetHTTPFormInt32(CSTR("cateId"), cateId))
	{
		NN<SpeciesInfo> species;
		NN<GroupInfo> group;
		NN<CategoryInfo> cate;
		UTF8Char sbuff[512];
		UnsafeArray<UTF8Char> sptr;
		UIntOS i;
		UIntOS j;
		Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
		Sync::RWMutexUsage mutUsage;
		if (!me->env->SpeciesGet(mutUsage, id).SetTo(species) || species->cateId != cateId)
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}

		if (!me->env->GroupGet(mutUsage, species->groupId).SetTo(group))
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		if (!me->env->CateGet(mutUsage, group->cateId).SetTo(cate))
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}

		json.ObjectBeginObject(CSTR("cate"));
		json.ObjectAddInt32(CSTR("cateId"), cate->cateId);
		json.ObjectAddStr(CSTR("chiName"), cate->chiName);
		json.ObjectAddStr(CSTR("dirName"), cate->dirName);
		json.ObjectAddInt32(CSTR("flags"), cate->flags);
		json.ObjectEnd();

		json.ObjectBeginObject(CSTR("sp"));
		me->AppendSpeciesDispInfo(json, species, mutUsage, nullptr);
		json.ObjectEnd();
		Bool owner = false;
		if (req->GetHTTPFormInt32(CSTR("fileId"), fileId))
		{
			Bool found = false;
			NN<UserFileInfo> userFile;
			Data::ArrayListNN<UserFileInfo> fileList;
			fileList.AddAll(species->files);
			if (env.user.NotNull())
			{
				UserFileDescComparator comparator(env);
				Data::Sort::ArtificialQuickSort::Sort<NN<UserFileInfo>>(fileList, comparator);
			}			
			i = 0;
			j = fileList.GetCount();
			while (i < j)
			{
				userFile = fileList.GetItemNoCheck(i);
				if (userFile->id == fileId)
				{
					found = true;
					break;
				}
				i++;
			}
			if (found)
			{
				NN<WebUserInfo> user;
				if (env.user.SetTo(user) && user->id == userFile->webuserId)
				{
					owner = true;
				}
				json.ObjectAddStrOpt(CSTR("descript"), userFile->descript);
				json.ObjectAddStrOpt(CSTR("tag"), userFile->tag);
				if (userFile->fileType == FileType::Audio)
				{
					sptr = me->env->UserfileGetPath(sbuff, userFile);
					UInt64 fileSize = 0;
					NN<Media::MediaFile> mediaFile;
					{
						IO::StmData::FileData fd(CSTRZP(sbuff, sptr), false);
						fileSize = fd.GetDataSize();
						if (Optional<Media::MediaFile>::ConvertFrom(me->env->ParseFileType(fd, IO::ParserType::MediaFile)).SetTo(mediaFile))
						{
							json.ObjectAddUInt64(CSTR("fileSize"), fileSize);
							NN<Media::MediaSource> msrc;
							Data::Duration stmTime;
							if (mediaFile->GetStream(0, 0).SetTo(msrc))
							{
								stmTime = msrc->GetStreamTime();
								json.ObjectAddInt64(CSTR("stmTime"), stmTime.GetTotalMS());

								if (msrc->GetMediaType() == Media::MEDIA_TYPE_AUDIO)
								{
									NN<Media::AudioSource> asrc = NN<Media::AudioSource>::ConvertFrom(msrc);
									Media::AudioFormat format;
									asrc->GetFormat(format);
									json.ObjectAddUInt64(CSTR("frequency"), format.frequency);
									json.ObjectAddUInt64(CSTR("bitPerSample"), format.bitpersample);
									json.ObjectAddUInt64(CSTR("nChannels"), format.nChannels);
								}
							}
							mediaFile.Delete();
						}
					}
				}
				else
				{
					sptr = me->env->UserfileGetPath(sbuff, userFile);
					IO::StmData::FileData fd(CSTRZP(sbuff, sptr), false);
					Media::PhotoInfo info(fd);
					if (info.HasInfo())
					{
						Data::DateTime dt;
						Text::StringBuilderUTF8 sb;
						info.ToString(sb);
						json.ObjectAddStr(CSTR("photoSpec"), sb.ToCString());
						if (info.GetPhotoDate(dt))
							json.ObjectAddTSStr(CSTR("photoDate"), dt.ToTimestamp());
						json.ObjectAddUInt64(CSTR("imgWidth"), info.GetWidth());
						json.ObjectAddUInt64(CSTR("imgHeight"), info.GetHeight());
					}
				}
			}
			if (i < j - 1)
			{
				json.ObjectAddInt32(CSTR("nextType"), 1);
				json.ObjectAddInt32(CSTR("nextId"), fileList.GetItemNoCheck(i + 1)->id);
			}
			else if (species->wfiles.GetCount() != 0)
			{
				NN<WebFileInfo> wfile;
				wfile = species->wfiles.GetItemNoCheck(0);
				json.ObjectAddInt32(CSTR("nextType"), 2);
				json.ObjectAddInt32(CSTR("nextId"), wfile->id);
			}			
		}
		else if (req->GetHTTPFormInt32(CSTR("fileWId"), fileId))
		{
			NN<WebFileInfo> wfile;
			if (species->wfiles.Get(fileId).SetTo(wfile))
			{
				json.ObjectAddStr(CSTR("imgUrl"), wfile->imgUrl);
				json.ObjectAddStr(CSTR("srcUrl"), wfile->srcUrl);
				json.ObjectAddStrOpt(CSTR("tag"), wfile->tag);

				sptr = me->env->GetDataDir()->ConcatTo(sbuff);
				if (sptr[-1] != IO::Path::PATH_SEPERATOR)
				{
					*sptr++ = IO::Path::PATH_SEPERATOR;
				}
				sptr = Text::StrConcatC(sptr, UTF8STRC("WebFile"));
				*sptr++ = IO::Path::PATH_SEPERATOR;
				sptr = Text::StrInt32(sptr, wfile->id >> 10);
				*sptr++ = IO::Path::PATH_SEPERATOR;
				sptr = Text::StrInt32(sptr, wfile->id);
				sptr = Text::StrConcatC(sptr, UTF8STRC(".jpg"));
				mutUsage.EndUse();;

				IO::StmData::FileData fd(CSTRZP(sbuff, sptr), false);
				Media::PhotoInfo info(fd);
				if (info.HasInfo())
				{
					Text::StringBuilderUTF8 sb;
					info.ToString(sb);
					json.ObjectAddStr(CSTR("photoSpec"), sb.ToCString());
					json.ObjectAddUInt64(CSTR("imgWidth"), info.GetWidth());
					json.ObjectAddUInt64(CSTR("imgHeight"), info.GetHeight());
				}
				i = (UIntOS)species->wfiles.GetIndex(fileId);
				if (i < species->wfiles.GetCount() - 1)
				{
					json.ObjectAddInt32(CSTR("nextType"), 2);
					json.ObjectAddInt32(CSTR("nextId"), species->wfiles.GetItemNoCheck(i + 1)->id);
				}
			}
		}
		json.ObjectAddBool(CSTR("isOwner"), owner);
		return me->ResponseJSON(req, resp, 0, json.Build());
	}
	else
	{
		return me->ResponseJSON(req, resp, 0, CSTR("{}"));
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPhotoUpload(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);

	if (!env.user.SetTo(user))
	{
		resp->ResponseError(req, Net::WebStatus::SC_FORBIDDEN);
		return true;
	}
	Sync::RWMutexUsage mutUsage;
	UIntOS i = 0;
	UIntOS fileSize;
	UTF8Char fileName[512];
	UnsafeArray<UTF8Char> fileNameEnd;
	UnsafeArray<const UInt8> fileCont;
	NN<Text::String> location;
	Text::CString msg = nullptr;
	Bool succ = true;
	req->ParseHTTPForm();

	while (true)
	{
		if (!req->GetHTTPFormFile(CSTR("file"), i, fileName, sizeof(fileName), fileNameEnd, fileSize).SetTo(fileCont))
		{
			break;
		}
		location = Text::String::OrEmpty(req->GetHTTPFormStr(CSTR("location")));
		IO::StmData::MemoryDataRef md(fileCont, fileSize);
		md.SetName(CSTRZP(fileName, fileNameEnd));
		NN<Map::MapDrawLayer> layer;
		if (Optional<Map::MapDrawLayer>::ConvertFrom(me->env->ParseFileType(md, IO::ParserType::MapLayer)).SetTo(layer))
		{
			if (layer->GetObjectClass() == Map::MapDrawLayer::OC_GPS_TRACK)
			{
				NN<Map::GPSTrack> gps = NN<Map::GPSTrack>::ConvertFrom(layer);
				succ = me->env->GPSFileAdd(mutUsage, user->id, CSTRZP(fileName, fileNameEnd), gps->GetTrackStartTime(0), gps->GetTrackEndTime(0), fileCont, fileSize, gps, msg);
				layer.Delete();
			}
			else
			{
				layer.Delete();
				succ = false;
				msg = CSTR("Not GPS Track");
			}
		}
		else if (!me->env->UserfileAdd(mutUsage, user->id, user->unorganSpId, CSTRZP(fileName, fileNameEnd), fileCont, fileSize, true, (location->leng == 0)?nullptr:Optional<Text::String>(location)))
		{
			msg = CSTR("Userfile problem");
			succ = false;
		}

		i++;
	}
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	if (succ)
	{
		json.ObjectAddStr(CSTR("status"), CSTR("ok"));
	}
	else
	{
		json.ObjectAddStr(CSTR("status"), CSTR("fail"));
		Text::CStringNN nnmsg;
		if (msg.SetTo(nnmsg))
		{
			json.ObjectAddStr(CSTR("msg"), nnmsg);
		}
		json.ObjectAddUInt64(CSTR("fileSize"), fileSize);
	}
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPhotoName(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);

	if (env.user.SetTo(user))
	{
		Int32 fileId;
		NN<Text::String> desc;
		req->ParseHTTPForm();
		if (req->GetHTTPFormStr(CSTR("desc")).SetTo(desc) && req->GetHTTPFormInt32(CSTR("fileId"), fileId))
		{
			Sync::RWMutexUsage mutUsage;
			NN<UserFileInfo> file;
			if (me->env->UserfileGet(mutUsage, fileId).SetTo(file) && (user->userType == UserType::Admin || file->webuserId == user->id))
			{
				if (me->env->UserfileUpdateDesc(mutUsage, fileId, desc->ToCString()))
				{
					return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
				}
			}
		}
	}
	return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPhotoPos(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);

	Int32 id;
	Double lat;
	Double lon;
	Int32 locType;
	Int64 captureTime;
	NN<WebUserInfo> user;
	req->ParseHTTPForm();
	if (env.user.SetTo(user) && req->GetHTTPFormInt32(CSTR("id"), id) && req->GetHTTPFormDouble(CSTR("lat"), lat) && req->GetHTTPFormDouble(CSTR("lon"), lon) && req->GetHTTPFormInt32(CSTR("locType"), locType) && req->GetHTTPFormInt64(CSTR("captureTime"), captureTime))
	{
		Sync::RWMutexUsage mutUsage;
		NN<UserFileInfo> file;
		if (me->env->UserfileGet(mutUsage, id).SetTo(file) && file->webuserId == user->id)
		{
			Int64 tdiff = file->fileTimeTicks - captureTime;
			if (tdiff >= -900000 && tdiff <= 900000)
			{
				if (me->env->UserfileUpdatePos(mutUsage, id, Data::Timestamp(captureTime, 0), lat, lon, (LocType)locType))
				{
					return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
				}
			}
		}
	}
	return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPhotoSetDesc(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);

	Int32 id;
	NN<Text::String> descript;
	NN<WebUserInfo> user;
	req->ParseHTTPForm();
	if (env.user.SetTo(user) && req->GetHTTPFormInt32(CSTR("id"), id) && req->GetHTTPFormStr(CSTR("descript")).SetTo(descript))
	{
		Sync::RWMutexUsage mutUsage;
		NN<UserFileInfo> file;
		if (me->env->UserfileGet(mutUsage, id).SetTo(file) && (user->userType == UserType::Admin || file->webuserId == user->id))
		{
			if (me->env->UserfileUpdateDesc(mutUsage, id, descript->ToCString()))
			{
				return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
			}
		}
	}
	return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPhotoSetTag(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);

	Int32 id;
	Int32 spId;
	NN<Text::String> tag;
	NN<WebUserInfo> user;
	req->ParseHTTPForm();
	if (env.user.SetTo(user) && req->GetHTTPFormStr(CSTR("tag")).SetTo(tag) && user->userType == UserType::Admin)
	{
		Sync::RWMutexUsage mutUsage;
		NN<UserFileInfo> file;
		if (req->GetHTTPFormInt32(CSTR("fileId"), id) && me->env->UserfileGet(mutUsage, id).SetTo(file))
		{
			if (me->env->UserfileUpdateTag(mutUsage, id, tag->ToCString()))
			{
				return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
			}
		}
		else if (req->GetHTTPFormInt32(CSTR("fileWId"), id) && req->GetHTTPFormInt32(CSTR("speciesId"), spId))
		{
			Sync::RWMutexUsage mutUsage;
			if (me->env->SpeciesUpdateWebTag(mutUsage, spId, id, tag->ToCString()))
			{
				return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
			}
		}
	}
	return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPhotoRotate(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);

	Int32 id;
	NN<WebUserInfo> user;
	req->ParseHTTPForm();
	if (env.user.SetTo(user) && req->GetHTTPFormInt32(CSTR("id"), id))
	{
		Sync::RWMutexUsage mutUsage;
		NN<UserFileInfo> file;
		if (me->env->UserfileGet(mutUsage, id).SetTo(file) && (user->userType == UserType::Admin || file->webuserId == user->id))
		{
			if (me->env->UserfileUpdateRotType(mutUsage, id, (file->rotType + 1) & 3))
			{
				return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
			}
		}
	}
	return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPhotoSetSpPhoto(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);

	Int32 id;
	Int32 speciesId;
	NN<WebUserInfo> user;
	req->ParseHTTPForm();
	if (env.user.SetTo(user) && req->GetHTTPFormInt32(CSTR("speciesId"), speciesId))
	{
		if (req->GetHTTPFormInt32(CSTR("id"), id))
		{
			Sync::RWMutexUsage mutUsage;
			NN<UserFileInfo> file;
			if (me->env->UserfileGet(mutUsage, id).SetTo(file) && (user->userType == UserType::Admin || file->webuserId == user->id))
			{
				if (me->env->SpeciesSetPhotoId(mutUsage, speciesId, id))
				{
					return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
				}
			}
		}
		else if (req->GetHTTPFormInt32(CSTR("fileWId"), id) && (user->userType == UserType::Admin))
		{
			Sync::RWMutexUsage mutUsage;
			if (me->env->SpeciesSetPhotoWId(mutUsage, speciesId, id, true))
			{
				return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
			}
		}
	}
	return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPhotoTagDef(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);

	Int32 id;
	Int32 speciesId;
	NN<WebUserInfo> user;
	req->ParseHTTPForm();
	if (env.user.SetTo(user) && req->GetHTTPFormInt32(CSTR("speciesId"), speciesId))
	{
		if (req->GetHTTPFormInt32(CSTR("id"), id))
		{
			Sync::RWMutexUsage mutUsage;
			NN<UserFileInfo> file;
			if (me->env->UserfileGet(mutUsage, id).SetTo(file) && (user->userType == UserType::Admin || file->webuserId == user->id))
			{
				if (me->env->SpeciesSetTagDef(mutUsage, speciesId, id))
				{
					return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
				}
			}
		}
		else if (req->GetHTTPFormInt32(CSTR("fileWId"), id) && (user->userType == UserType::Admin))
		{
			Sync::RWMutexUsage mutUsage;
			if (me->env->SpeciesWSetTagDef(mutUsage, speciesId, id))
			{
				return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
			}
		}
	}
	return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcUnfinPeak(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);

	Sync::RWMutexUsage mutUsage;
	Data::ArrayListNN<PeakInfo> peaks;
	Text::JSONBuilder json(Text::JSONBuilder::ObjectType::OT_ARRAY);
	NN<PeakInfo> peak;
	Math::Vector3D pt;
	me->env->PeakGetUnfin(mutUsage, peaks);
	if (peaks.GetCount() > 0)
	{
		Optional<Math::CSys::CoordinateSystem> csysHK = Math::CSys::CoordinateSystemManager::CreateProjCoordinateSystemDefName(Math::CSys::CoordinateSystemManager::PCST_HK80);
		Optional<Math::CSys::CoordinateSystem> csysMO = Math::CSys::CoordinateSystemManager::CreateProjCoordinateSystemDefName(Math::CSys::CoordinateSystemManager::PCST_MACAU_GRID);
		NN<Math::CSys::CoordinateSystem> csysWGS84 = Math::CSys::CoordinateSystemManager::CreateWGS84Csys();
		NN<Math::CSys::CoordinateSystem> csys;
		Data::ArrayIterator<NN<PeakInfo>> it = peaks.Iterator();
		while (it.HasNext())
		{
			peak = it.Next();
			json.ArrayBeginObject();
			json.ObjectAddInt32(CSTR("id"), peak->id);
			json.ObjectAddStr(CSTR("refId"), peak->refId);
			json.ObjectAddStr(CSTR("district"), peak->district);
			if (peak->csys == 1 && csysHK.SetTo(csys))
			{
				pt = Math::CSys::CoordinateSystem::Convert3D(csys, csysWGS84, Math::Vector3D(peak->mapX, peak->mapY, peak->markedHeight));
			}
			else if (peak->csys == 2 && csysMO.SetTo(csys))
			{
				pt = Math::CSys::CoordinateSystem::Convert3D(csys, csysWGS84, Math::Vector3D(peak->mapX, peak->mapY, peak->markedHeight));
			}
			else
			{
				pt = Math::Vector3D(peak->mapX, peak->mapY, peak->markedHeight);
			}
			json.ObjectAddFloat64(CSTR("lon"), pt.GetLon());
			json.ObjectAddFloat64(CSTR("lat"), pt.GetLat());
			json.ObjectAddFloat64(CSTR("height"), pt.GetZ());
			json.ObjectAddInt32(CSTR("status"), peak->status);
			json.ObjectAddStrOpt(CSTR("name"), peak->name);
			json.ObjectAddStrOpt(CSTR("type"), peak->type);
			json.ObjectEnd();
		}
		csysHK.Delete();
		csysMO.Delete();
		csysWGS84.Delete();
	}
	me->env->PeakFreeAll(peaks);
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcUpdatePeak(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);

	Int32 id;
	Int32 status;
	NN<WebUserInfo> user;
	req->ParseHTTPForm();
	if (env.user.SetTo(user) && user->userType == UserType::Admin && req->GetHTTPFormInt32(CSTR("id"), id) && req->GetHTTPFormInt32(CSTR("status"), status))
	{
		Sync::RWMutexUsage mutUsage;
		if (me->env->PeakUpdateStatus(mutUsage, id, status))
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
		}
	}
	return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcGroupTypes(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);

	Int32 cateId;
	NN<CategoryInfo> cate;
	Sync::RWMutexUsage mutUsage;
	if (req->GetQueryValueI32(CSTR("cateId"), cateId) && me->env->CateGet(mutUsage, cateId).SetTo(cate))
	{
		NN<GroupTypeInfo> groupType;
		Text::JSONBuilder json(Text::JSONBuilder::OT_ARRAY);
		UIntOS i = 0;
		UIntOS j = cate->groupTypes.GetCount();
		while (i < j)
		{
			groupType = cate->groupTypes.GetItemNoCheck(i);
			json.ArrayBeginObject();
			json.ObjectAddInt32(CSTR("id"), groupType->id);
			json.ObjectAddStr(CSTR("chiName"), groupType->chiName);
			json.ObjectAddStr(CSTR("engName"), groupType->engName);
			json.ObjectEnd();
			i++;
		}
		return me->ResponseJSON(req, resp, 0, json.Build());
	}
	else
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcGroupAdd(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);

	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
	{
		resp->ResponseError(req, Net::WebStatus::SC_FORBIDDEN);
		return true;
	}
	req->ParseHTTPForm();
	Int32 cateId;
	Int32 parentId;
	NN<Text::String> chiName;
	NN<Text::String> engName;
	NN<Text::String> descript;
	Int32 groupType;
	Int32 adminOnly;
	if (req->GetHTTPFormInt32(CSTR("cateId"), cateId) &&
		req->GetHTTPFormInt32(CSTR("parentId"), parentId) &&
		req->GetHTTPFormStr(CSTR("chiName")).SetTo(chiName) &&
		req->GetHTTPFormStr(CSTR("engName")).SetTo(engName) &&
		req->GetHTTPFormStr(CSTR("descript")).SetTo(descript) &&
		req->GetHTTPFormInt32(CSTR("groupType"), groupType) &&
		req->GetHTTPFormInt32(CSTR("adminOnly"), adminOnly))
	{
		Sync::RWMutexUsage mutUsage;
		GroupFlags groupFlags = GF_NONE;
		if (adminOnly)
		{
			groupFlags = (GroupFlags)(groupFlags | GF_ADMIN_ONLY);
		}
		Int32 id;
		if ((id = me->env->GroupAdd(mutUsage, engName->ToCString(), chiName->ToCString(), parentId, descript->ToCString(), groupType, cateId, groupFlags)) != 0)
		{
			Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
			json.ObjectAddInt32(CSTR("id"), id);
			json.ObjectAddStr(CSTR("status"), CSTR("ok"));
			return me->ResponseJSON(req, resp, 0, json.Build());
		}
		else
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\"}"));
		}
	}
	else
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcGroupModify(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);

	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
	{
		resp->ResponseError(req, Net::WebStatus::SC_FORBIDDEN);
		return true;
	}
	req->ParseHTTPForm();
	Int32 id;
	Int32 cateId;
	NN<Text::String> chiName;
	NN<Text::String> engName;
	NN<Text::String> descript;
	Int32 groupType;
	Int32 adminOnly;
	if (req->GetHTTPFormInt32(CSTR("id"), id) &&
		req->GetHTTPFormInt32(CSTR("cateId"), cateId) &&
		req->GetHTTPFormStr(CSTR("chiName")).SetTo(chiName) &&
		req->GetHTTPFormStr(CSTR("engName")).SetTo(engName) &&
		req->GetHTTPFormStr(CSTR("descript")).SetTo(descript) &&
		req->GetHTTPFormInt32(CSTR("groupType"), groupType) &&
		req->GetHTTPFormInt32(CSTR("adminOnly"), adminOnly))
	{
		Sync::RWMutexUsage mutUsage;
		NN<GroupInfo> group;
		if (!me->env->GroupGet(mutUsage, id).SetTo(group) || group->cateId != cateId)
		{
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		}
		GroupFlags groupFlags = GF_NONE;
		if (adminOnly)
		{
			groupFlags = (GroupFlags)(groupFlags | GF_ADMIN_ONLY);
		}
		if (me->env->GroupModify(mutUsage, id, engName->ToCString(), chiName->ToCString(), descript->ToCString(), groupType, groupFlags))
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
		}
		else
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\"}"));
		}
	}
	else
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcGroupDelete(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);

	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
	{
		resp->ResponseError(req, Net::WebStatus::SC_FORBIDDEN);
		return true;
	}
	req->ParseHTTPForm();
	Int32 id;
	Int32 cateId;
	if (req->GetHTTPFormInt32(CSTR("id"), id) &&
		req->GetHTTPFormInt32(CSTR("cateId"), cateId))
	{
		Sync::RWMutexUsage mutUsage;
		NN<GroupInfo> group;
		if (!me->env->GroupGet(mutUsage, id).SetTo(group) || group->cateId != cateId)
		{
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		}
		if (me->env->GroupDelete(mutUsage, id))
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
		}
		else
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\"}"));
		}
	}
	else
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
}

//https://sswroom.no-ip.org/api/groupdetail?id=23893&cateId=102
Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcGroupDetail(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);
	Int32 groupId;
	Int32 cateId;
	Bool isAdmin = false;
	if (env.user.SetTo(user) && user->userType == UserType::Admin)
	{
		isAdmin = true;
	}

	if (!req->GetQueryValueI32(CSTR("id"), groupId) || !req->GetQueryValueI32(CSTR("cateId"), cateId))
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	NN<GroupInfo> group;
	NN<CategoryInfo> cate;
	Sync::RWMutexUsage groupMutUsage;
	if (!me->env->CateGet(groupMutUsage, cateId).SetTo(cate) || ((cate->flags & 1) && !isAdmin))
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	else if (!me->env->GroupGet(groupMutUsage, groupId).SetTo(group) || group->cateId != cateId)
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	else if (me->env->GroupIsAdmin(group) && !isAdmin)
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	else
	{
		Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
		json.ObjectBeginObject(CSTR("group"));
		me->AppendGroupInfo(json, group);
		json.ObjectEnd();
		json.ObjectAddBool(CSTR("isPublic"), me->env->GroupIsPublic(groupMutUsage, group->id));
		json.ObjectBeginArray(CSTR("locators"));
		NN<GroupInfo> locator = group;
		while (true)
		{
			json.ArrayBeginObject();
			json.ObjectAddInt32(CSTR("id"), locator->id);
			json.ObjectAddInt32(CSTR("cateId"), locator->cateId);
			json.ObjectAddInt32(CSTR("groupType"), locator->groupType);
			json.ObjectAddStr(CSTR("engName"), locator->engName);
			json.ObjectAddStr(CSTR("chiName"), locator->chiName);
			json.ObjectEnd();
			if (!me->env->GroupGet(groupMutUsage, locator->parentId).SetTo(locator))
				break;
		}
		json.ArrayEnd();
		Optional<BookInfo> selectedBook = nullptr;
		if (isAdmin)
		{
			selectedBook = me->env->BookGetSelected(groupMutUsage);
		}
		UIntOS i = 0;
		UIntOS j = group->species.GetCount();
		json.ObjectBeginArray(CSTR("childSpecies"));
		while (i < j)
		{
			NN<SpeciesInfo> sp = group->species.GetItemNoCheck(i);
			me->AppendArraySpeciesDispInfo(json, sp, groupMutUsage, selectedBook);
			i++;
		}
		json.ArrayEnd();
		json.ObjectBeginArray(CSTR("childGroups"));
		NN<GroupInfo> childGroup;
		i = 0;
		j = group->groups.GetCount();
		while (i < j)
		{
			childGroup = group->groups.GetItemNoCheck(i);
			if ((childGroup->flags & 1) == 0 || isAdmin)
			{
				json.ArrayBeginObject();
				me->AppendGroupDispInfo(json, childGroup);
				json.ObjectEnd();
			}
			i++;
		}
		json.ArrayEnd();
		return me->ResponseJSON(req, resp, 0, json.Build());
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcGroupSpecies(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);
	Int32 groupId;
	Int32 cateId;
	Optional<BookInfo> selectedBook = nullptr;
	Bool isAdmin = false;
	if (env.user.SetTo(user) && user->userType == UserType::Admin)
	{
		isAdmin = true;
	}

	if (!req->GetQueryValueI32(CSTR("id"), groupId) || !req->GetQueryValueI32(CSTR("cateId"), cateId))
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	Bool inclAll = false;
	Int32 tmpVal;
	if (req->GetQueryValueI32(CSTR("inclAll"), tmpVal) && tmpVal != 0)
	{
		inclAll = true;
	}
	NN<GroupInfo> group;
	NN<CategoryInfo> cate;
	Sync::RWMutexUsage groupMutUsage;
	if (!me->env->CateGet(groupMutUsage, cateId).SetTo(cate) || ((cate->flags & 1) && !isAdmin))
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	else if (!me->env->GroupGet(groupMutUsage, groupId).SetTo(group) || group->cateId != cateId)
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	else if (me->env->GroupIsAdmin(group) && !isAdmin)
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	else
	{
		if (isAdmin)
		{
			selectedBook = me->env->BookGetSelected(groupMutUsage);
		}
		Data::StringMapNN<SpeciesInfo> spMap;
		NN<SpeciesInfo> sp;
		me->env->GetGroupSpecies(groupMutUsage, group, spMap, env.user);
		Text::JSONBuilder json(Text::JSONBuilder::OT_ARRAY);
		UIntOS i = 0;
		UIntOS j = spMap.GetCount();
		while (i < j)
		{
			sp = spMap.GetItemNoCheck(i);
			if (inclAll || ((sp->flags & 9) != 0))
			{
				me->AppendArraySpeciesDispInfo(json, sp, groupMutUsage, selectedBook);
			}
			i++;
		}
		json.ArrayEnd();
		return me->ResponseJSON(req, resp, 0, json.Build());
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcGroupSearch(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);
	Int32 groupId;
	Int32 cateId;
	NN<Text::String> searchStr;
	Bool isAdmin = false;
	if (env.user.SetTo(user) && user->userType == UserType::Admin)
	{
		isAdmin = true;
	}
	req->ParseHTTPForm();
	if (!req->GetHTTPFormInt32(CSTR("id"), groupId) || !req->GetHTTPFormInt32(CSTR("cateId"), cateId) || !req->GetHTTPFormStr(CSTR("searchStr")).SetTo(searchStr))
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	NN<GroupInfo> group;
	NN<CategoryInfo> cate;
	Sync::RWMutexUsage groupMutUsage;
	if (!me->env->CateGet(groupMutUsage, cateId).SetTo(cate) || ((cate->flags & 1) && !isAdmin))
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	else if (!me->env->GroupGet(groupMutUsage, groupId).SetTo(group) || group->cateId != cateId)
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	else if (me->env->GroupIsAdmin(group) && !isAdmin)
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	else
	{

		Data::ArrayListDbl speciesIndice;
		Data::ArrayListNN<SpeciesInfo> speciesObjs;
		Data::ArrayListDbl groupIndice;
		Data::ArrayListNN<GroupInfo> groupObjs;
		Optional<BookInfo> selectedBook = nullptr;
		if (isAdmin)
		{
			selectedBook = me->env->BookGetSelected(groupMutUsage);
		}
		NN<SpeciesInfo> sp;
		me->env->SearchInGroup(groupMutUsage, group, searchStr->v, searchStr->leng, speciesIndice, speciesObjs, groupIndice, groupObjs, env.user);

		Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
		UIntOS i;
		UIntOS j;
		json.ObjectBeginArray(CSTR("species"));
		i = 0;
		j = speciesObjs.GetCount();
		while (i < j)
		{
			sp = speciesObjs.GetItemNoCheck(i);
			json.ArrayBeginObject();
			me->AppendSpeciesDispInfo(json, sp, groupMutUsage, selectedBook);
			json.ObjectEnd();
			i++;
		}
		json.ArrayEnd();

		json.ObjectBeginArray(CSTR("groups"));
		i = 0;
		j = groupObjs.GetCount();
		while (i < j)
		{
			group = groupObjs.GetItemNoCheck(i);
			if ((group->flags & 1) == 0 || isAdmin)
			{
				json.ArrayBeginObject();
				me->AppendGroupDispInfo(json, group);
				json.ObjectAddFloat64(CSTR("score"), groupIndice.GetItem(i));
				json.ObjectEnd();
			}
			i++;
		}
		json.ArrayEnd();
		return me->ResponseJSON(req, resp, 0, json.Build());
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcSpeciesAdd(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);

	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
	{
		resp->ResponseError(req, Net::WebStatus::SC_FORBIDDEN);
		return true;
	}
	req->ParseHTTPForm();
	Int32 cateId;
	Int32 groupId;
	NN<Text::String> sciName;
	NN<Text::String> engName;
	NN<Text::String> chiName;
	NN<Text::String> descript;
	Int32 bookIgn;
	if (req->GetHTTPFormInt32(CSTR("cateId"), cateId) &&
		req->GetHTTPFormInt32(CSTR("groupId"), groupId) &&
		req->GetHTTPFormStr(CSTR("sciName")).SetTo(sciName) &&
		req->GetHTTPFormStr(CSTR("engName")).SetTo(engName) &&
		req->GetHTTPFormStr(CSTR("chiName")).SetTo(chiName) &&
		req->GetHTTPFormStr(CSTR("descript")).SetTo(descript))
	{
		Sync::RWMutexUsage mutUsage;
		NN<GroupInfo> group;
		if (!me->env->GroupGet(mutUsage, groupId).SetTo(group))
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		if (group->cateId != cateId)
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		if (!me->env->SpeciesGetByName(mutUsage, sciName).IsNull())
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\", \"message\": \"Species already exist\"}"));
		}
		Text::StringBuilderUTF8 sb;
		if ((!req->GetHTTPFormInt32(CSTR("bookIgn"), bookIgn) || bookIgn == 0) && me->env->SpeciesBookIsExist(mutUsage, sciName->ToCString(), sb))
		{
			Text::StringBuilderUTF8 msg;
			Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
			json.ObjectAddStr(CSTR("status"), CSTR("confirm"));
			msg.AppendC(UTF8STRC("Species already exist in book: "));
			msg.AppendC(sb.ToString(), sb.GetLength());
			msg.AppendC(UTF8STRC(", continue?"));
			json.ObjectAddStr(CSTR("message"), msg.ToCString());
			return me->ResponseJSON(req, resp, 0, json.Build());
		}

		sb.ClearStr();
		sb.Append(sciName);
		sb.ToLower();
		sb.ReplaceStr(UTF8STRC(" "), UTF8STRC("_"));
		sb.ReplaceStr(UTF8STRC("."), UTF8STRC(""));
		Int32 spId = me->env->SpeciesAdd(mutUsage, engName->ToCString(), chiName->ToCString(), sciName->ToCString(), groupId, descript->ToCString(), sb.ToCString(), CSTR(""), cateId);
		if (spId != 0)
		{
			sb.ClearStr();
			sb.AppendC(UTF8STRC("{\"status\": \"ok\", \"id\": "));
			sb.AppendI32(spId);
			sb.AppendC(UTF8STRC("}"));
			return me->ResponseJSON(req, resp, 0, sb.ToCString());
		}
		else
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\", \"message\": \"Error adding species\"}"));
		}
	}
	else
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcSpeciesModify(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);

	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
	{
		resp->ResponseError(req, Net::WebStatus::SC_FORBIDDEN);
		return true;
	}
	req->ParseHTTPForm();
	Int32 id;
	Int32 cateId;
	Int32 groupId;
	NN<Text::String> sciName;
	NN<Text::String> engName;
	NN<Text::String> chiName;
	NN<Text::String> descript;
	Int32 bookIgn;
	if (req->GetHTTPFormInt32(CSTR("id"), id) &&
		req->GetHTTPFormInt32(CSTR("cateId"), cateId) &&
		req->GetHTTPFormInt32(CSTR("groupId"), groupId) &&
		req->GetHTTPFormStr(CSTR("sciName")).SetTo(sciName) &&
		req->GetHTTPFormStr(CSTR("engName")).SetTo(engName) &&
		req->GetHTTPFormStr(CSTR("chiName")).SetTo(chiName) &&
		req->GetHTTPFormStr(CSTR("descript")).SetTo(descript))
	{
		Sync::RWMutexUsage mutUsage;
		NN<GroupInfo> group;
		NN<SpeciesInfo> sp;
		if (!me->env->GroupGet(mutUsage, groupId).SetTo(group))
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		if (group->cateId != cateId)
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		if (!me->env->SpeciesGet(mutUsage, id).SetTo(sp) || sp->groupId != groupId || sp->cateId != cateId)
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		Bool nameChg = !sciName->Equals(sp->sciName);
		if (nameChg && !me->env->SpeciesGetByName(mutUsage, sciName).IsNull())
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\", \"message\": \"Species already exist\"}"));
		}
		Text::StringBuilderUTF8 sb;
		if (nameChg && (!req->GetHTTPFormInt32(CSTR("bookIgn"), bookIgn) || bookIgn == 0) && me->env->SpeciesBookIsExist(mutUsage, sciName->ToCString(), sb))
		{
			Text::StringBuilderUTF8 msg;
			Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
			json.ObjectAddStr(CSTR("status"), CSTR("confirm"));
			msg.AppendC(UTF8STRC("Species already exist in book: "));
			msg.AppendC(sb.ToString(), sb.GetLength());
			msg.AppendC(UTF8STRC(", continue?"));
			json.ObjectAddStr(CSTR("message"), msg.ToCString());
			return me->ResponseJSON(req, resp, 0, json.Build());
		}

		sb.ClearStr();
		sb.Append(sciName);
		sb.ToLower();
		sb.ReplaceStr(UTF8STRC(" "), UTF8STRC("_"));
		sb.ReplaceStr(UTF8STRC("."), UTF8STRC(""));
		if (me->env->SpeciesModify(mutUsage, id, engName->ToCString(), chiName->ToCString(), sciName->ToCString(), descript->ToCString(), sb.ToCString()))
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
		}
		else
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\", \"message\": \"Error modifying species\"}"));
		}
	}
	else
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcSpeciesDelete(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);

	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
	{
		resp->ResponseError(req, Net::WebStatus::SC_FORBIDDEN);
		return true;
	}
	req->ParseHTTPForm();
	Int32 id;
	Int32 cateId;
	Int32 groupId;
	if (req->GetHTTPFormInt32(CSTR("id"), id) &&
		req->GetHTTPFormInt32(CSTR("cateId"), cateId) &&
		req->GetHTTPFormInt32(CSTR("groupId"), groupId))
	{
		Sync::RWMutexUsage mutUsage;
		NN<GroupInfo> group;
		NN<SpeciesInfo> sp;
		if (!me->env->GroupGet(mutUsage, groupId).SetTo(group))
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		if (group->cateId != cateId)
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		if (!me->env->SpeciesGet(mutUsage, id).SetTo(sp) || sp->groupId != groupId || sp->cateId != cateId || sp->files.GetCount() > 0 || sp->books.GetCount() > 0 || sp->wfiles.GetCount() > 0)
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		if (me->env->SpeciesDelete(mutUsage, id))
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
		}
		else
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\", \"message\": \"Error deleting species\"}"));
		}
	}
	else
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcSpeciesBook(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);

	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
	{
		resp->ResponseError(req, Net::WebStatus::SC_FORBIDDEN);
		return true;
	}
	req->ParseHTTPForm();
	Int32 id;
	Int32 cateId;
	Int32 groupId;
	NN<Text::String> bookName;
	if (req->GetHTTPFormInt32(CSTR("id"), id) &&
		req->GetHTTPFormInt32(CSTR("cateId"), cateId) &&
		req->GetHTTPFormInt32(CSTR("groupId"), groupId) &&
		req->GetHTTPFormStr(CSTR("bookName")).SetTo(bookName) && bookName->leng > 2)
	{
		Sync::RWMutexUsage mutUsage;
		NN<GroupInfo> group;
		NN<SpeciesInfo> sp;
		if (!me->env->GroupGet(mutUsage, groupId).SetTo(group))
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		if (group->cateId != cateId)
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		if (!me->env->SpeciesGet(mutUsage, id).SetTo(sp) || sp->groupId != groupId || sp->cateId != cateId)
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}

		if (me->env->BookAddSpecies(mutUsage, sp->speciesId, bookName, false))
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"ok\"}"));
		}
		else
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\": \"failed\", \"message\": \"Error adding species to book\"}"));
		}
	}
	else
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcSpeciesAction(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<OrganWebAPIController> me = NN<OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	OrganWebSession webSess(me->ParseRequestEnv(req, resp, env, true));
	NN<WebUserInfo> user;
	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
		return resp->ResponseError(req, Net::WebStatus::SC_FORBIDDEN);

	req->ParseHTTPForm();
	Int32 id;
	Int32 cateId;
	NN<Text::String> action;
	if (!req->GetHTTPFormInt32(CSTR("id"), id) || !req->GetHTTPFormInt32(CSTR("cateId"), cateId) || !req->GetHTTPFormStr(CSTR("action")).SetTo(action))
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	Sync::RWMutexUsage mutUsage;
	NN<SpeciesInfo> species;
	NN<GroupInfo> group;
	if (!me->env->SpeciesGet(mutUsage, id).SetTo(species) || species->cateId != cateId || !me->env->GroupGet(mutUsage, species->groupId).SetTo(group) || group->cateId != cateId)
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);

	Bool success = false;
	if (action->Equals(UTF8STRC("setphoto")))
	{
		success = me->env->GroupSetPhotoSpecies(mutUsage, group->id, id);
	}
	else if (action->Equals(UTF8STRC("bookspecies")))
	{
		NN<Text::String> bookName;
		UInt32 allowDuplicate = 0;
		if (!req->GetHTTPFormStr(CSTR("bookName")).SetTo(bookName) || bookName->leng == 0)
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		req->GetHTTPFormUInt32(CSTR("allowDuplicate"), allowDuplicate);
		success = me->env->BookAddSpecies(mutUsage, id, bookName, allowDuplicate != 0);
	}
	else if (action->Equals(UTF8STRC("webfile")))
	{
		NN<Text::String> imgURL;
		NN<Text::String> srcURL;
		Optional<Text::String> location = req->GetHTTPFormStr(CSTR("location"));
		if (!req->GetHTTPFormStr(CSTR("imgURL")).SetTo(imgURL) || !req->GetHTTPFormStr(CSTR("srcURL")).SetTo(srcURL) || imgURL->leng == 0 || srcURL->leng == 0)
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		success = me->env->SpeciesAddWebfile(mutUsage, id, imgURL->ToCString(), srcURL->ToCString(), Text::String::OrEmpty(location)->ToCString());
	}
	else
	{
		NN<Data::ArrayListInt32> picked;
		if (!env.pickObjs.SetTo(picked))
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		Bool pickAll = action->Equals(UTF8STRC("pickall"));
		Bool pickSelected = action->Equals(UTF8STRC("picksel"));
		Bool placeAll = action->Equals(UTF8STRC("placeall"));
		Bool placeSelected = action->Equals(UTF8STRC("place"));
		Bool mergeSelected = action->Equals(UTF8STRC("placemerge"));
		if (!pickAll && !pickSelected && !placeAll && !placeSelected && !mergeSelected)
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		Data::Int32FastMapNative<Bool> ids;
		NN<Text::String> idList;
		if (req->GetHTTPFormStr(CSTR("ids")).SetTo(idList) && idList->leng > 0)
		{
			Text::StringBuilderUTF8 sb;
			Text::PString parts[2];
			sb.Append(idList);
			parts[1] = sb;
			UIntOS n;
			Int32 itemId;
			do
			{
				n = Text::StrSplitP(parts, 2, parts[1], ',');
				if (!parts[0].ToInt32(itemId))
					return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
				ids.Put(itemId, true);
			}
			while (n == 2);
		}
		if ((placeSelected || mergeSelected) && ids.GetCount() == 0)
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		if (pickAll || pickSelected)
		{
			picked->Clear();
			env.pickObjType = PickObjType::UserFile;
			webSess.SetPickObjType(env.pickObjType);
			UIntOS i = 0;
			while (i < species->files.GetCount())
			{
				Int32 itemId = species->files.GetItemNoCheck(i)->id;
				if (pickAll || ids.Get(itemId))
					picked->SortedInsert(itemId);
				i++;
			}
			success = true;
		}
		else if ((placeAll || placeSelected) && env.pickObjType == PickObjType::UserFile)
		{
			success = true;
			UIntOS i = 0;
			while (i < picked->GetCount())
			{
				Int32 itemId = picked->GetItem(i);
				if (placeAll || ids.Get(itemId))
				{
					if (me->env->UserfileMove(mutUsage, itemId, id, cateId))
					{
						picked->RemoveAt(i);
						continue;
					}
					success = false;
				}
				i++;
			}
		}
		else if (mergeSelected && env.pickObjType == PickObjType::Species)
		{
			success = true;
			UIntOS i = 0;
			while (i < picked->GetCount())
			{
				Int32 itemId = picked->GetItem(i);
				if (ids.Get(itemId))
				{
					if (me->env->SpeciesMerge(mutUsage, itemId, id, cateId))
					{
						picked->RemoveAt(i);
						continue;
					}
					success = false;
				}
				i++;
			}
		}
		if (!pickAll && !pickSelected && picked->GetCount() == 0)
			webSess.SetPickObjType(PickObjType::Unknown);
	}
	if (success)
		return me->ResponseJSON(req, resp, 0, CSTR("{\"status\":\"ok\"}"));
	if (action->Equals(UTF8STRC("place")) || action->Equals(UTF8STRC("placeall")) || action->Equals(UTF8STRC("placemerge")))
		return me->ResponseJSON(req, resp, 0, CSTR("{\"status\":\"failed\",\"message\":\"Operation failed; some changes may have been applied. Reload to check.\"}"));
	return me->ResponseJSON(req, resp, 0, CSTR("{\"status\":\"failed\",\"message\":\"Operation failed\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcSpeciesDetail(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	req->ParseHTTPForm();
	Int32 id;
	Int32 cateId;
	Int32 groupId;
	if (req->GetHTTPFormInt32(CSTR("id"), id) &&
		req->GetHTTPFormInt32(CSTR("cateId"), cateId) &&
		req->GetHTTPFormInt32(CSTR("groupId"), groupId))
	{
		Sync::RWMutexUsage mutUsage;
		NN<GroupInfo> group;
		NN<SpeciesInfo> sp;
		NN<CategoryInfo> cate;
		if (!me->env->GroupGet(mutUsage, groupId).SetTo(group))
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		if (group->cateId != cateId)
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		if (!me->env->SpeciesGet(mutUsage, id).SetTo(sp) || sp->groupId != groupId || sp->cateId != cateId || !me->env->CateGet(mutUsage, cateId).SetTo(cate))
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}

		Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
		json.ObjectBeginObject(CSTR("sp"));
		me->AppendSpeciesInfo(json, sp, mutUsage);
		json.ObjectEnd();
		json.ObjectBeginArray(CSTR("locators"));
		me->AppendLocator(json, mutUsage, group, cate);
		json.ArrayEnd();
		UIntOS i;
		UIntOS j;
		NN<UserFileInfo> userFile;
		NN<WebFileInfo> webFile;
		json.ObjectBeginArray(CSTR("userFiles"));
		i = 0;
		j = sp->files.GetCount();
		while (i < j)
		{
			userFile = sp->files.GetItemNoCheck(i);
			json.ArrayBeginObject();

			me->AppendUserFileDispInfo(json, userFile, sp, env.user);
			json.ObjectEnd();
			i++;
		}
		json.ArrayEnd();
		json.ObjectBeginArray(CSTR("webFiles"));
		i = 0;
		j = sp->wfiles.GetCount();
		while (i < j)
		{
			webFile = sp->wfiles.GetItemNoCheck(i);
			json.ArrayBeginObject();
			json.ObjectAddInt32(CSTR("id"), webFile->id);
			json.ObjectAddStrOpt(CSTR("tag"), webFile->tag);
			json.ObjectEnd();
			i++;
		}
		json.ArrayEnd();
		return me->ResponseJSON(req, resp, 0, json.Build());
	}
	else
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPick(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	OrganWebSession webSess(me->ParseRequestEnv(req, resp, env, true));

	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
	{
		resp->ResponseError(req, Net::WebStatus::SC_FORBIDDEN);
		return true;
	}
	req->ParseHTTPForm();
	Int32 groupId;
	Int32 cateId;
	Int32 pot;
	NN<Text::String> ids;
	if (!req->GetHTTPFormInt32(CSTR("id"), groupId) || !req->GetHTTPFormInt32(CSTR("cateId"), cateId) || !req->GetHTTPFormInt32(CSTR("pot"), pot) || !req->GetHTTPFormStr(CSTR("ids")).SetTo(ids) || ids->leng == 0)
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	Data::Int32FastMapNative<Bool> idMap;
	UIntOS i;
	UIntOS j;
	Text::StringBuilderUTF8 sb;
	Text::PString sarr[2];
	Int32 id;
	sb.Append(ids);
	sarr[1] = sb;
	while (true)
	{
		i = Text::StrSplitP(sarr, 2, sarr[1], ',');
		if (!sarr[0].ToInt32(id))
		{
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		}
		idMap.Put(id, true);
		if (i != 2)
			break;
	}
	if (idMap.GetCount() == 0)
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	NN<GroupInfo> group;
	Sync::RWMutexUsage mutUsage;
	NN<Data::ArrayListInt32> pickObjs;
	if (!me->env->GroupGet(mutUsage, groupId).SetTo(group) || group->cateId != cateId || !env.pickObjs.SetTo(pickObjs))
	{
		mutUsage.EndUse();
		resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		return true;
	}
	Bool succ = false;
	if ((PickObjType)pot == PickObjType::Group && group->groups.GetCount() > 0)
	{
		env.pickObjType = PickObjType::Group;
		webSess.SetPickObjType(env.pickObjType);
		pickObjs->Clear();
		i = 0;
		j = group->groups.GetCount();
		while (i < j)
		{
			id = group->groups.GetItemNoCheck(i)->id;
			if (idMap.Get(id))
			{
				pickObjs->SortedInsert(id);
			}
			i++;
		}
		succ = true;
	}
	else if ((PickObjType)pot == PickObjType::Species && group->species.GetCount() > 0)
	{
		env.pickObjType = PickObjType::Species;
		webSess.SetPickObjType(env.pickObjType);
		pickObjs->Clear();
		i = 0;
		j = group->species.GetCount();
		while (i < j)
		{
			id = group->species.GetItemNoCheck(i)->speciesId;
			if (idMap.Get(id))
			{
				pickObjs->SortedInsert(id);
			}
			i++;
		}
		succ = true;
	}
	return me->ResponseJSON(req, resp, 0, succ?CSTR("{\"status\": \"ok\"}"):CSTR("{\"status\": \"failed\", \"message\": \"No child object to pick\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPickAll(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	OrganWebSession webSess(me->ParseRequestEnv(req, resp, env, true));

	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
	{
		resp->ResponseError(req, Net::WebStatus::SC_FORBIDDEN);
		return true;
	}
	req->ParseHTTPForm();
	Int32 groupId;
	Int32 cateId;
	if (!req->GetHTTPFormInt32(CSTR("id"), groupId) || !req->GetHTTPFormInt32(CSTR("cateId"), cateId))
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	NN<GroupInfo> group;
	Sync::RWMutexUsage mutUsage;
	NN<Data::ArrayListInt32> pickObjs;
	UIntOS i;
	UIntOS j;
	if (!me->env->GroupGet(mutUsage, groupId).SetTo(group) || group->cateId != cateId || !env.pickObjs.SetTo(pickObjs))
	{
		mutUsage.EndUse();
		resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		return true;
	}
	Bool succ = false;
	if (group->groups.GetCount() > 0)
	{
		env.pickObjType = PickObjType::Group;
		webSess.SetPickObjType(env.pickObjType);
		pickObjs->Clear();
		i = 0;
		j = group->groups.GetCount();
		while (i < j)
		{
			pickObjs->SortedInsert(group->groups.GetItemNoCheck(i)->id);
			i++;
		}
		succ = true;
	}
	else if (group->species.GetCount() > 0)
	{
		env.pickObjType = PickObjType::Species;
		webSess.SetPickObjType(env.pickObjType);
		pickObjs->Clear();
		i = 0;
		j = group->species.GetCount();
		while (i < j)
		{
			pickObjs->SortedInsert(group->species.GetItemNoCheck(i)->speciesId);
			i++;
		}
		succ = true;
	}
	return me->ResponseJSON(req, resp, 0, succ?CSTR("{\"status\": \"ok\"}"):CSTR("{\"status\": \"failed\", \"message\": \"No child object to pick\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcGroupPlace(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	OrganWebSession webSess(me->ParseRequestEnv(req, resp, env, true));

	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
	{
		resp->ResponseError(req, Net::WebStatus::SC_FORBIDDEN);
		return true;
	}
	req->ParseHTTPForm();
	Int32 groupId;
	Int32 cateId;
	Int32 pot;
	NN<Text::String> ids;
	if (!req->GetHTTPFormInt32(CSTR("id"), groupId) || !req->GetHTTPFormInt32(CSTR("cateId"), cateId) || !req->GetHTTPFormInt32(CSTR("pot"), pot) || !req->GetHTTPFormStr(CSTR("ids")).SetTo(ids) || ids->leng == 0)
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	Data::Int32FastMapNative<Bool> idMap;
	UIntOS i;
	UIntOS j;
	Text::StringBuilderUTF8 sb;
	Text::PString sarr[2];
	Int32 id;
	sb.Append(ids);
	sarr[1] = sb;
	while (true)
	{
		i = Text::StrSplitP(sarr, 2, sarr[1], ',');
		if (!sarr[0].ToInt32(id))
		{
			return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		}
		idMap.Put(id, true);
		if (i != 2)
			break;
	}
	if (idMap.GetCount() == 0)
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);

	NN<GroupInfo> group;
	Sync::RWMutexUsage mutUsage;
	NN<Data::ArrayListInt32> pickObjs;
	if (!me->env->GroupGet(mutUsage, groupId).SetTo(group) || group->cateId != cateId || !env.pickObjs.SetTo(pickObjs))
	{
		mutUsage.EndUse();
		resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		return true;
	}
	Bool succ = false;
	Int32 itemId;
	if (env.pickObjType == PickObjType::Group && group->species.GetCount() == 0)
	{
		i = 0;
		j = pickObjs->GetCount();
		while (i < j)
		{
			itemId = pickObjs->GetItem(i);
			if (idMap.Get(itemId) && me->env->GroupMove(mutUsage, itemId, groupId, cateId))
			{
				pickObjs->RemoveAt(i);
				i--;
			}
			i++;
		}
		if (pickObjs->GetCount() == 0)
		{
			env.pickObjType = PickObjType::Unknown;
			webSess.SetPickObjType(env.pickObjType);
		}
		succ = true;
	}
	else if (env.pickObjType == PickObjType::Species && group->groups.GetCount() == 0)
	{
		i = 0;
		j = pickObjs->GetCount();
		while (i < j)
		{
			itemId = pickObjs->GetItem(i);
			if (idMap.Get(itemId) && me->env->SpeciesMove(mutUsage, itemId, groupId, cateId))
			{
				pickObjs->RemoveAt(i);
				i--;
			}
			i++;
		}
		if (pickObjs->GetCount() == 0)
		{
			env.pickObjType = PickObjType::Unknown;
			webSess.SetPickObjType(env.pickObjType);
		}
		succ = true;
	}
	return me->ResponseJSON(req, resp, 0, succ?CSTR("{\"status\": \"ok\"}"):CSTR("{\"status\": \"failed\", \"message\": \"Error moving objects\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcGroupPlaceAll(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	OrganWebSession webSess(me->ParseRequestEnv(req, resp, env, true));

	if (!env.user.SetTo(user) || user->userType != UserType::Admin)
	{
		resp->ResponseError(req, Net::WebStatus::SC_FORBIDDEN);
		return true;
	}
	req->ParseHTTPForm();
	Int32 groupId;
	Int32 cateId;
	if (!req->GetHTTPFormInt32(CSTR("id"), groupId) || !req->GetHTTPFormInt32(CSTR("cateId"), cateId))
	{
		return resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
	}
	NN<GroupInfo> group;
	Sync::RWMutexUsage mutUsage;
	NN<Data::ArrayListInt32> pickObjs;
	UIntOS i;
	UIntOS j;
	if (!me->env->GroupGet(mutUsage, groupId).SetTo(group) || group->cateId != cateId || !env.pickObjs.SetTo(pickObjs))
	{
		mutUsage.EndUse();
		resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		return true;
	}
	Bool succ = false;
	Int32 itemId;
	if (env.pickObjType == PickObjType::Group && group->species.GetCount() == 0)
	{
		i = 0;
		j = pickObjs->GetCount();
		while (i < j)
		{
			itemId = pickObjs->GetItem(i);
			if (me->env->GroupMove(mutUsage, itemId, groupId, cateId))
			{
				pickObjs->RemoveAt(i);
				i--;
			}
			i++;
		}
		if (pickObjs->GetCount() == 0)
		{
			env.pickObjType = PickObjType::Unknown;
			webSess.SetPickObjType(env.pickObjType);
		}
		succ = true;
	}
	else if (env.pickObjType == PickObjType::Species && group->groups.GetCount() == 0)
	{
		i = 0;
		j = pickObjs->GetCount();
		while (i < j)
		{
			itemId = pickObjs->GetItem(i);
			if (me->env->SpeciesMove(mutUsage, itemId, groupId, cateId))
			{
				pickObjs->RemoveAt(i);
				i--;
			}
			i++;
		}
		if (pickObjs->GetCount() == 0)
		{
			env.pickObjType = PickObjType::Unknown;
			webSess.SetPickObjType(env.pickObjType);
		}
		succ = true;
	}
	return me->ResponseJSON(req, resp, 0, succ?CSTR("{\"status\": \"ok\"}"):CSTR("{\"status\": \"failed\", \"message\": \"Error moving objects\"}"));
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcReload(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	NN<WebUserInfo> user;
	me->ParseRequestEnv(req, resp, env, false);

	if (me->env->HasReloadPwd() && env.user.SetTo(user) && user->userType == UserType::Admin)
	{
		NN<Text::String> pwd;
		req->ParseHTTPForm();
		if (req->GetHTTPFormStr(CSTR("pwd")).SetTo(pwd) && me->env->ReloadPwdMatches(pwd))
		{
			me->env->Reload();
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\":\"Reloaded\"}"));
		}
		else
		{
			return me->ResponseJSON(req, resp, 0, CSTR("{\"status\":\"Password Error\"}"));
		}
	}
	else
	{
		return resp->ResponseError(req, Net::WebStatus::SC_NOT_FOUND);
	}
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcPublicPOI(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	Sync::RWMutexUsage mutUsage;
	NN<GroupInfo> poiGroup;
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	Data::ArrayListNN<GroupInfo> groups;
	Data::ArrayListNN<SpeciesInfo> speciesList;
	json.ObjectBeginArray(CSTR("poi"));
	if (me->env->GroupGet(mutUsage, 21593).SetTo(poiGroup))
	{
		me->AddGroupPOI(mutUsage, json, poiGroup, 0, groups, speciesList);
	}
	json.ArrayEnd();
	json.ObjectBeginArray(CSTR("group"));
	me->AddGroups(json, groups);
	json.ArrayEnd();
	json.ObjectBeginArray(CSTR("species"));
	me->AddSpeciesList(json, speciesList, mutUsage);
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcGroupPOI(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	Sync::RWMutexUsage mutUsage;
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	Data::ArrayListNN<GroupInfo> groups;
	Data::ArrayListNN<SpeciesInfo> speciesList;
	NN<WebUserInfo> user;
	Int32 groupId;
	json.ObjectBeginArray(CSTR("poi"));
	if (req->GetQueryValueI32(CSTR("id"), groupId))
	{
		NN<GroupInfo> poiGroup;
		if (me->env->GroupGet(mutUsage, groupId).SetTo(poiGroup))
		{
			groups.Add(poiGroup);
			me->AddGroupPOI(mutUsage, json, poiGroup, env.user.SetTo(user)?user->id:0, groups, speciesList);
		}
	}
	json.ArrayEnd();
	json.ObjectBeginArray(CSTR("group"));
	me->AddGroups(json, groups);
	json.ArrayEnd();
	json.ObjectBeginArray(CSTR("species"));
	me->AddSpeciesList(json, speciesList, mutUsage);
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcSpeciesPOI(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	Sync::RWMutexUsage mutUsage;
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	Data::ArrayListNN<SpeciesInfo> speciesList;
	NN<WebUserInfo> user;
	Int32 speciesId;
	json.ObjectBeginArray(CSTR("poi"));
	if (req->GetQueryValueI32(CSTR("id"), speciesId))
	{
		NN<SpeciesInfo> poiSpecies;
		if (me->env->SpeciesGet(mutUsage, speciesId).SetTo(poiSpecies))
		{
			speciesList.Add(poiSpecies);
			me->AddSpeciesPOI(mutUsage, json, poiSpecies, env.user.SetTo(user)?user->id:0, me->env->GroupIsPublic(mutUsage, poiSpecies->groupId));
		}
	}
	json.ArrayEnd();
	json.ObjectBeginArray(CSTR("group"));
	json.ArrayEnd();
	json.ObjectBeginArray(CSTR("species"));
	me->AddSpeciesList(json, speciesList, mutUsage);
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcDayPOI(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	Int32 dayId;
	NN<WebUserInfo> user;
	if (!env.user.SetTo(user))
	{
		printf("SvcDayPOI: user == null\r\n");
	}
	else if (req->GetQueryValueI32(CSTR("id"), dayId))
	{
		Sync::RWMutexUsage mutUsage;
		Int64 startTime;
		Int64 endTime;
		IntOS startIndex;
		IntOS endIndex;
		startTime = dayId * 86400000LL;
		endTime = startTime + 86400000LL;

		json.ObjectBeginArray(CSTR("poi"));
		startIndex = user->userFileIndex.SortedIndexOf(startTime);
		if (startIndex < 0)
		{
			startIndex = ~startIndex;
		}
		else
		{
			while (startIndex > 0 && user->userFileIndex.GetItem((UIntOS)startIndex - 1) == startTime)
			{
				startIndex--;
			}
		}
		endIndex = user->userFileIndex.SortedIndexOf(endTime);
		if (endIndex < 0)
		{
			endIndex = ~endIndex;
		}
		else
		{
			while (endIndex > 0 && user->userFileIndex.GetItem((UIntOS)endIndex - 1) == endTime)
			{
				endIndex--;
			}
		}
		NN<UserFileInfo> userFile;
		NN<SpeciesInfo> sp;

		while (startIndex < endIndex)
		{
			if (user->userFileObj.GetItem((UIntOS)startIndex).SetTo(userFile) && me->env->SpeciesGet(mutUsage, userFile->speciesId).SetTo(sp))
			{
				me->AddUserfilePOI(json, sp, userFile);
			}
			startIndex++;
		}
		json.ArrayEnd();
		json.ObjectBeginArray(CSTR("datafiles"));
		me->AppendDataFiles(json, user->gpsDataFiles, startTime, endTime, true);
		json.ArrayEnd();
	}
	json.ObjectBeginArray(CSTR("group"));
	json.ArrayEnd();
	json.ObjectBeginArray(CSTR("species"));
	return me->ResponseJSON(req, resp, 0, json.Build());
}

Bool __stdcall SSWR::OrganWeb::OrganWebAPIController::SvcDatafilePOI(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebAPIController> me = NN<SSWR::OrganWeb::OrganWebAPIController>::ConvertFrom(parent);
	RequestEnv env;
	me->ParseRequestEnv(req, resp, env, false);
	Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
	Int32 fileId;
	NN<WebUserInfo> user;
	if (!env.user.SetTo(user))
	{
		printf("SvcDatafilePOI: user == null\r\n");
	}
	else if (req->GetQueryValueI32(CSTR("id"), fileId))
	{
		Sync::RWMutexUsage mutUsage;
		NN<DataFileInfo> file;
		if (me->env->DataFileGet(mutUsage, fileId).SetTo(file) && file->webuserId == user->id)
		{
			Int64 startTime;
			Int64 endTime;
			IntOS startIndex;
			IntOS endIndex;
			startTime = file->startTime.ToTicks() - 300000;
			endTime = file->endTime.ToTicks() + 300000;

			json.ObjectBeginArray(CSTR("poi"));
			startIndex = user->userFileIndex.SortedIndexOf(startTime);
			if (startIndex < 0)
			{
				startIndex = ~startIndex;
			}
			else
			{
				while (startIndex > 0 && user->userFileIndex.GetItem((UIntOS)startIndex - 1) == startTime)
				{
					startIndex--;
				}
			}
			endIndex = user->userFileIndex.SortedIndexOf(endTime);
			if (endIndex < 0)
			{
				endIndex = ~endIndex;
			}
			else
			{
				while (endIndex > 0 && user->userFileIndex.GetItem((UIntOS)endIndex - 1) == endTime)
				{
					endIndex--;
				}
			}
			NN<UserFileInfo> userFile;
			NN<SpeciesInfo> sp;

			while (startIndex < endIndex)
			{
				if (user->userFileObj.GetItem((UIntOS)startIndex).SetTo(userFile) && me->env->SpeciesGet(mutUsage, userFile->speciesId).SetTo(sp))
				{
					me->AddUserfilePOI(json, sp, userFile);
				}
				startIndex++;
			}
			json.ArrayEnd();
			json.ObjectBeginArray(CSTR("datafiles"));
			me->AppendDataFiles(json, user->gpsDataFiles, startTime, endTime, true);
			json.ArrayEnd();
		}
	}
	json.ObjectBeginArray(CSTR("group"));
	json.ArrayEnd();
	json.ObjectBeginArray(CSTR("species"));
	return me->ResponseJSON(req, resp, 0, json.Build());
}

void SSWR::OrganWeb::OrganWebAPIController::AddGroupPOI(NN<Sync::RWMutexUsage> mutUsage, NN<Text::JSONBuilder> json, NN<GroupInfo> group, Int32 userId, NN<Data::ArrayListNN<GroupInfo>> groups, NN<Data::ArrayListNN<SpeciesInfo>> speciesList)
{
	NN<SpeciesInfo> species;
	NN<GroupInfo> subgroup;
	UIntOS i = 0;
	UIntOS j = group->groups.GetCount();
	while (i < j)
	{
		subgroup = group->groups.GetItemNoCheck(i);
		groups->Add(subgroup);
		AddGroupPOI(mutUsage, json, subgroup, userId, groups, speciesList);
		i++;
	}
	i = 0;
	j = group->species.GetCount();
	while (i < j)
	{
		species = group->species.GetItemNoCheck(i);
		speciesList->Add(species);
		AddSpeciesPOI(mutUsage, json, species, userId, this->env->GroupIsPublic(mutUsage, group->id));
		i++;
	}
}

void SSWR::OrganWeb::OrganWebAPIController::AddSpeciesPOI(NN<Sync::RWMutexUsage> mutUsage, NN<Text::JSONBuilder> json, NN<SpeciesInfo> species, Int32 userId, Bool publicGroup)
{
	NN<UserFileInfo> file;
	UIntOS k;
	UIntOS l;
	NN<WebUserInfo> user;
	Bool adminUser = false;
	if (userId != 0)
	{
		if (this->env->UserGet(mutUsage, userId).SetTo(user) && user->userType == UserType::Admin)
		{
			adminUser = true;
		}
	}
	k = 0;
	l = species->files.GetCount();
	while (k < l)
	{
		file = species->files.GetItemNoCheck(k);
		if ((file->lat != 0 || file->lon != 0) && (publicGroup || adminUser || file->webuserId == userId))
		{
			this->AddUserfilePOI(json, species, file);
		}
		k++;
	}
}

void SSWR::OrganWeb::OrganWebAPIController::AddUserfilePOI(NN<Text::JSONBuilder> json, NN<SpeciesInfo> species, NN<UserFileInfo> file)
{
	json->ArrayBeginObject();
	json->ObjectAddInt32(CSTR("id"), file->id);
	json->ObjectAddStrOpt(CSTR("descript"), file->descript);
	json->ObjectAddTSStr(CSTR("captureTime"), Data::Timestamp(file->captureTimeTicks, 32));
	json->ObjectAddTSStr(CSTR("fileTime"), Data::Timestamp(file->fileTimeTicks, 32));
	json->ObjectAddFloat64(CSTR("lat"), file->lat);
	json->ObjectAddFloat64(CSTR("lon"), file->lon);
	json->ObjectAddStr(CSTR("oriFileName"), file->oriFileName);
	json->ObjectAddInt32(CSTR("imgSize"), (Int32)GetPreviewSize());
	json->ObjectAddStr(CSTR("sciName"), species->sciName);
	json->ObjectAddInt32(CSTR("speciesId"), species->speciesId);
	json->ObjectAddInt32(CSTR("groupId"), species->groupId);
	json->ObjectAddInt32(CSTR("cateId"), species->cateId);
	json->ObjectAddStrOpt(CSTR("poiImg"), species->poiImg);
	json->ObjectAddStrOpt(CSTR("camera"), file->camera);
	json->ObjectAddInt32(CSTR("locType"), (Int32)file->locType);
	json->ObjectEnd();
}

void SSWR::OrganWeb::OrganWebAPIController::AddGroups(NN<Text::JSONBuilder> json, NN<Data::ArrayListNN<GroupInfo>> groups)
{
	NN<GroupInfo> group;
	Data::ArrayIterator<NN<GroupInfo>> it = groups->Iterator();
	while (it.HasNext())
	{
		group = it.Next();
		json->ArrayBeginObject();
		this->AppendGroupInfo(json, group);
		json->ObjectEnd();
	}
}

void SSWR::OrganWeb::OrganWebAPIController::AppendGroupDispInfo(NN<Text::JSONBuilder> json, NN<GroupInfo> group)
{
	NN<Text::String> s;
	NN<SpeciesInfo> photoSpObj;
	json->ObjectAddInt32(CSTR("id"), group->id);
	json->ObjectAddInt32(CSTR("cateId"), group->cateId);
	json->ObjectAddStr(CSTR("engName"), group->engName);
	json->ObjectAddStr(CSTR("chiName"), group->chiName);
	json->ObjectAddInt32(CSTR("groupType"), group->groupType);
	json->ObjectAddUInt64(CSTR("myPhotoCount"), group->myPhotoCount);
	json->ObjectAddUInt64(CSTR("photoCount"), group->photoCount);
	json->ObjectAddUInt64(CSTR("totalCount"), group->totalCount);
	if (group->photoSpObj.SetTo(photoSpObj) && (!photoSpObj->photo.IsNull() || photoSpObj->photoId != 0 || photoSpObj->photoWId != 0))
	{
		json->ObjectAddInt32(CSTR("photoSpId"), photoSpObj->speciesId);
		if (photoSpObj->photoId != 0)
		{
			json->ObjectAddInt32(CSTR("photoId"), photoSpObj->photoId);	
		}
		else if (photoSpObj->photoWId != 0)
		{
			json->ObjectAddInt32(CSTR("photoWId"), photoSpObj->photoWId);
		}
		else if (photoSpObj->photo.SetTo(s) && s->leng > 0)
		{
			json->ObjectAddStr(CSTR("photo"), s);
		}
	}
	UIntOS i;
	if (group->descript->leng > group->engName->leng)
	{
		Text::StringBuilderUTF8 sb;
		sb.Append(group->descript);
		Text::PString sarr[2];
		sarr[1] = sb;
		UIntOS len = group->engName->leng;
		while (true)
		{
			i = Text::StrSplitLineP(sarr, 2, sarr[1]);
			if (sarr[0].StartsWith(group->engName) && sarr[0].v[len] == ' ' && (sarr[0].v[len + 1] == '(' || Text::CharUtil::IsUpperCase(sarr[0].v[len + 1]) || sarr[0].Substring(len + 1).StartsWith(CSTR("de ")) || sarr[0].Substring(len + 1).StartsWith(CSTR("d'"))))
			{
				json->ObjectAddStr(CSTR("fullName"), sarr[0].ToCString());
				break;
			}
			if (i != 2)
				break;
		}
	}
}

void SSWR::OrganWeb::OrganWebAPIController::AppendGroupInfo(NN<Text::JSONBuilder> json, NN<GroupInfo> group)
{
	AppendGroupDispInfo(json, group);
	json->ObjectAddInt32(CSTR("flags"), group->flags);
	json->ObjectAddStr(CSTR("descript"), group->descript);
	json->ObjectAddInt32(CSTR("parentId"), group->parentId);
}

void SSWR::OrganWeb::OrganWebAPIController::AddSpeciesList(NN<Text::JSONBuilder> json, NN<Data::ArrayListNN<SpeciesInfo>> speciesList, NN<Sync::RWMutexUsage> mutUsage)
{
	NN<SpeciesInfo> species;
	Data::ArrayIterator<NN<SpeciesInfo>> it = speciesList->Iterator();
	while (it.HasNext())
	{
		species = it.Next();
		json->ArrayBeginObject();
		AppendSpeciesInfo(json, species, mutUsage);
		json->ObjectEnd();
	}
}

void SSWR::OrganWeb::OrganWebAPIController::AppendUser(NN<Text::JSONBuilder> json, NN<WebUserInfo> user)
{
	json->ObjectAddInt32(CSTR("id"), user->id);
	json->ObjectAddInt32(CSTR("userType"), (Int32)user->userType);
	json->ObjectAddStr(CSTR("userName"), user->userName);
	json->ObjectAddStr(CSTR("watermark"), user->watermark);
}

void SSWR::OrganWeb::OrganWebAPIController::AppendSpeciesDispInfo(NN<Text::JSONBuilder> json, NN<SpeciesInfo> species, NN<Sync::RWMutexUsage> mutUsage, Optional<BookInfo> selectedBook)
{
	NN<Text::String> s;
	json->ObjectAddInt32(CSTR("id"), species->speciesId);
	json->ObjectAddInt32(CSTR("cateId"), species->cateId);
	json->ObjectAddInt32(CSTR("groupId"), species->groupId);
	json->ObjectAddStr(CSTR("sciName"), species->sciName);
	json->ObjectAddStr(CSTR("chiName"), species->chiName);
	json->ObjectAddStr(CSTR("engName"), species->engName);
	if (species->files.GetCount() > 0)
	{
		if ((species->flags & SSWR::OrganWeb::SF_HAS_MYPHOTO) == 0)
		{
			this->env->SpeciesSetFlags(mutUsage, species->speciesId, (SSWR::OrganWeb::SpeciesFlags)(species->flags | SSWR::OrganWeb::SF_HAS_MYPHOTO));
			this->env->GroupAddCounts(mutUsage, species->groupId, 0, (species->flags & SSWR::OrganWeb::SF_HAS_WEBPHOTO)?0:1, 1);
		}
	}
	else
	{
		if (species->flags & SSWR::OrganWeb::SF_HAS_MYPHOTO)
		{
			this->env->SpeciesSetFlags(mutUsage, species->speciesId, (SSWR::OrganWeb::SpeciesFlags)(species->flags & ~SSWR::OrganWeb::SF_HAS_MYPHOTO));
			this->env->GroupAddCounts(mutUsage, species->groupId, 0, (species->flags & SSWR::OrganWeb::SF_HAS_WEBPHOTO)?0:(UIntOS)-1, (UIntOS)-1);
		}
	}
	if (species->photoId != 0)
	{
		json->ObjectAddInt32(CSTR("photoId"), species->photoId);
	}
	else if (species->photoWId != 0)
	{
		json->ObjectAddInt32(CSTR("photoWId"), species->photoWId);
	}
	else if (species->photo.SetTo(s) && s->leng > 0)
	{
		json->ObjectAddStr(CSTR("photo"), s);
	}
	UIntOS i;
	if (species->descript->leng > species->sciName->leng)
	{
		Text::StringBuilderUTF8 sb;
		sb.Append(species->descript);
		Text::PString sarr[2];
		sarr[1] = sb;
		UIntOS len = species->sciName->leng;
		while (true)
		{
			i = Text::StrSplitLineP(sarr, 2, sarr[1]);
			if (sarr[0].StartsWith(species->sciName) && sarr[0].v[len] == ' ' && (sarr[0].v[len + 1] == '(' || Text::CharUtil::IsUpperCase(sarr[0].v[len + 1]) || sarr[0].Substring(len + 1).StartsWith(CSTR("de ")) || sarr[0].Substring(len + 1).StartsWith(CSTR("d'"))))
			{
				json->ObjectAddStr(CSTR("fullName"), sarr[0].ToCString());
				break;
			}
			if (i != 2)
				break;
		}
	}
	NN<BookInfo> book;
	if (selectedBook.SetTo(book))
	{
		Bool found = false;
		i = species->books.GetCount();
		while (i-- > 0)
		{
			if (species->books.GetItemNoCheck(i)->bookId == book->id)
			{
				found = true;
				break;
			}
		}
		if (found)
		{
			json->ObjectAddBool(CSTR("inBook"), true);
		}
	}
}

void SSWR::OrganWeb::OrganWebAPIController::AppendArraySpeciesDispInfo(NN<Text::JSONBuilder> json, NN<SpeciesInfo> species, NN<Sync::RWMutexUsage> mutUsage, Optional<BookInfo> selectedBook)
{
	NN<TagStatus> tagStatus;
	Data::ArrayListNN<TagStatus> tags;
	NN<UserFileInfo> userFile;
	NN<WebFileInfo> webFile;
	NN<BookInfo> book;
	Bool found;
	UIntOS i;
	UIntOS m;
	UIntOS k = 0;
	UIntOS l = species->files.GetCount();
	while (k < l)
	{
		userFile = species->files.GetItemNoCheck(k);
		found = false;
		m = tags.GetCount();
		while (m-- > 0)
		{
			tagStatus = tags.GetItemNoCheck(m);
			if (Data::DataComparer::Equals(tagStatus->tag, userFile->tag))
			{
				found = true;
				if (userFile->tagDefault || species->photoId == userFile->id)
				{
					tagStatus->defId = userFile->id;
					tagStatus->webFile = false;
				}
				break;
			}
		}
		if (!found)
		{
			tagStatus = MemAllocNN(TagStatus);
			tagStatus->tag = userFile->tag;
			tagStatus->defId = userFile->id;
			tagStatus->webFile = false;
			tags.Add(tagStatus);
		}
		k++;
	}

	k = 0;
	l = species->wfiles.GetCount();
	while (k < l)
	{
		webFile = species->wfiles.GetItemNoCheck(k);
		found = false;
		m = tags.GetCount();
		while (m-- > 0)
		{
			tagStatus = tags.GetItemNoCheck(m);
			if (Data::DataComparer::Equals(tagStatus->tag, webFile->tag))
			{
				found = true;
				if (webFile->tagDefault || species->photoWId == webFile->id)
				{
					tagStatus->defId = webFile->id;
					tagStatus->webFile = true;
				}
				break;
			}
		}
		if (!found)
		{
			tagStatus = MemAllocNN(TagStatus);
			tagStatus->tag = webFile->tag;
			tagStatus->defId = webFile->id;
			tagStatus->webFile = true;
			tags.Add(tagStatus);
		}
		k++;
	}
	
	if (species->files.GetCount() > 0)
	{
		if ((species->flags & SSWR::OrganWeb::SF_HAS_MYPHOTO) == 0)
		{
			this->env->SpeciesSetFlags(mutUsage, species->speciesId, (SSWR::OrganWeb::SpeciesFlags)(species->flags | SSWR::OrganWeb::SF_HAS_MYPHOTO));
			this->env->GroupAddCounts(mutUsage, species->groupId, 0, (species->flags & SSWR::OrganWeb::SF_HAS_WEBPHOTO)?0:1, 1);
		}
	}
	else
	{
		if (species->flags & SSWR::OrganWeb::SF_HAS_MYPHOTO)
		{
			this->env->SpeciesSetFlags(mutUsage, species->speciesId, (SSWR::OrganWeb::SpeciesFlags)(species->flags & ~SSWR::OrganWeb::SF_HAS_MYPHOTO));
			this->env->GroupAddCounts(mutUsage, species->groupId, 0, (species->flags & SSWR::OrganWeb::SF_HAS_WEBPHOTO)?0:(UIntOS)-1, (UIntOS)-1);
		}
	}

	k = 0;
	l = tags.GetCount();
	if (l == 0)
	{
		json->ArrayBeginObject();
		json->ObjectAddInt32(CSTR("id"), species->speciesId);
		json->ObjectAddInt32(CSTR("cateId"), species->cateId);
		json->ObjectAddInt32(CSTR("groupId"), species->groupId);
		json->ObjectAddStr(CSTR("sciName"), species->sciName);
		json->ObjectAddStr(CSTR("engName"), species->engName);
		json->ObjectAddStr(CSTR("chiName"), species->chiName);
		if (species->photoId != 0)
		{
			json->ObjectAddInt32(CSTR("photoId"), species->photoId);
		}
		else if (species->photoWId != 0)
		{
			json->ObjectAddInt32(CSTR("photoWId"), species->photoWId);
		}
		else
		{
			json->ObjectAddStrOpt(CSTR("photo"), species->photo);
		}
		if (species->descript->leng > species->sciName->leng)
		{
			Text::StringBuilderUTF8 sb;
			sb.Append(species->descript);
			Text::PString sarr[2];
			sarr[1] = sb;
			UIntOS len = species->sciName->leng;
			while (true)
			{
				i = Text::StrSplitLineP(sarr, 2, sarr[1]);
				if (sarr[0].StartsWith(species->sciName) && sarr[0].v[len] == ' ' && (sarr[0].v[len + 1] == '(' || Text::CharUtil::IsUpperCase(sarr[0].v[len + 1])))
				{
					json->ObjectAddStr(CSTR("fullName"), sarr[0].ToCString());
					break;
				}
				if (i != 2)
					break;
			}
		}
		if (selectedBook.SetTo(book))
		{
			Bool found = false;
			i = species->books.GetCount();
			while (i-- > 0)
			{
				if (species->books.GetItemNoCheck(i)->bookId == book->id)
				{
					found = true;
					break;
				}
			}
			if (found)
			{
				json->ObjectAddBool(CSTR("inBook"), true);
			}
		}
		json->ObjectEnd();
	}
	else
	{
		while (k < l)
		{
			tagStatus = tags.GetItemNoCheck(k);
			json->ArrayBeginObject();
			json->ObjectAddInt32(CSTR("id"), species->speciesId);
			json->ObjectAddInt32(CSTR("cateId"), species->cateId);
			json->ObjectAddInt32(CSTR("groupId"), species->groupId);
			json->ObjectAddStr(CSTR("sciName"), species->sciName);
			json->ObjectAddStr(CSTR("engName"), species->engName);
			json->ObjectAddStr(CSTR("chiName"), species->chiName);
			json->ObjectAddStrOpt(CSTR("tag"), tagStatus->tag);
			if (tagStatus->webFile)
			{
				json->ObjectAddInt32(CSTR("photoWId"), tagStatus->defId);
			}
			else
			{
				json->ObjectAddInt32(CSTR("photoId"), tagStatus->defId);
			}
			if (species->descript->leng > species->sciName->leng)
			{
				Text::StringBuilderUTF8 sb;
				sb.Append(species->descript);
				Text::PString sarr[2];
				sarr[1] = sb;
				UIntOS len = species->sciName->leng;
				while (true)
				{
					i = Text::StrSplitLineP(sarr, 2, sarr[1]);
					if (sarr[0].StartsWith(species->sciName) && sarr[0].v[len] == ' ' && (sarr[0].v[len + 1] == '(' || Text::CharUtil::IsUpperCase(sarr[0].v[len + 1])))
					{
						json->ObjectAddStr(CSTR("fullName"), sarr[0].ToCString());
						break;
					}
					if (i != 2)
						break;
				}
			}
			if (selectedBook.SetTo(book))
			{
				Bool found = false;
				i = species->books.GetCount();
				while (i-- > 0)
				{
					if (species->books.GetItemNoCheck(i)->bookId == book->id)
					{
						found = true;
						break;
					}
				}
				if (found)
				{
					json->ObjectAddBool(CSTR("inBook"), true);
				}
			}
			json->ObjectEnd();
			MemFreeNN(tagStatus);
			k++;
		}
	}
}

void SSWR::OrganWeb::OrganWebAPIController::AppendSpeciesInfo(NN<Text::JSONBuilder> json, NN<SpeciesInfo> species, NN<Sync::RWMutexUsage> mutUsage)
{
	UIntOS i;
	UIntOS j;
	this->AppendSpeciesDispInfo(json, species, mutUsage, nullptr);
	json->ObjectAddStr(CSTR("descript"), species->descript);
	json->ObjectAddStrOpt(CSTR("poiImg"), species->poiImg);
	json->ObjectAddInt32(CSTR("flags"), species->flags);
	json->ObjectAddStr(CSTR("idKey"), species->idKey);
	json->ObjectBeginArray(CSTR("books"));
	i = 0;
	j = species->books.GetCount();
	while (i < j)
	{
		NN<BookSpInfo> bookSp = species->books.GetItemNoCheck(i);
		NN<BookInfo> book;
		json->ArrayBeginObject();
		json->ObjectAddStr(CSTR("dispName"), bookSp->dispName);
		if (this->env->BookGet(mutUsage, bookSp->bookId).SetTo(book))
		{
			json->ObjectAddInt32(CSTR("id"), book->id);
			json->ObjectAddStr(CSTR("bookTitle"), book->title);
			json->ObjectAddStr(CSTR("bookAuthor"), book->author);
			json->ObjectAddTSStr(CSTR("publishDate"), Data::Timestamp(book->publishDate, 32));
		}
		json->ObjectEnd();
		i++;
	}
	json->ArrayEnd();
}

void SSWR::OrganWeb::OrganWebAPIController::AppendDataFiles(NN<Text::JSONBuilder> json, NN<Data::FastMapNN<Data::Timestamp, DataFileInfo>> dataFiles, Int64 startTime, Int64 endTime, Bool includeCont)
{
	IntOS startIndex;
	IntOS endIndex;
	Text::StringBuilderUTF8 sb;
	startIndex = dataFiles->GetIndex(Data::Timestamp(startTime, 0));
	if (startIndex < 0)
		startIndex = ~startIndex;
	if (startIndex > 0 && dataFiles->GetItemNoCheck((UIntOS)startIndex - 1)->endTime.ToTicks() > startTime)
		startIndex--;
	endIndex = dataFiles->GetIndex(Data::Timestamp(endTime, 0));
	if (endIndex < 0)
		endIndex = ~endIndex;
	while (startIndex < endIndex)
	{
		NN<DataFileInfo> dataFile;
		if (dataFiles->GetItem((UIntOS)startIndex).SetTo(dataFile))
		{
			json->ArrayBeginObject();
			json->ObjectAddInt32(CSTR("id"), dataFile->id);
			json->ObjectAddInt32(CSTR("fileType"), (Int32)dataFile->fileType);
			json->ObjectAddInt64(CSTR("startTime"), dataFile->startTime.ToTicks());
			json->ObjectAddInt64(CSTR("endTime"), dataFile->endTime.ToTicks());
			json->ObjectAddStr(CSTR("oriFileName"), dataFile->oriFileName);
			json->ObjectAddInt32(CSTR("webuserId"), dataFile->webuserId);
			if (includeCont)
			{
				NN<Map::GPSTrack> trk;
				if (dataFile->fileType == DataFileType::GPSTrack && Optional<Map::GPSTrack>::ConvertFrom(this->env->DataFileParse(dataFile)).SetTo(trk))
				{
					json->ObjectBeginArray(CSTR("track"));
					Text::JSONUtil::ArrayGPSTrack(json, trk);
					json->ArrayEnd();
					trk.Delete();
				}
			}
			json->ObjectEnd();
		}
		startIndex++;
	}
}

void SSWR::OrganWeb::OrganWebAPIController::AppendLocator(NN<Text::JSONBuilder> json, NN<Sync::RWMutexUsage> mutUsage, NN<GroupInfo> group, NN<CategoryInfo> cate)
{
	NN<GroupTypeInfo> grpType;
	while (true)
	{
		json->ArrayBeginObject();
		json->ObjectAddInt32(CSTR("id"), group->id);
		json->ObjectAddInt32(CSTR("cateId"), group->cateId);
		json->ObjectAddInt32(CSTR("groupType"), group->groupType);
		json->ObjectAddStr(CSTR("engName"), group->engName);
		json->ObjectAddStr(CSTR("chiName"), group->chiName);
		if (cate->groupTypes.Get(group->groupType).SetTo(grpType))
		{
			json->ObjectAddStr(CSTR("grpTypeChi"), grpType->chiName);
			json->ObjectAddStr(CSTR("grpTypeEng"), grpType->engName);
		}
		json->ObjectEnd();
		if (!this->env->GroupGet(mutUsage, group->parentId).SetTo(group))
			return;
	}
}

void SSWR::OrganWeb::OrganWebAPIController::AppendUserFileDispInfo(NN<Text::JSONBuilder> json, NN<UserFileInfo> userFile, NN<SpeciesInfo> sp, Optional<WebUserInfo> user)
{
	NN<WebUserInfo> nnuser;
	json->ObjectAddInt32(CSTR("id"), userFile->id);
	json->ObjectAddInt32(CSTR("speciesId"), userFile->speciesId);
	json->ObjectAddInt32(CSTR("cateId"), sp->cateId);
	json->ObjectAddInt32(CSTR("rotType"), userFile->rotType);
	json->ObjectAddInt64(CSTR("fileTimeTicks"), userFile->fileTimeTicks);
	if (user.SetTo(nnuser) && (userFile->webuserId == nnuser->id || nnuser->userType == UserType::Admin))
	{
		json->ObjectAddStrOpt(CSTR("location"), userFile->location);
	}
	json->ObjectAddStrOpt(CSTR("descript"), userFile->descript);
	if (user.SetTo(nnuser) && (userFile->webuserId == nnuser->id || nnuser->userType == UserType::Admin))
	{
		json->ObjectAddStrOpt(CSTR("oriFileName"), userFile->oriFileName);
	}
	json->ObjectAddFloat64(CSTR("lat"), userFile->lat);
	json->ObjectAddFloat64(CSTR("lon"), userFile->lon);
	if (userFile->tag.NotNull())
	{
		json->ObjectAddStrOpt(CSTR("tag"), userFile->tag);
	}
}

Bool SSWR::OrganWeb::OrganWebAPIController::ResponseJSON(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, IntOS cacheAge, Text::CStringNN json)
{
	resp->EnableWriteBuffer();
	resp->AddDefHeaders(req);
	resp->AddCacheControl(cacheAge);
	resp->AddContentType(CSTR("application/json;charset=UTF-8"));
	return Net::WebServer::HTTPServerUtil::SendContent(req, resp, CSTR("application/json"), json);
}

SSWR::OrganWeb::OrganWebAPIController::OrganWebAPIController(NN<Net::WebServer::MemoryWebSessionManager> sessMgr, NN<OrganWebEnv> env, UInt32 scnSize) : OrganWebController(sessMgr, env, scnSize)
{
	this->AddService(CSTR("/api/lang"), Net::WebUtil::RequestMethod::HTTP_GET, SvcLang);
	this->AddService(CSTR("/api/logininfo"), Net::WebUtil::RequestMethod::HTTP_GET, SvcLoginInfo);
	this->AddService(CSTR("/api/login"), Net::WebUtil::RequestMethod::HTTP_POST, SvcLogin);
	this->AddService(CSTR("/api/logout"), Net::WebUtil::RequestMethod::HTTP_GET, SvcLogout);
	this->AddService(CSTR("/api/catelist"), Net::WebUtil::RequestMethod::HTTP_GET, SvcCateList);
	this->AddService(CSTR("/api/cate"), Net::WebUtil::RequestMethod::HTTP_GET, SvcCate);
	this->AddService(CSTR("/api/yearlist"), Net::WebUtil::RequestMethod::HTTP_GET, SvcYearList);
	this->AddService(CSTR("/api/daylist"), Net::WebUtil::RequestMethod::HTTP_POST, SvcDayList);
	this->AddService(CSTR("/api/daydetail"), Net::WebUtil::RequestMethod::HTTP_POST, SvcDayDetail);
	this->AddService(CSTR("/api/deletedphotos"), Net::WebUtil::RequestMethod::HTTP_GET, SvcDeletedPhotos);
	this->AddService(CSTR("/api/photodelete"), Net::WebUtil::RequestMethod::HTTP_POST, SvcPhotoDelete);
	this->AddService(CSTR("/api/photorestore"), Net::WebUtil::RequestMethod::HTTP_POST, SvcPhotoRestore);
	this->AddService(CSTR("/api/booklist"), Net::WebUtil::RequestMethod::HTTP_GET, SvcBookList);
	this->AddService(CSTR("/api/bookselect"), Net::WebUtil::RequestMethod::HTTP_POST, SvcBookSelect);
	this->AddService(CSTR("/api/bookunselect"), Net::WebUtil::RequestMethod::HTTP_GET, SvcBookUnselect);
	this->AddService(CSTR("/api/bookadd"), Net::WebUtil::RequestMethod::HTTP_POST, SvcBookAdd);
	this->AddService(CSTR("/api/bookdetail"), Net::WebUtil::RequestMethod::HTTP_GET, SvcBookDetail);
	this->AddService(CSTR("/api/bookphoto"), Net::WebUtil::RequestMethod::HTTP_POST, SvcBookPhoto);
	this->AddService(CSTR("/api/bookpdf"), Net::WebUtil::RequestMethod::HTTP_GET, SvcBookPDF);
	this->AddService(CSTR("/api/species"), Net::WebUtil::RequestMethod::HTTP_GET, SvcSpecies);
	this->AddService(CSTR("/api/photodetail"), Net::WebUtil::RequestMethod::HTTP_POST, SvcPhotoDetail);
	this->AddService(CSTR("/api/photoupload"), Net::WebUtil::RequestMethod::HTTP_POST, SvcPhotoUpload);
	this->AddService(CSTR("/api/photoname"), Net::WebUtil::RequestMethod::HTTP_POST, SvcPhotoName);
	this->AddService(CSTR("/api/photopos"), Net::WebUtil::RequestMethod::HTTP_POST, SvcPhotoPos);
	this->AddService(CSTR("/api/photosetdesc"), Net::WebUtil::RequestMethod::HTTP_POST, SvcPhotoSetDesc);
	this->AddService(CSTR("/api/photosettag"), Net::WebUtil::RequestMethod::HTTP_POST, SvcPhotoSetTag);
	this->AddService(CSTR("/api/photorotate"), Net::WebUtil::RequestMethod::HTTP_POST, SvcPhotoRotate);
	this->AddService(CSTR("/api/photosetspphoto"), Net::WebUtil::RequestMethod::HTTP_POST, SvcPhotoSetSpPhoto);
	this->AddService(CSTR("/api/unfinpeak"), Net::WebUtil::RequestMethod::HTTP_GET, SvcUnfinPeak);
	this->AddService(CSTR("/api/updatepeak"), Net::WebUtil::RequestMethod::HTTP_POST, SvcUpdatePeak);
	this->AddService(CSTR("/api/grouptypes"), Net::WebUtil::RequestMethod::HTTP_GET, SvcGroupTypes);
	this->AddService(CSTR("/api/groupadd"), Net::WebUtil::RequestMethod::HTTP_POST, SvcGroupAdd);
	this->AddService(CSTR("/api/groupmodify"), Net::WebUtil::RequestMethod::HTTP_POST, SvcGroupModify);
	this->AddService(CSTR("/api/groupdelete"), Net::WebUtil::RequestMethod::HTTP_POST, SvcGroupDelete);
	this->AddService(CSTR("/api/groupdetail"), Net::WebUtil::RequestMethod::HTTP_GET, SvcGroupDetail);
	this->AddService(CSTR("/api/groupspecies"), Net::WebUtil::RequestMethod::HTTP_GET, SvcGroupSpecies);
	this->AddService(CSTR("/api/groupsearch"), Net::WebUtil::RequestMethod::HTTP_POST, SvcGroupSearch);
	this->AddService(CSTR("/api/speciesadd"), Net::WebUtil::RequestMethod::HTTP_POST, SvcSpeciesAdd);
	this->AddService(CSTR("/api/speciesmodify"), Net::WebUtil::RequestMethod::HTTP_POST, SvcSpeciesModify);
	this->AddService(CSTR("/api/speciesdelete"), Net::WebUtil::RequestMethod::HTTP_POST, SvcSpeciesDelete);
	this->AddService(CSTR("/api/speciesbook"), Net::WebUtil::RequestMethod::HTTP_POST, SvcSpeciesBook);
	this->AddService(CSTR("/api/speciesdetail"), Net::WebUtil::RequestMethod::HTTP_POST, SvcSpeciesDetail);
	this->AddService(CSTR("/api/speciesaction"), Net::WebUtil::RequestMethod::HTTP_POST, SvcSpeciesAction);
	this->AddService(CSTR("/api/pick"), Net::WebUtil::RequestMethod::HTTP_POST, SvcPick);
	this->AddService(CSTR("/api/pickall"), Net::WebUtil::RequestMethod::HTTP_POST, SvcPickAll);
	this->AddService(CSTR("/api/groupplace"), Net::WebUtil::RequestMethod::HTTP_POST, SvcGroupPlace);
	this->AddService(CSTR("/api/groupplaceall"), Net::WebUtil::RequestMethod::HTTP_POST, SvcGroupPlaceAll);
	this->AddService(CSTR("/api/reload"), Net::WebUtil::RequestMethod::HTTP_POST, SvcReload);
	this->AddService(CSTR("/api/publicpoi"), Net::WebUtil::RequestMethod::HTTP_GET, SvcPublicPOI);
	this->AddService(CSTR("/api/grouppoi"), Net::WebUtil::RequestMethod::HTTP_GET, SvcGroupPOI);
	this->AddService(CSTR("/api/speciespoi"), Net::WebUtil::RequestMethod::HTTP_GET, SvcSpeciesPOI);
	this->AddService(CSTR("/api/daypoi"), Net::WebUtil::RequestMethod::HTTP_GET, SvcDayPOI);
	this->AddService(CSTR("/api/datafilepoi"), Net::WebUtil::RequestMethod::HTTP_GET, SvcDatafilePOI);
}

SSWR::OrganWeb::OrganWebAPIController::~OrganWebAPIController()
{
}

