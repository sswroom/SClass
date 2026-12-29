#include "Stdafx.h"
#include "Data/ArrayListString.h"
#include "Data/ByteBuffer.h"
#include "Data/FastMapNative.hpp"
#include "IO/FileStream.h"
#include "IO/Path.h"
#include "Net/HTTPClient.h"
#include "Net/SNS/SNS7gogo.h"
#include "Net/SNS/SNSInstagram.h"
#include "Net/SNS/SNSManager.h"
#include "Net/SNS/SNSRSS.h"
#include "Net/SNS/SNSTwitter.h"
#include "Sync/MutexUsage.h"
#include "Sync/SimpleThread.h"
#include "Sync/ThreadUtil.h"
#include "Text/UTF8Reader.h"
#include "Text/UTF8Writer.h"
#include <stdio.h>

Optional<Net::SNS::SNSControl> Net::SNS::SNSManager::CreateControl(Net::SNS::SNSControl::SNSType type, Text::CStringNZ channelId)
{
	Optional<Net::SNS::SNSControl> ctrl = nullptr;
	NN<Net::SNS::SNSControl> nnctrl;
	if (type == Net::SNS::SNSControl::ST_TWITTER)
	{
		NEW_CLASSOPT(ctrl, Net::SNS::SNSTwitter(this->clif, this->ssl, this->encFact, this->userAgent, channelId));
	}
	else if (type == Net::SNS::SNSControl::ST_RSS)
	{
		NEW_CLASSOPT(ctrl, Net::SNS::SNSRSS(this->clif, this->ssl, this->encFact, this->userAgent, channelId, this->log));
	}
	else if (type == Net::SNS::SNSControl::ST_7GOGO)
	{
		NEW_CLASSOPT(ctrl, Net::SNS::SNS7gogo(this->clif, this->ssl, this->encFact, this->userAgent, channelId));
	}
	else if (type == Net::SNS::SNSControl::ST_INSTAGRAM)
	{
		NEW_CLASSOPT(ctrl, Net::SNS::SNSInstagram(this->clif, this->ssl, this->encFact, this->userAgent, channelId));
	}
	if (ctrl.SetTo(nnctrl) && nnctrl->IsError())
	{
		ctrl.Delete();
		return nullptr;
	}
	return ctrl;
}

