#include "Stdafx.h"
#include "Data/ArrayListICaseStringNN.h"
#include "Data/ByteBuffer.h"
#include "Data/StringMapNN.hpp"
#include "Data/Sort/ArtificialQuickSort.h"
#include "Exporter/GUIJPGExporter.h"
#include "IO/Path.h"
#include "IO/StmData/FileData.h"
#include "Media/AudioSource.h"
#include "Media/ICCProfile.h"
#include "Media/ImageList.h"
#include "Media/ImageUtil.h"
#include "Media/MediaFile.h"
#include "Media/PhotoInfo.h"
#include "Net/MIME.h"
#include "SSWR/OrganWeb/OrganWebEnv.h"
#include "SSWR/OrganWeb/OrganWebMainController.h"
#include "SSWR/OrganWeb/OrganWebSession.h"
#include "Text/JSText.h"
#include "Text/UTF8Reader.h"
#include "Text/UTF8Writer.h"
#include "Text/XML.h"

#include <stdio.h>

Bool __stdcall SSWR::OrganWeb::OrganWebMainController::SvcSpecies(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq, NN<Net::WebServer::WebController> parent)
{
	NN<SSWR::OrganWeb::OrganWebMainController> me = NN<SSWR::OrganWeb::OrganWebMainController>::ConvertFrom(parent);
	RequestEnv env;
	OrganWebSession webSess(me->ParseRequestEnv(req, resp, env, true));
	NN<Data::ArrayListInt32> pickObjs;

	Int32 id;
	Int32 cateId;
	if (req->GetQueryValueI32(CSTR("id"), id) &&
		req->GetQueryValueI32(CSTR("cateId"), cateId))
	{
		NN<Text::String> s;
		UIntOS i;
		UIntOS j;
		UTF8Char sbuff[512];
		UTF8Char sbuff2[512];
		UnsafeArray<UTF8Char> sptr;
		UnsafeArray<UTF8Char> sptr2;
		NN<IO::Path::FindFileSession> sess;
		IO::Path::PathType pt;
		Text::StringBuilderUTF8 sb;
		NN<SpeciesInfo> species;
		NN<GroupInfo> group;
		NN<CategoryInfo> cate;
		NN<BookSpInfo> bookSp;
		NN<BookInfo> book;
		NN<UserFileInfo> userFile;
		NN<WebFileInfo> wfile;
		NN<WebUserInfo> user;
		Optional<IO::ConfigFile> lang = me->env->LangGet(req);
		Data::DateTime dt;

		Sync::RWMutexUsage mutUsage;
		if (!me->env->SpeciesGet(mutUsage, id).SetTo(species))
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}

		Bool notAdmin = (!env.user.SetTo(user) || user->userType != UserType::Admin);
		if (!me->env->GroupGet(mutUsage, species->groupId).SetTo(group) || group->cateId != cateId || (me->env->GroupIsAdmin(group) && notAdmin))
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}
		if (!me->env->CateGet(mutUsage, group->cateId).SetTo(cate) || ((cate->flags & 1) && notAdmin))
		{
			mutUsage.EndUse();
			resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
			return true;
		}

		if (req->GetReqMethod() == Net::WebUtil::RequestMethod::HTTP_POST && env.user.SetTo(user) && user->userType == UserType::Admin)
		{
			req->ParseHTTPForm();
			NN<Text::String> action;
			NN<Text::String> s;
			Int32 userfileId;
			if (req->GetHTTPFormStr(CSTR("action")).SetTo(action))
			{
				if (action->Equals(UTF8STRC("pickall")) && env.pickObjs.SetTo(pickObjs))
				{
					env.pickObjType = PickObjType::UserFile;
					webSess.SetPickObjType(env.pickObjType);
					pickObjs->Clear();
					i = 0;
					j = species->files.GetCount();
					while (i < j)
					{
						pickObjs->SortedInsert(species->files.GetItemNoCheck(i)->id);
						i++;
					}
				}
				else if (action->Equals(UTF8STRC("picksel")) && env.pickObjs.SetTo(pickObjs))
				{
					env.pickObjType = PickObjType::UserFile;
					webSess.SetPickObjType(env.pickObjType);
					pickObjs->Clear();
					i = 0;
					j = species->files.GetCount();
					while (i < j)
					{
						userfileId = species->files.GetItemNoCheck(i)->id;
						sb.ClearStr();
						sb.AppendC(UTF8STRC("userfile"));
						sb.AppendI32(userfileId);
						if (req->GetHTTPFormStr(sb.ToCString()).SetTo(s) && s->v[0] == '1')
						{
							pickObjs->SortedInsert(userfileId);
						}
						i++;
					}
				}
				else if (action->Equals(UTF8STRC("place")) && env.pickObjs.SetTo(pickObjs))
				{
					if (env.pickObjType == PickObjType::UserFile)
					{
						i = 0;
						j = pickObjs->GetCount();
						while (i < j)
						{
							userfileId = pickObjs->GetItem(i);
							sb.ClearStr();
							sb.AppendC(UTF8STRC("userfile"));
							sb.AppendI32(userfileId);
							if (req->GetHTTPFormStr(sb.ToCString()).SetTo(s) && s->v[0] == '1')
							{
								if (me->env->UserfileMove(mutUsage, userfileId, id, cateId))
								{
									pickObjs->RemoveAt(i);
									i--;
								}
							}
							i++;
						}
						if (pickObjs->GetCount() == 0)
						{
							env.pickObjType = PickObjType::Unknown;
							webSess.SetPickObjType(env.pickObjType);
						}
					}
				}
				else if (action->Equals(UTF8STRC("placeall")) && env.pickObjs.SetTo(pickObjs))
				{
					if (env.pickObjType == PickObjType::UserFile)
					{
						i = 0;
						j = pickObjs->GetCount();
						while (i < j)
						{
							userfileId = pickObjs->GetItem(i);
							if (me->env->UserfileMove(mutUsage, userfileId, id, cateId))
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
					}
				}
				else if (action->Equals(UTF8STRC("placemerge")) && env.pickObjs.SetTo(pickObjs))
				{
					if (env.pickObjType == PickObjType::Species)
					{
						i = 0;
						j = pickObjs->GetCount();
						while (i < j)
						{
							Int32 speciesId = pickObjs->GetItem(i);
							sb.ClearStr();
							sb.AppendC(UTF8STRC("species"));
							sb.AppendI32(speciesId);
							if (req->GetHTTPFormStr(sb.ToCString()).SetTo(s) && s->v[0] == '1')
							{
								if (me->env->SpeciesMerge(mutUsage, speciesId, id, cateId))
								{
									pickObjs->RemoveAt(i);
									i--;
								}
							}
							i++;
						}
						if (pickObjs->GetCount() == 0)
						{
							env.pickObjType = PickObjType::Unknown;
							webSess.SetPickObjType(env.pickObjType);
						}
					}
				}
				else if (action->Equals(UTF8STRC("setphoto")))
				{
					me->env->GroupSetPhotoSpecies(mutUsage, species->groupId, species->speciesId);
				}
				else if (action->Equals(UTF8STRC("bookspecies")))
				{
					NN<Text::String> dispName;
					UInt32 bookAllowDup = 0;
					req->GetHTTPFormUInt32(CSTR("bookAllowDup"), bookAllowDup);
					if (req->GetHTTPFormStr(CSTR("speciesname")).SetTo(dispName) && dispName->leng > 0)
					{
						me->env->BookAddSpecies(mutUsage, species->speciesId, dispName, bookAllowDup != 0);
					}
				}
				else if (action->Equals(UTF8STRC("webfile")))
				{
					NN<Text::String> srcURL;
					NN<Text::String> imgURL;
					Optional<Text::String> location = req->GetHTTPFormStr(CSTR("location"));
					if (req->GetHTTPFormStr(CSTR("srcURL")).SetTo(srcURL) && req->GetHTTPFormStr(CSTR("imgURL")).SetTo(imgURL) && srcURL->leng > 0 && imgURL->leng > 0)
					{
						me->env->SpeciesAddWebfile(mutUsage, species->speciesId, imgURL->ToCString(), srcURL->ToCString(), Text::String::OrEmpty(location)->ToCString());
					}
				}
			}
		}

		IO::MemoryStream mstm;
		Text::UTF8Writer writer(mstm);

		sb.ClearStr();
		sb.Append(cate->chiName);
		sb.AppendC(UTF8STRC(" - "));
		sb.AppendC(species->sciName->v, species->sciName->leng);
		sb.AppendC(UTF8STRC(" "));
		sb.AppendC(species->chiName->v, species->chiName->leng);
		sb.AppendC(UTF8STRC(" "));
		sb.AppendC(species->engName->v, species->engName->leng);
		me->WriteHeader(writer, sb.ToString(), env.user, env.isMobile);
		writer.Write(CSTR("<script type=\"module\" src=\"/app/species.js\"></script>\n"));
		writer.Write(CSTR("<center><h1>"));
		s = Text::XML::ToNewHTMLBodyText(sb.ToString());
		writer.Write(s->ToCString());
		s->Release();
		writer.WriteLine(CSTR("</h1></center>"));

		writer.WriteLine(CSTR("<table border=\"0\"><tr><td>"));
		s = Text::XML::ToNewHTMLBodyText(species->descript->v);
		writer.Write(s->ToCString());
		s->Release();
		if (species->files.GetCount() > 0)
		{
			Bool months[12];
			i = 12;
			while (i-- > 0)
			{
				months[i] = false;
			}
			i = species->files.GetCount();
			while (i-- > 0)
			{
				userFile = species->files.GetItemNoCheck(i);
				if (userFile->captureTimeTicks)
				{
					dt.SetTicks(userFile->captureTimeTicks);
					months[dt.GetMonth() - 1] = true;
				}
			}
			writer.WriteLine(CSTR("<br/><br/>Months"));
			writer.WriteLine(CSTR("<table><tr>"));
			i = 0;
			while (i < 12)
			{
				if (months[i])
				{
					writer.Write(CSTR("<td bgcolor=\"#4060ff\">"));
				}
				else
				{
					writer.Write(CSTR("<td>"));
				}
				sptr = Text::StrUIntOS(sbuff, i + 1);
				writer.Write(CSTRP(sbuff, sptr));
				writer.Write(CSTR("</td>"));
				i++;
			}
			writer.WriteLine(CSTR("</tr></table>"));
		}
		if (species->books.GetCount() > 0)
		{
			Data::DateTime dt;
			writer.WriteLine(CSTR("<br/><br/>"));
			writer.Write(LangGetValue(lang, CSTR("Document")));
			writer.WriteLine(CSTR(":<br/>"));
			writer.WriteLine(CSTR("<table border=\"0\">"));
			i = 0;
			j = species->books.GetCount();
			while (i < j)
			{
				bookSp = species->books.GetItemNoCheck(i);
				if (me->env->BookGet(mutUsage, bookSp->bookId).SetTo(book))
				{
					sb.ClearStr();
					sb.AppendC(UTF8STRC("<tr><td><a href=\"book.html?id="));
					sb.AppendI32(book->id);
					sb.AppendC(UTF8STRC("&cateId="));
					sb.AppendI32(cate->cateId);
					sb.AppendC(UTF8STRC("\" title="));
					s = Text::XML::ToNewAttrText(book->title->v);
					sb.Append(s);
					s->Release();
					sb.AppendC(UTF8STRC("><i>"));
					writer.Write(sb.ToCString());
					s = Text::XML::ToNewHTMLBodyText(bookSp->dispName->v);
					writer.Write(s->ToCString());
					s->Release();
					writer.Write(CSTR("</i></a></td><td>"));
					sb.ClearStr();
					sb.Append(book->author);
					sb.AppendC(UTF8STRC(" ("));
					dt.SetTicks(book->publishDate);
					sb.AppendI32(Data::DateTimeUtil::DispYearI32(dt.GetYear()));
					sb.AppendC(UTF8STRC(")"));
					s = Text::XML::ToNewHTMLBodyText(sb.ToString());
					writer.Write(s->ToCString());
					s->Release();
					writer.WriteLine(CSTR("</td></tr>"));
				}
				i++;
			}
			writer.WriteLine(CSTR("</table>"));
		}
		writer.WriteLine(CSTR("</td><td>"));
		me->WriteLocator(mutUsage, writer, group, cate);
		writer.WriteLine(CSTR("</td></tr></table>"));
		if (env.user.NotNull() || me->env->GroupIsPublic(mutUsage, group->id))
		{
			sb.ClearStr();
			sb.AppendC(UTF8STRC("<a href=\"map/index.html?species="));
			sb.AppendI32(id);
			sb.AppendC(UTF8STRC("\">"));
			sb.Append(LangGetValue(lang, CSTR("ShowMap")));
			sb.AppendC(UTF8STRC("</a><br/>"));
			writer.WriteLine(sb.ToCString());
		}
		writer.WriteLine(CSTR("<hr/>"));
		if (env.user.SetTo(user) && user->userType == UserType::Admin && me->env->BookGetSelected(mutUsage).SetTo(book))
		{
			sb.ClearStr();
			sb.AppendC(UTF8STRC("<form name=\"bookspecies\" action=\"species.html?id="));
			sb.AppendI32(id);
			sb.AppendC(UTF8STRC("&amp;cateId="));
			sb.AppendI32(cateId);
			sb.AppendC(UTF8STRC("\" method=\"POST\"/>"));
			writer.WriteLine(sb.ToCString());
			writer.WriteLine(CSTR("<input type=\"hidden\" name=\"action\" value=\"bookspecies\"/>"));
			writer.Write(CSTR("Selected Book: "));
			s = Text::XML::ToNewHTMLBodyText(book->title->v);
			writer.Write(s->ToCString());
			s->Release();
			writer.Write(CSTR("<br/><input type=\"text\" name=\"speciesname\" value="));
			if (species->sciName->EndsWith(UTF8STRC(" male")))
			{
				sb.ClearStr();
				sb.Append(species->sciName);
				sb.RemoveChars(5);
				s = Text::XML::ToNewAttrText(sb.v);
			}
			else if (species->sciName->EndsWith(UTF8STRC(" female")))
			{
				sb.ClearStr();
				sb.Append(species->sciName);
				sb.RemoveChars(7);
				s = Text::XML::ToNewAttrText(sb.v);
			}
			else
			{
				s = Text::XML::ToNewAttrText(species->sciName->v);
			}
			writer.Write(s->ToCString());
			s->Release();
			writer.Write(CSTR(" /><input type=\"checkbox\" name=\"bookAllowDup\" id=\"bookAllowDup\" value=\"1\"/><label for=\"bookAllowDup\">Allow Duplicate</label>"));
			writer.Write(CSTR("<input type=\"submit\" /><br/>"));
			writer.WriteLine(CSTR("</form><hr/>"));
		}

		Data::ArrayListICaseStringNN fileNameList;
		Data::ArrayListStringNN refURLList;
		sptr = cate->srcDir->ConcatTo(sbuff);
		if (IO::Path::PATH_SEPERATOR != '\\')
		{
			Text::StrReplace(sbuff, '\\', IO::Path::PATH_SEPERATOR);
		}
		sptr = species->dirName->ConcatTo(sptr);
		*sptr++ = IO::Path::PATH_SEPERATOR;
		sptr2 = Text::StrConcatC(sptr, IO::Path::ALL_FILES, IO::Path::ALL_FILES_LEN);
		if (IO::Path::FindFile(CSTRP(sbuff, sptr2)).SetTo(sess))
		{
			while (IO::Path::FindNextFile(sptr, sess, 0, pt, 0).SetTo(sptr2))
			{
				if (pt == IO::Path::PathType::File)
				{
					if (Text::StrEndsWithICaseC(sptr, (UIntOS)(sptr2 - sptr), UTF8STRC(".JPG")) || Text::StrEndsWithICaseC(sptr, (UIntOS)(sptr2 - sptr), UTF8STRC(".PCX")) || Text::StrEndsWithICaseC(sptr, (UIntOS)(sptr2 - sptr), UTF8STRC(".TIF")))
					{
						sptr2[-4] = 0;
						fileNameList.SortedInsert(Text::String::New(sptr, (UIntOS)(sptr2 - sptr - 4)));
					}
				}
			}
			IO::Path::FindFileClose(sess);
		}
		sptr2 = Text::StrConcatC(sptr, UTF8STRC("web.txt"));
		if (IO::Path::GetPathType(CSTRP(sbuff, sptr2)) == IO::Path::PathType::File)
		{
			Text::PString sarr[4];
			IO::FileStream fs(CSTRP(sbuff, sptr2), IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Sequential);
			Text::UTF8Reader reader(fs);
			sb.ClearStr();
			while (reader.ReadLine(sb, 4096))
			{
				if (Text::StrSplitP(sarr, 4, sb, '\t') == 3)
				{
					if (refURLList.SortedIndexOfC(sarr[2].ToCString()) < 0)
					{
						refURLList.SortedInsert(Text::String::New(sarr[2].v, sarr[2].leng));
					}
					sptr2 = Text::StrConcatC(sptr, UTF8STRC("web"));
					*sptr2++ = IO::Path::PATH_SEPERATOR;
					sptr2 = Text::StrConcatC(sptr2, sarr[0].v, sarr[0].leng);
					i = Text::StrLastIndexOfCharC(sptr, (UIntOS)(sptr2 - sptr), '.');
					if (i != INVALID_INDEX)
					{
						sptr[i] = 0;
						sptr2 = &sptr[i];
					}
					fileNameList.Add(Text::String::New(sptr, (UIntOS)(sptr2 - sptr)));
				}
				sb.ClearStr();
			}
		}

		UIntOS colCount = env.scnWidth / GetPreviewSize();
		UIntOS colWidth = 100 / colCount;
		UInt32 currColumn;
		if (fileNameList.GetCount() > 0 || species->files.GetCount() > 0 || species->wfiles.GetCount() > 0)
		{
			currColumn = 0;
			if (env.user.SetTo(user) && user->userType == UserType::Admin)
			{
				sb.ClearStr();
				sb.AppendC(UTF8STRC("<form name=\"userfiles\" action=\"species.html?id="));
				sb.AppendI32(id);
				sb.AppendC(UTF8STRC("&amp;cateId="));
				sb.AppendI32(cateId);
				sb.AppendC(UTF8STRC("\" method=\"POST\"/>"));
				writer.WriteLine(sb.ToCString());
				writer.WriteLine(CSTR("<input type=\"hidden\" name=\"action\"/>"));
			}
			writer.WriteLine(CSTR("<table border=\"0\" width=\"100%\">"));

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
				if (currColumn == 0)
				{
					writer.WriteLine(CSTR("<tr>"));
				}
				sb.ClearStr();
				sb.AppendC(UTF8STRC("<td width=\""));
				sb.AppendUIntOS(colWidth);
				sb.AppendC(UTF8STRC("%\">"));
				writer.WriteLine(sb.ToCString());
				sb.ClearStr();
				sb.AppendC(UTF8STRC("photodetail.html?id="));
				sb.AppendI32(species->speciesId);
				sb.AppendC(UTF8STRC("&cateId="));
				sb.AppendI32(species->cateId);
				sb.AppendC(UTF8STRC("&fileId="));
				sb.AppendI32(userFile->id);
				s = Text::XML::ToNewAttrText(sb.ToString());
				sb.ClearStr();
				sb.AppendC(UTF8STRC("<center><a href="));
				sb.Append(s);
				sb.AppendC(UTF8STRC(">"));
				writer.WriteLine(sb.ToCString());
				s->Release();

				writer.Write(CSTR("<img src="));
				sb.ClearStr();
				sb.AppendC(UTF8STRC("img/photo?id="));
				sb.AppendI32(species->speciesId);
				sb.AppendC(UTF8STRC("&cateId="));
				sb.AppendI32(species->cateId);
				sb.AppendC(UTF8STRC("&width="));
				sb.AppendUIntOS(GetPreviewSize());
				sb.AppendC(UTF8STRC("&height="));
				sb.AppendUIntOS(GetPreviewSize());
				sb.AppendC(UTF8STRC("&fileId="));
				sb.AppendI32(userFile->id);
				s = Text::XML::ToNewAttrText(sb.ToString());
				writer.Write(s->ToCString());
				s->Release();
				writer.Write(CSTR(" border=\"0\">"));
				writer.Write(CSTR("</a><br/>"));
				dt.SetTicks(userFile->fileTimeTicks);
				dt.ToLocalTime();
				if (env.user.SetTo(user) && (user->userType == UserType::Admin || userFile->webuserId == user->id))
				{
					if (user->userType == UserType::Admin)
					{
						sb.ClearStr();
						sb.AppendC(UTF8STRC("<input type=\"checkbox\" id=\"userfile"));
						sb.AppendI32(userFile->id);
						sb.AppendC(UTF8STRC("\" name=\"userfile"));
						sb.AppendI32(userFile->id);
						sb.AppendC(UTF8STRC("\" value=\"1\"/><label for=\"userfile"));
						sb.AppendI32(userFile->id);
						sb.AppendC(UTF8STRC("\">"));
						writer.Write(sb.ToCString());
					}
					sptr2 = dt.ToString(sbuff2, "yyyy-MM-dd HH:mm:ss zzzz");
					writer.Write(CSTRP(sbuff2, sptr2));
					if (userFile->webuserId == user->id)
					{
						if (userFile->location.SetTo(s))
						{
							writer.Write(CSTR(" "));
							s = Text::XML::ToNewHTMLBodyText(s->v);
							writer.Write(s->ToCString());
							s->Release();
						}
					}
					if (userFile->descript.SetTo(s) && s->leng > 0)
					{
						writer.Write(CSTR("<br/>"));
						s = Text::XML::ToNewHTMLBodyText(s->v);
						writer.Write(s->ToCString());
						s->Release();
					}
					if (userFile->webuserId == user->id)
					{
						writer.Write(CSTR("<br/>"));
						s = Text::XML::ToNewHTMLBodyText(userFile->oriFileName->v);
						writer.Write(s->ToCString());
						s->Release();
					}
					if (userFile->tag.SetTo(s) && s->leng > 0)
					{
						writer.Write(CSTR(" <a style=\"color: #337a4b\">"));
						s = Text::XML::ToNewHTMLBodyText(s->v);
						writer.Write(s->ToCString());
						s->Release();
						writer.Write(CSTR("</a>"));
					}
					if (user->userType == UserType::Admin)
					{
						writer.Write(CSTR("</label>"));
					}
					if (userFile->lat != 0 || userFile->lon != 0)
					{
						sb.ClearStr();
						sb.AppendC(UTF8STRC("<br/>"));
						sb.AppendC(UTF8STRC("<a href=\"https://www.google.com/maps/place/"));
						sb.AppendDouble(userFile->lat);
						sb.AppendC(UTF8STRC(","));
						sb.AppendDouble(userFile->lon);
						sb.AppendC(UTF8STRC("/@"));
						sb.AppendDouble(userFile->lat);
						sb.AppendC(UTF8STRC(","));
						sb.AppendDouble(userFile->lon);
						sb.AppendC(UTF8STRC(",19z\">"));
						sb.AppendC(UTF8STRC("Google Map</a>"));
						writer.Write(sb.ToCString());
					}
				}
				else
				{
					sptr2 = dt.ToString(sbuff2, "yyyy-MM-dd zzzz");
					writer.Write(CSTRP(sbuff2, sptr2));
					if (userFile->tag.SetTo(s) && s->leng > 0)
					{
						writer.Write(CSTR(" <a style=\"color: #337a4b\">"));
						s = Text::XML::ToNewHTMLBodyText(s->v);
						writer.Write(s->ToCString());
						s->Release();
						writer.Write(CSTR("</a>"));
					}
				}
				writer.WriteLine(CSTR("</center></td>"));

				currColumn++;
				if (currColumn >= colCount)
				{
					writer.WriteLine(CSTR("</tr>"));
					currColumn = 0;
				}
				i++;
			}

			i = 0;
			j = species->wfiles.GetCount();
			while (i < j)
			{
				wfile = species->wfiles.GetItemNoCheck(i);
				if (currColumn == 0)
				{
					writer.WriteLine(CSTR("<tr>"));
				}
				sb.ClearStr();
				sb.AppendC(UTF8STRC("<td width=\""));
				sb.AppendUIntOS(colWidth);
				sb.AppendC(UTF8STRC("%\">"));
				writer.WriteLine(sb.ToCString());
				sb.ClearStr();
				sb.AppendC(UTF8STRC("photodetail.html?id="));
				sb.AppendI32(species->speciesId);
				sb.AppendC(UTF8STRC("&cateId="));
				sb.AppendI32(species->cateId);
				sb.AppendC(UTF8STRC("&fileWId="));
				sb.AppendI32(wfile->id);
				s = Text::XML::ToNewAttrText(sb.ToString());
				sb.ClearStr();
				sb.AppendC(UTF8STRC("<center><a href="));
				sb.Append(s);
				sb.AppendC(UTF8STRC(">"));
				writer.WriteLine(sb.ToCString());
				s->Release();

				writer.Write(CSTR("<img src="));
				sb.ClearStr();
				sb.AppendC(UTF8STRC("img/photo?id="));
				sb.AppendI32(species->speciesId);
				sb.AppendC(UTF8STRC("&cateId="));
				sb.AppendI32(species->cateId);
				sb.AppendC(UTF8STRC("&width="));
				sb.AppendUIntOS(GetPreviewSize());
				sb.AppendC(UTF8STRC("&height="));
				sb.AppendUIntOS(GetPreviewSize());
				sb.AppendC(UTF8STRC("&fileWId="));
				sb.AppendI32(wfile->id);
				s = Text::XML::ToNewAttrText(sb.ToString());
				writer.Write(s->ToCString());
				s->Release();
				writer.Write(CSTR(" border=\"0\">"));
				writer.Write(CSTR("</a>"));
				Bool newLine = false;
				if (env.user.SetTo(user) && user->userType == UserType::Admin)
				{
					if (wfile->location->leng > 0)
					{
						writer.Write(CSTR("<br/>"));
						newLine = true;
						s = Text::XML::ToNewHTMLBodyText(wfile->location->v);
						writer.Write(s->ToCString());
						s->Release();
					}
				}
				if (wfile->tag.SetTo(s) && s->leng > 0)
				{
					if (!newLine)
					{
						writer.Write(CSTR("<br/>"));
						newLine = true;
					}
					else
					{
						writer.Write(CSTR(" "));
					}
					writer.Write(CSTR("<a style=\"color: #337a4b\">"));
					s = Text::XML::ToNewHTMLBodyText(s->v);
					writer.Write(s->ToCString());
					s->Release();
					writer.Write(CSTR("</a>"));
				}
				writer.WriteLine(CSTR("</center></td>"));

				currColumn++;
				if (currColumn >= colCount)
				{
					writer.WriteLine(CSTR("</tr>"));
					currColumn = 0;
				}

				if (refURLList.SortedIndexOf(wfile->srcUrl) < 0)
				{
					refURLList.SortedInsert(wfile->srcUrl->Clone());
				}

				i++;
			}

			i = 0;
			j = fileNameList.GetCount();
			while (i < j)
			{
				sptr2 = Text::TextBinEnc::URIEncoding::URIEncode(sbuff2, fileNameList.GetItemNoCheck(i)->v);
				if (currColumn == 0)
				{
					writer.WriteLine(CSTR("<tr>"));
				}
				sb.ClearStr();
				sb.AppendC(UTF8STRC("<td width=\""));
				sb.AppendUIntOS(colWidth);
				sb.AppendC(UTF8STRC("%\">"));
				writer.WriteLine(sb.ToCString());
				sb.ClearStr();
				sb.AppendC(UTF8STRC("photodetail.html?id="));
				sb.AppendI32(species->speciesId);
				sb.AppendC(UTF8STRC("&cateId="));
				sb.AppendI32(species->cateId);
				sb.AppendC(UTF8STRC("&file="));
				sb.AppendC(sbuff2, (UIntOS)(sptr2 - sbuff2));
				s = Text::XML::ToNewAttrText(sb.ToString());
				sb.ClearStr();
				sb.AppendC(UTF8STRC("<center><a href="));
				sb.Append(s);
				sb.AppendC(UTF8STRC(">"));
				writer.WriteLine(sb.ToCString());
				s->Release();

				writer.Write(CSTR("<img src="));
				sb.ClearStr();
				sb.AppendC(UTF8STRC("img/photo?id="));
				sb.AppendI32(species->speciesId);
				sb.AppendC(UTF8STRC("&cateId="));
				sb.AppendI32(species->cateId);
				sb.AppendC(UTF8STRC("&width="));
				sb.AppendUIntOS(GetPreviewSize());
				sb.AppendC(UTF8STRC("&height="));
				sb.AppendUIntOS(GetPreviewSize());
				sb.AppendC(UTF8STRC("&file="));
				sb.AppendC(sbuff2, (UIntOS)(sptr2 - sbuff2));
				s = Text::XML::ToNewAttrText(sb.ToString());
				writer.Write(s->ToCString());
				s->Release();
				writer.Write(CSTR(" border=\"0\">"));
				writer.WriteLine(CSTR("</a></center></td>"));

				currColumn++;
				if (currColumn >= colCount)
				{
					writer.WriteLine(CSTR("</tr>"));
					currColumn = 0;
				}

				fileNameList.GetItemNoCheck(i)->Release();
				i++;
			}

			if (currColumn != 0)
			{
				sb.ClearStr();
				sb.AppendC(UTF8STRC("<td width=\""));
				sb.AppendUIntOS(colWidth);
				sb.AppendC(UTF8STRC("%\"></td>"));
				while (currColumn < colCount)
				{
					writer.WriteLine(sb.ToCString());
					currColumn++;
				}
				writer.WriteLine(CSTR("</tr>"));
			}
			writer.WriteLine(CSTR("</table><hr/>"));
			if (env.user.SetTo(user) && user->userType == UserType::Admin)
			{
				writer.WriteLine(CSTR("</form>"));
			}
		}
		if (refURLList.GetCount() > 0)
		{
			writer.WriteLine(CSTR("Reference URL:<br/>"));
			NN<Text::String> url;
			Data::ArrayIterator<NN<Text::String>> it = refURLList.Iterator();
			while (it.HasNext())
			{
				url = it.Next();

				writer.Write(CSTR("<a href="));
				s = Text::XML::ToNewAttrText(url->v);
				writer.Write(s->ToCString());
				s->Release();
				writer.Write(CSTR(">"));
				s = Text::XML::ToNewHTMLBodyText(url->v);
				writer.Write(s->ToCString());
				s->Release();
				writer.WriteLine(CSTR("</a><br/>"));

				url->Release();
			}
			writer.WriteLine(CSTR("<hr/>"));
		}
		if (env.user.SetTo(user) && user->userType == UserType::Admin)
		{
			writer.WriteLine(CSTR("Pick Objects:<br/>"));
			writer.WriteLine(CSTR("<input type=\"button\" value=\"Pick Selected\" onclick=\"document.forms.userfiles.action.value='picksel';document.forms.userfiles.submit();\"/>"));
			writer.WriteLine(CSTR("<input type=\"button\" value=\"Pick All\" onclick=\"document.forms.userfiles.action.value='pickall';document.forms.userfiles.submit();\"/>"));
			writer.WriteLine(CSTR("<hr/>"));
			writer.WriteLine(CSTR("Picked Objects:<br/>"));
			sb.ClearStr();
			sb.AppendC(UTF8STRC("species.html?id="));
			sb.AppendI32(id);
			sb.AppendC(UTF8STRC("&cateId="));
			sb.AppendI32(cateId);
			me->WritePickObjs(mutUsage, writer, env, sb.ToString(), true);
		}

		writer.WriteLine(CSTR("<br/>"));
		writer.Write(CSTR("<a href=\"group.html?id="));
		sb.ClearStr();
		sb.AppendI32(species->groupId);
		sb.AppendC(UTF8STRC("&amp;cateId="));
		sb.AppendI32(group->cateId);
		writer.Write(sb.ToCString());
		writer.Write(CSTR("\">"));
		writer.Write(LangGetValue(lang, CSTR("Back")));
		writer.Write(CSTR("</a>"));

		if (env.user.SetTo(user) && user->userType == UserType::Admin)
		{
			writer.WriteLine(CSTR("<br/>"));
			writer.WriteLine(CSTR("<hr/>"));
			sb.ClearStr();
			sb.AppendC(UTF8STRC("<form name=\"webfile\" action=\"species.html?id="));
			sb.AppendI32(id);
			sb.AppendC(UTF8STRC("&amp;cateId="));
			sb.AppendI32(cateId);
			sb.AppendC(UTF8STRC("\" method=\"POST\"/>"));
			writer.WriteLine(sb.ToCString());
			writer.WriteLine(CSTR("<input type=\"hidden\" name=\"action\" value=\"webfile\"/>"));
			writer.WriteLine(CSTR("Image URL: <input type=\"text\" name=\"imgURL\" value=\"\"/><br/>"));
			writer.WriteLine(CSTR("Source URL: <input type=\"text\" name=\"srcURL\" value=\"\"/><br/>"));
			writer.WriteLine(CSTR("Location: <input type=\"text\" name=\"location\" value=\"\"/><br/>"));
			writer.WriteLine(CSTR("<input type=\"submit\"/><br/>"));
			writer.WriteLine(CSTR("</form>"));
			writer.WriteLine(CSTR("<hr/>"));
			writer.WriteLine(CSTR("<input type=\"button\" value=\"Set Group Photo\" onclick=\"document.forms.userfiles.action.value='setphoto';document.forms.userfiles.submit();\"/>"));
		}

		me->WriteFooter(writer);
		mutUsage.EndUse();
		ResponseMstm(req, resp, mstm, CSTR("text/html"), true);
		return true;
	}
	else
	{
		resp->ResponseError(req, Net::WebStatus::SC_BAD_REQUEST);
		return true;
	}
}

SSWR::OrganWeb::OrganWebMainController::OrganWebMainController(NN<Net::WebServer::MemoryWebSessionManager> sessMgr, NN<OrganWebEnv> env, UInt32 scnSize) : OrganWebController(sessMgr, env, scnSize)
{
	this->AddService(CSTR("/species.html"), Net::WebUtil::RequestMethod::HTTP_GET, SvcSpecies);
	this->AddService(CSTR("/species.html"), Net::WebUtil::RequestMethod::HTTP_POST, SvcSpecies);
}

SSWR::OrganWeb::OrganWebMainController::~OrganWebMainController()
{
}