NN<Net::SNS::SNSManager::ChannelData> Net::SNS::SNSManager::ChannelInit(NN<Net::SNS::SNSControl> ctrl)
{
	NN<Net::SNS::SNSManager::ChannelData> channel;
	NEW_CLASSNN(channel, Net::SNS::SNSManager::ChannelData());
	channel->ctrl = ctrl;
	channel->lastLoadTime = Data::DateTimeUtil::GetCurrTimeMillis();

	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	sptr = this->dataPath->ConcatTo(sbuff);
	if (sptr[-1] != IO::Path::PATH_SEPERATOR)
	{
		*sptr++ = IO::Path::PATH_SEPERATOR;
	}
	sptr = ctrl->GetDirName(sptr);
	IO::Path::CreateDirectory(CSTRZP(sbuff, sptr));
	*sptr++ = IO::Path::PATH_SEPERATOR;
	sptr = Text::StrConcatC(sptr, UTF8STRC("curritem.txt"));
	Text::StringBuilderUTF8 sb;
	IO::FileStream fs(CSTRZP(sbuff, sptr), IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
	Text::UTF8Reader reader(fs);
	while (reader.ReadLine(sb, 1024))
	{
		if (sb.GetLength() > 0)
		{
			channel->currItems.SortedInsert(Text::String::New(sb.ToString(), sb.GetLength()));
		}
		sb.ClearStr();
	}
	return channel;
}

void Net::SNS::SNSManager::ChannelAddMessage(NN<Net::SNS::SNSManager::ChannelData> channel, NN<Net::SNS::SNSControl::SNSItem> item)
{
	Data::DateTime dt;
	dt.SetTicks(item->msgTime);
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UTF8Char> sptr2;
	sptr = this->dataPath->ConcatTo(sbuff);
	if (sptr[-1] != IO::Path::PATH_SEPERATOR)
	{
		*sptr++ = IO::Path::PATH_SEPERATOR;
	}
	sptr = channel->ctrl->GetDirName(sptr);
	IO::Path::CreateDirectory(CSTRZP(sbuff, sptr));
	*sptr++ = IO::Path::PATH_SEPERATOR;
	sptr = dt.ToString(sptr, "yyyyMM");
	sptr = Text::StrConcatC(sptr, UTF8STRC(".csv"));

	Text::StringBuilderUTF8 sb;
	Text::StringBuilderUTF8 sb2;
	NN<Text::String> s;
	{
		IO::FileStream fs(CSTRZP(sbuff, sptr), IO::FileMode::Append, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
		Text::UTF8Writer writer(fs);
		s = Text::String::NewCSVRec(item->id->v);
		sb.Append(s);
		s->Release();
		sb.AppendUTF8Char(',');
		sb.AppendUTF8Char('"');
		sb.AppendI64(item->msgTime);
		sb.AppendUTF8Char('"');
		sb.AppendUTF8Char(',');
		if (item->title.SetTo(s))
		{
			s = Text::String::NewCSVRec(s->v);
			sb.Append(s);
			s->Release();
		}
		else
		{
			sb.AppendChar('"', 2);
		}
		sb.AppendUTF8Char(',');
		s = Text::String::NewCSVRec(item->message->v);
		sb.Append(s);
		s->Release();
		sb.AppendUTF8Char(',');
		if (item->msgLink.SetTo(s))
		{
			s = Text::String::NewCSVRec(s->v);
			sb.Append(s);
			s->Release();
		}
		else
		{
			sb.AppendChar('"', 2);
		}
		sb.AppendUTF8Char(',');
		if (item->imgURL.SetTo(s))
		{
			s = Text::String::NewCSVRec(s->v);
			sb.Append(s);
			s->Release();
		}
		else
		{
			sb.AppendChar('"', 2);
		}
		writer.WriteLine(sb.ToCString());
	}

	if (item->imgURL.SetTo(s) && s->v[0])
	{
		UIntOS i = 0;
		UIntOS j;
		UIntOS k;
		UIntOS retryCnt;
		UInt64 leng;
		Text::PString sarr[2];
		NN<Net::HTTPClient> cli;
		Data::ByteBuffer tmpBuff(65536);

		sptr = this->dataPath->ConcatTo(sbuff);
		if (sptr[-1] != IO::Path::PATH_SEPERATOR)
		{
			*sptr++ = IO::Path::PATH_SEPERATOR;
		}
		sptr = channel->ctrl->GetDirName(sptr);
		IO::Path::CreateDirectory(CSTRZP(sbuff, sptr));
		*sptr++ = IO::Path::PATH_SEPERATOR;
		sptr = dt.ToString(sptr, "yyyyMM");
		IO::Path::CreateDirectory(CSTRZP(sbuff, sptr));
		*sptr++ = IO::Path::PATH_SEPERATOR;
		sptr = channel->ctrl->GetItemShortId(sptr, item);
		*sptr++ = '_';

		sb.ClearStr();
		sb.Append(s);
		sarr[1] = sb;
		while (true)
		{
			j = Text::StrSplitP(sarr, 2, sarr[1], ' ');
			retryCnt = 0;
			while (retryCnt < 3)
			{
				cli = Net::HTTPClient::CreateClient(this->clif, this->ssl, OPTSTR_CSTR(this->userAgent), true, Text::StrStartsWithC(sarr[0].v, sarr[0].leng, UTF8STRC("https://")));
				if (cli->Connect(sarr[0].ToCString(), Net::WebUtil::RequestMethod::HTTP_GET, 0, 0, true))
				{
					if (Text::StrEndsWithC(sarr[0].v, sarr[0].leng, UTF8STRC(".mp4")))
					{
						sptr2 = Text::StrConcatC(Text::StrUIntOS(sptr, i), UTF8STRC(".mp4"));
					}
					else if (Text::StrEndsWithC(sarr[0].v, sarr[0].leng, UTF8STRC(".png")))
					{
						sptr2 = Text::StrConcatC(Text::StrUIntOS(sptr, i), UTF8STRC(".png"));
					}
					else
					{
						sptr2 = Text::StrConcatC(Text::StrUIntOS(sptr, i), UTF8STRC(".jpg"));
					}
					leng = 0;
					{
						IO::FileStream fs(CSTRZP(sbuff, sptr2), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
						while (true)
						{
							k = cli->Read(tmpBuff);
							if (k <= 0)
							{
								break;
							}
							leng += fs.Write(tmpBuff.WithSize(k));
						}
					}
					if (cli->GetContentLength() > 0 && cli->GetContentLength() != leng)
					{
						printf("Image download failed: %lld != %lld, url: %s\r\n", cli->GetContentLength(), leng, sarr[0].v.Ptr());
						IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff));
						retryCnt++;
					}
					else if (cli->GetContentLength() == 0 && leng == 0)
					{
						printf("Image download failed: HTTP Status = %d, url: %s\r\n", cli->GetRespStatus(), sarr[0].v.Ptr());
						IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff));
						retryCnt = 5;
					}
					else
					{
						retryCnt = 5;
						i++;
					}
				}
				else
				{
					printf("Image download failed: Cannot connect to server, url: %s\r\n", sarr[0].v.Ptr());
					retryCnt++;
				}
				cli.Delete();
			}

			if (j != 2)
			{
				break;
			}
		}

		if (item->videoURL.SetTo(s) && s->v[0])
		{
			sb.ClearStr();
			sb.Append(s);
			sarr[1] = sb;
			while (true)
			{
				j = Text::StrSplitP(sarr, 2, sarr[1], ' ');
				cli = Net::HTTPClient::CreateClient(this->clif, this->ssl, OPTSTR_CSTR(this->userAgent), true, Text::StrStartsWithC(sarr[0].v, sarr[0].leng, UTF8STRC("https://")));
				if (cli->Connect(sarr[0].ToCString(), Net::WebUtil::RequestMethod::HTTP_GET, 0, 0, true))
				{
					sptr2 = Text::StrConcatC(Text::StrUIntOS(sptr, i), UTF8STRC(".mp4"));
					leng = 0;
					{
						IO::FileStream fs(CSTRZP(sbuff, sptr2), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
						while (true)
						{
							k = cli->Read(tmpBuff);
							if (k <= 0)
							{
								break;
							}
							leng += fs.Write(tmpBuff.WithSize(k));
						}
					}
					if (cli->GetContentLength() > 0 && cli->GetContentLength() != leng)
					{
						printf("Video download failed: %lld != %lld, url: %s\r\n", cli->GetContentLength(), leng, sarr[0].v.Ptr());
						IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff));
					}
					else if (cli->GetContentLength() == 0 && leng == 0)
					{
						printf("Video download failed: HTTP Status = %d, url: %s\r\n", cli->GetRespStatus(), sarr[0].v.Ptr());
						IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff));
					}
					else
					{
						i++;
					}
				}
				cli.Delete();

				if (j != 2)
				{
					break;
				}
			}
		}
	}
}

void Net::SNS::SNSManager::ChannelStoreCurr(NN<Net::SNS::SNSManager::ChannelData> channel)
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	sptr = this->dataPath->ConcatTo(sbuff);
	if (sptr[-1] != IO::Path::PATH_SEPERATOR)
	{
		*sptr++ = IO::Path::PATH_SEPERATOR;
	}
	sptr = channel->ctrl->GetDirName(sptr);
	IO::Path::CreateDirectory(CSTRZP(sbuff, sptr));
	*sptr++ = IO::Path::PATH_SEPERATOR;
	sptr = Text::StrConcatC(sptr, UTF8STRC("curritem.txt"));
	Text::StringBuilderUTF8 sb;
	IO::FileStream fs(CSTRZP(sbuff, sptr), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
	Text::UTF8Writer writer(fs);
	Data::ArrayIterator<NN<Text::String>> it = channel->currItems.Iterator();
	while (it.HasNext())
	{
		NN<Text::String> s = it.Next();
		writer.WriteLine(s->ToCString());
	}
}

void Net::SNS::SNSManager::ChannelUpdate(NN<Net::SNS::SNSManager::ChannelData> channel)
{
	Data::ArrayListNN<Net::SNS::SNSControl::SNSItem> itemList;
	NN<Net::SNS::SNSControl::SNSItem> item;
	Bool updated = false;
	channel->ctrl->GetCurrItems(itemList);
	Data::ArrayListStringNN oldItems;
	oldItems.AddAll(channel->currItems);
	UIntOS i;
	UIntOS j;
	IntOS si;
	i = 0;
	j = itemList.GetCount();
	while (i < j)
	{
		item = itemList.GetItemNoCheck(i);
		si = oldItems.SortedIndexOf(item->id);
		if (si >= 0)
		{
			oldItems.RemoveAt((UIntOS)si);
		}
		else
		{
			channel->currItems.SortedInsert(item->id->Clone());
			this->ChannelAddMessage(channel, item);
			updated = true;
		}
		
		i++;
	}
	i = oldItems.GetCount();
	while (i-- > 0)
	{
		si = channel->currItems.SortedIndexOf(Text::String::OrEmpty(oldItems.GetItem(i)));
		if (si >= 0)
		{
			OPTSTR_DEL(channel->currItems.RemoveAt((UIntOS)si));
			updated = true;
		}
	}
	if (updated)
	{
		this->ChannelStoreCurr(channel);
	}
}

void Net::SNS::SNSManager::ChannelReload(NN<Net::SNS::SNSManager::ChannelData> channel)
{
	printf("Reload %s\r\n", channel->ctrl->GetChannelId()->v.Ptr());
	if (channel->ctrl->Reload())
	{
		this->ChannelUpdate(channel);
	}
}

UInt32 __stdcall Net::SNS::SNSManager::ThreadProc(AnyType userObj)
{
	NN<Net::SNS::SNSManager> me = userObj.GetNN<Net::SNS::SNSManager>();
	Int64 t;
	UIntOS i;
	Int32 cnt;
	NN<Net::SNS::SNSManager::ChannelData> channel;
	me->threadRunning = true;
	{
		Data::FastMapNative<Int32, Int32> cntMap;
		while (!me->threadToStop)
		{
			t = Data::DateTimeUtil::GetCurrTimeMillis();
			Sync::MutexUsage mutUsage(me->mut);
			cntMap.Clear();
			i = me->channelList.GetCount();
			while (i-- > 0)
			{
				channel = me->channelList.GetItemNoCheck(i);
				if (t - channel->lastLoadTime >= channel->ctrl->GetMinIntevalMS())
				{
					cnt = cntMap.Get((Int32)channel->ctrl->GetSNSType());
					if (cnt < 5)
					{
						channel->lastLoadTime = Data::DateTimeUtil::GetCurrTimeMillis();
						me->ChannelReload(channel);
						cntMap.Put((Int32)channel->ctrl->GetSNSType(), cnt + 1);
					}
				}
			}
			mutUsage.EndUse();
			me->threadEvt.Wait(60000);
		}
	}
	me->threadRunning = false;
	return 0;
}

Net::SNS::SNSManager::SNSManager(NN<Net::TCPClientFactory> clif, Optional<Net::SSLEngine> ssl, Optional<Text::EncodingFactory> encFact, Text::CString userAgent, Text::CString dataPath, NN<IO::LogTool> log)
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UTF8Char> sptr2;
	this->clif = clif;
	this->ssl = ssl;
	this->encFact = encFact;
	this->log = log;
	this->userAgent = Text::String::NewOrNull(userAgent);

	this->threadRunning = false;
	this->threadToStop = false;

	Text::CStringZ nndataPath;
	if (dataPath.SetTo(nndataPath) && nndataPath.leng > 0)
	{
		this->dataPath = Text::String::New(nndataPath);
		sptr = this->dataPath->ConcatTo(sbuff);
	}
	else
	{
		sptr = IO::Path::GetProcessFileName(sbuff).Or(sbuff);
		sptr = IO::Path::AppendPath(sbuff, sptr, CSTR("SNS"));
		this->dataPath = Text::String::New(sbuff, (UIntOS)(sptr - sbuff));
	}
	if (sptr[-1] != IO::Path::PATH_SEPERATOR)
	{
		*sptr++ = IO::Path::PATH_SEPERATOR;
	}
	sptr2 = Text::StrConcatC(sptr, IO::Path::ALL_FILES, IO::Path::ALL_FILES_LEN);
	NN<IO::Path::FindFileSession> sess;
	if (IO::Path::FindFile(CSTRZP(sbuff, sptr2)).SetTo(sess))
	{
		Text::StringBuilderUTF8 sb;
		IO::Path::PathType pt;
		Net::SNS::SNSControl::SNSType type = Net::SNS::SNSControl::ST_UNKNOWN;
		while (IO::Path::FindNextFile(sptr, sess, 0, pt, 0).SetTo(sptr2))
		{
			if (pt == IO::Path::PathType::Directory && sptr[0] != '.')
			{
				*sptr2++ = IO::Path::PATH_SEPERATOR;
				sptr2 = Text::StrConcatC(sptr2, UTF8STRC("channel.txt"));
				IO::FileStream fs(CSTRZP(sbuff, sptr), IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
				Text::UTF8Reader reader(fs);
				sb.ClearStr();
				if (reader.ReadLine(sb, 1024))
				{
					type = Net::SNS::SNSControl::SNSTypeFromName(sb.ToCString());
				}
				sb.ClearStr();
				if (reader.ReadLine(sb, 1024))
				{
					if (sb.GetLength() > 0)
					{
						NN<Net::SNS::SNSControl> ctrl;
						if (this->CreateControl(type, sb.ToCString()).SetTo(ctrl))
						{
							NN<Net::SNS::SNSManager::ChannelData> channel = this->ChannelInit(ctrl);
							this->channelList.Add(channel);
							this->ChannelUpdate(channel);
						}
					}
				}
			}
		}
		IO::Path::FindFileClose(sess);
	}

	Sync::ThreadUtil::Create(ThreadProc, this);
	while (!this->threadRunning)
	{
		Sync::SimpleThread::Sleep(10);
	}
}

Net::SNS::SNSManager::~SNSManager()
{
	UIntOS i;
	UIntOS j;
	NN<Net::SNS::SNSManager::ChannelData> channel;
	this->threadToStop = true;
	this->threadEvt.Set();
	while (this->threadRunning)
	{
		Sync::SimpleThread::Sleep(10);
	}

	OPTSTR_DEL(this->userAgent);
	this->dataPath->Release();
	i = this->channelList.GetCount();
	while (i-- > 0)
	{
		channel = this->channelList.GetItemNoCheck(i);
		channel->ctrl.Delete();
		j = channel->currItems.GetCount();
		while (j-- > 0)
		{
			OPTSTR_DEL(channel->currItems.GetItem(j));
		}
		channel.Delete();
	}
}

Optional<Net::SNS::SNSControl> Net::SNS::SNSManager::AddChannel(Net::SNS::SNSControl::SNSType type, Text::CStringNZ channelId)
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	NN<Net::SNS::SNSControl> ctrl;
	UIntOS i = 0;
	UIntOS j = this->channelList.GetCount();
	while (i < j)
	{
		ctrl = this->channelList.GetItemNoCheck(i)->ctrl;
		if (ctrl->GetSNSType() == type && ctrl->GetChannelId()->Equals(channelId.v, channelId.leng))
		{
			return nullptr;
		}
		i++;
	}

	if (CreateControl(type, channelId).SetTo(ctrl))
	{
		sptr = this->dataPath->ConcatTo(sbuff);
		if (sptr[-1] != IO::Path::PATH_SEPERATOR)
		{
			*sptr++ = IO::Path::PATH_SEPERATOR;
		}
		sptr = ctrl->GetDirName(sptr);
		IO::Path::CreateDirectory(CSTRZP(sbuff, sptr));
		*sptr++ = IO::Path::PATH_SEPERATOR;
		sptr = Text::StrConcatC(sptr, UTF8STRC("channel.txt"));
		{
			IO::FileStream fs(CSTRZP(sbuff, sptr), IO::FileMode::Create, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
			Text::UTF8Writer writer(fs);
			writer.WriteLine(Net::SNS::SNSControl::SNSTypeGetName(ctrl->GetSNSType()));
			NN<Text::String> s = ctrl->GetChannelId();
			writer.WriteLine(s->ToCString());
		}
		NN<Net::SNS::SNSManager::ChannelData> channel = this->ChannelInit(ctrl);
		Sync::MutexUsage mutUsage(this->mut);
		this->channelList.Add(channel);
		this->ChannelUpdate(channel);
		mutUsage.EndUse();
		return ctrl;
	}
	return nullptr;
}

void Net::SNS::SNSManager::Use(NN<Sync::MutexUsage> mutUsage)
{
	mutUsage->ReplaceMutex(this->mut);
}

UIntOS Net::SNS::SNSManager::GetCount() const
{
	return this->channelList.GetCount();
}

NN<Net::SNS::SNSControl> Net::SNS::SNSManager::GetItemNoCheck(UIntOS index) const
{
	return this->channelList.GetItemNoCheck(index)->ctrl;
}

Optional<Net::SNS::SNSControl> Net::SNS::SNSManager::GetItem(UIntOS index) const
{
	NN<ChannelData> data;
	if (this->channelList.GetItem(index).SetTo(data))
		return data->ctrl;
	return nullptr;
}
