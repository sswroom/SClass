#include "Stdafx.h"
#include "MyMemory.h"
#include "IO/FileUtil.h"
#include "IO/IniFile.h"
#include "IO/PackageFile.h"
#include "IO/Path.h"
#include "IO/StmData/FileData.h"
#include "Manage/Process.h"
#include "Net/OSSocketFactory.h"
#include "Net/SSLEngineFactory.h"
#include "Net/WebSite/WebSite48IdolControl.h"
#include "Parser/FullParserList.h"
#include "SSWR/DownloadMonitor/DownMonCore.h"
#include "Sync/MutexUsage.h"
#include "Sync/SimpleThread.h"
#include "Text/StringBuilderUTF8.h"
#include "UI/Clipboard.h"

Bool SSWR::DownloadMonitor::DownMonCore::FFMPEGMux(UnsafeArray<const UTF8Char> videoFile, UnsafeArray<const UTF8Char> audioFile, UnsafeArray<const UTF8Char> outFile)
{
	UInt64 fileSize1 = IO::Path::GetFileSize(Text::CStringZ::FromPtr(videoFile));
	UInt64 fileSize2 = IO::Path::GetFileSize(Text::CStringZ::FromPtr(audioFile));
	if (fileSize1 < 1024)
		return false;
	if (fileSize2 < 1024)
		return false;
	fileSize1 += fileSize2;
	Text::StringBuilderUTF8 sb;
	sb.AppendC(UTF8STRC("\""));
	sb.Append(this->ffmpegPath);
	sb.AppendC(UTF8STRC("\" -i \""));
	sb.AppendSlow(videoFile);
	sb.AppendC(UTF8STRC("\" -i \""));
	sb.AppendSlow(audioFile);
	sb.AppendC(UTF8STRC("\" -map 0:0 -map 1:0 -c:a:0 copy -vcodec copy \""));
	sb.AppendSlow(outFile);
	sb.AppendC(UTF8STRC("\""));
	Manage::Process proc(sb.ToString());
	while (proc.IsRunning())
	{
		Sync::SimpleThread::Sleep(100);
	}
	fileSize2 = IO::Path::GetFileSize(Text::CStringZ::FromPtr(outFile));
	if ((Double)fileSize1 > (Double)fileSize2 * 0.9 && (Double)fileSize1 < (Double)fileSize2 * 1.1)
	{
		return true;
	}
	else
	{
		return false;
	}
}

Bool SSWR::DownloadMonitor::DownMonCore::FFMPEGMuxAAC(UnsafeArray<const UTF8Char> videoFile, UnsafeArray<const UTF8Char> audioFile, UnsafeArray<const UTF8Char> outFile)
{
	UInt64 fileSize1 = IO::Path::GetFileSize(Text::CStringZ::FromPtr(videoFile));
	UInt64 fileSize2 = IO::Path::GetFileSize(Text::CStringZ::FromPtr(audioFile));
	if (fileSize1 < 1024)
		return false;
	if (fileSize2 < 1024)
		return false;
	fileSize1 += fileSize2;
	Text::StringBuilderUTF8 sb;
	sb.AppendC(UTF8STRC("\""));
	sb.Append(this->ffmpegPath);
	sb.AppendC(UTF8STRC("\" -i \""));
	sb.AppendSlow(videoFile);
	sb.AppendC(UTF8STRC("\" -i \""));
	sb.AppendSlow(audioFile);
	sb.AppendC(UTF8STRC("\" -map 0:0 -map 1:0 -c:a:0 aac -vcodec copy \""));
	sb.AppendSlow(outFile);
	sb.AppendC(UTF8STRC("\""));
	Manage::Process proc(sb.ToString());
	while (proc.IsRunning())
	{
		Sync::SimpleThread::Sleep(100);
	}
	fileSize2 = IO::Path::GetFileSize(Text::CStringZ::FromPtr(outFile));
	if ((Double)fileSize1 > (Double)fileSize2 * 0.9 && (Double)fileSize1 < (Double)fileSize2 * 1.1)
	{
		return true;
	}
	else
	{
		return false;
	}
}

Bool SSWR::DownloadMonitor::DownMonCore::ExtractZIP(Text::CStringNZ zipFile, Text::CStringZ mp4File)
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	NN<IO::PackageFile> pkgFile;
	Bool valid = false;
	IO::StmData::FileData fd(zipFile, false);
	if (Optional<IO::PackageFile>::ConvertFrom(this->parsers->ParseFileType(fd, IO::ParserType::PackageFile)).SetTo(pkgFile))
	{
		if (pkgFile->GetCount() == 1)
		{
			sbuff[0] = 0;
			if (pkgFile->GetItemName(sbuff, 0).SetTo(sptr) && Text::StrEndsWithICaseC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC(".MP4")) && pkgFile->GetItemType(0) == IO::PackageFile::PackObjectType::StreamData)
			{
				valid = pkgFile->CopyTo(0, mp4File, true);
			}
		}
		pkgFile.Delete();
	}
	return valid;
}

Bool SSWR::DownloadMonitor::DownMonCore::VideoValid(Text::CStringNZ fileName)
{
	NN<Media::MediaFile> mediaFile;
	Bool valid = false;
	IO::StmData::FileData fd(fileName, false);
	if (Optional<Media::MediaFile>::ConvertFrom(this->parsers->ParseFileType(fd, IO::ParserType::MediaFile)).SetTo(mediaFile))
	{
		valid = this->checker.IsValid(mediaFile);
		mediaFile.Delete();
	}
	return valid;
}

void SSWR::DownloadMonitor::DownMonCore::ProcessDir(NN<Text::String> downPath, NN<Text::String> succPath, NN<Text::String> errPath)
{
	Bool downFound = false;;
	UTF8Char sbuff[512];
	UTF8Char sbuff2[512];
	UTF8Char sbuff3[512];
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UTF8Char> sptrEnd;
	UnsafeArray<UTF8Char> sptr2;
	UnsafeArray<UTF8Char> sptr3;
//	printf("ProcessDir\r\n");
	sptr = downPath->ConcatTo(sbuff);
	if (sptr[-1] != IO::Path::PATH_SEPERATOR)
	{
		*sptr++ = IO::Path::PATH_SEPERATOR;
	}
	sptr2 = Text::StrConcatC(sptr, IO::Path::ALL_FILES, IO::Path::ALL_FILES_LEN);
	NN<IO::Path::FindFileSession> sess;
	if (IO::Path::FindFile(CSTRZP(sbuff, sptr2)).SetTo(sess))
	{
//		printf("checking: %s\r\n", sbuff);
		this->chkStatus = CS_CHECKING;
		UInt64 fileSize;
		UInt64 fileSize2;
		IO::Path::PathType pt;
		Data::Timestamp modTime;
		IO::ActiveStreamReader::BottleNeckType bnt;

		while (IO::Path::FindNextFile(sptr, sess, modTime, pt, fileSize).SetTo(sptr2))
		{
//			printf("File: %s\r\n", sptr);
			if (Text::StrEndsWithICaseC(sptr, (UIntOS)(sptr2 - sptr), UTF8STRC(" - DASH.MP4")))
			{
				sptrEnd = sptr2;
				sptr2 = Text::StrConcatC(sbuff2, sbuff, (UIntOS)(sptrEnd - sbuff));
				sptr2 = Text::StrConcatC(sptr2, UTF8STRC(".part"));
				if (IO::Path::GetPathType(CSTRZP(sbuff2, sptr2)) == IO::Path::PathType::File)
				{
				}
				else
				{
					sptr2 = Text::StrConcatC(sbuff2, sbuff, (UIntOS)(sptrEnd - sbuff)) - 4;
					sptr2 = Text::StrConcatC(sptr2, UTF8STRC(".aac"));
					if (IO::Path::GetPathType(CSTRZP(sbuff2, sptr2)) == IO::Path::PathType::File)
					{
						fileSize = IO::Path::GetFileSize(Text::CStringZ::FromPtr(sbuff));
						fileSize2 = IO::Path::GetFileSize(Text::CStringZ::FromPtr(sbuff2));
						if (fileSize >= 1024 && fileSize2 >= 1024)
						{
							sptr3 = this->ytPath->ConcatTo(sbuff3);
							if (sptr3[-1] != IO::Path::PATH_SEPERATOR)
							{
								*sptr3++ = IO::Path::PATH_SEPERATOR;
							}
							sptr3 = Text::StrConcatC(sptr3, sptr, (UIntOS)(sptrEnd - sptr)) - 11;
							sptr3 = Text::StrConcatC(sptr3, UTF8STRC(".mp4"));
							this->chkStatus = CS_MUXING;
							if (FFMPEGMux(sbuff, sbuff2, sbuff3))
							{
								this->chkStatus = CS_VALIDATING;
								if (VideoValid({sbuff3, (UIntOS)(sptr3 - sbuff3)}))
								{
									IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff));
									IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff2));
								}
								else
								{
									IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff3));
								}
								this->chkStatus = CS_CHECKING;
							}
							else
							{
								sptr2 = errPath->ConcatTo(sbuff2);
								if (sptr2[-1] != IO::Path::PATH_SEPERATOR)
								{
									*sptr2++ = IO::Path::PATH_SEPERATOR;
								}
								sptr2 = Text::StrConcatC(sptr2, sptr, (UIntOS)(sptrEnd - sptr));
								this->chkStatus = CS_MOVING;
								IO::FileUtil::MoveFile(CSTRZP(sbuff, sptrEnd), CSTRZP(sbuff2, sptr2), IO::FileUtil::FileExistAction::Overwrite, nullptr, bnt);
								this->chkStatus = CS_CHECKING;
							}
						}
					}
				}
			}
			else if (Text::StrEndsWithICaseC(sptr, (UIntOS)(sptr2 - sptr), UTF8STRC(" - DASH.WEBM")))
			{
				sptrEnd = sptr2;
				sptr2 = Text::StrConcatC(sbuff2, sbuff, (UIntOS)(sptrEnd - sbuff));
				sptr2 = Text::StrConcatC(sptr2, UTF8STRC(".part"));
				if (IO::Path::GetPathType(CSTRZP(sbuff2, sptr2)) == IO::Path::PathType::File)
				{
				}
				else
				{
					sptr2 = Text::StrConcatC(sbuff2, sbuff, (UIntOS)(sptrEnd - sbuff)) - 5;
					sptr2 = Text::StrConcatC(sptr2, UTF8STRC(".opus"));
					if (IO::Path::GetPathType(CSTRZP(sbuff2, sptr2)) == IO::Path::PathType::File)
					{
						fileSize = IO::Path::GetFileSize(Text::CStringZ::FromPtr(sbuff));
						fileSize2 = IO::Path::GetFileSize(Text::CStringZ::FromPtr(sbuff2));
						if (fileSize >= 1024 && fileSize2 >= 1024)
						{
							sptr3 = this->ytPath->ConcatTo(sbuff3);
							if (sptr3[-1] != IO::Path::PATH_SEPERATOR)
							{
								*sptr3++ = IO::Path::PATH_SEPERATOR;
							}
							sptr3 = Text::StrConcatC(sptr3, sptr, (UIntOS)(sptrEnd - sptr)) - 12;
							sptr3 = Text::StrConcatC(sptr3, UTF8STRC(".mp4"));
							this->chkStatus = CS_MUXING;
							if (FFMPEGMuxAAC(sbuff, sbuff2, sbuff3))
							{
								this->chkStatus = CS_VALIDATING;
								if (VideoValid({sbuff3, (UIntOS)(sptr3 - sbuff3)}))
								{
									IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff));
									IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff2));
								}
								else
								{
									IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff3));

									sptr2 = errPath->ConcatTo(sbuff2);
									if (sptr2[-1] != IO::Path::PATH_SEPERATOR)
									{
										*sptr2++ = IO::Path::PATH_SEPERATOR;
									}
									sptr2 = Text::StrConcatC(sptr2, sptr, (UIntOS)(sptrEnd - sptr));
									this->chkStatus = CS_MOVING;
									IO::FileUtil::MoveFile(CSTRZP(sbuff, sptrEnd), CSTRZP(sbuff2, sptr2), IO::FileUtil::FileExistAction::Overwrite, nullptr, bnt);
								}
								this->chkStatus = CS_CHECKING;
							}
							else
							{
								sptr2 = errPath->ConcatTo(sbuff2);
								if (sptr2[-1] != IO::Path::PATH_SEPERATOR)
								{
									*sptr2++ = IO::Path::PATH_SEPERATOR;
								}
								sptr2 = Text::StrConcatC(sptr2, sptr, (UIntOS)(sptrEnd - sptr));
								this->chkStatus = CS_MOVING;
								IO::FileUtil::MoveFile(CSTRZP(sbuff, sptrEnd), CSTRZP(sbuff2, sptr2), IO::FileUtil::FileExistAction::Overwrite, nullptr, bnt);
								this->chkStatus = CS_CHECKING;
							}
						}
					}
				}
			}
			else if (Text::StrEndsWithICaseC(sptr, (UIntOS)(sptr2 - sptr), UTF8STRC(".MP4")))
			{
				sptrEnd = sptr2;
//				printf("MP4 found: %s\r\n", sptr);
				sptr2 = Text::StrConcatC(sbuff2, sbuff, (UIntOS)(sptrEnd - sbuff));
				sptr2 = Text::StrConcatC(sptr2, UTF8STRC(".part"));
				if (IO::Path::GetPathType(CSTRZP(sbuff2, sptr2)) == IO::Path::PathType::File)
				{
					downFound = true;
				}
				else
				{
					this->chkStatus = CS_VALIDATING;
					if (VideoValid({sbuff, (UIntOS)(sptrEnd - sbuff)}))
					{
						sptr2 = succPath->ConcatTo(sbuff2);
						Int32 webType = 0;
						Int32 id = this->FileGetByName({sptr, (UIntOS)(sptrEnd - sptr)}, webType);
						if (id != 0 && webType != 0)
						{
							this->FileEnd(id, webType);
							if (this->fileEndHdlr)
							{
								this->fileEndHdlr(this->fileEndObj, id, webType);
							}
						}
					}
					else
					{
						sptr2 = errPath->ConcatTo(sbuff2);
					}
					if (sptr2[-1] != IO::Path::PATH_SEPERATOR)
					{
						*sptr2++ = IO::Path::PATH_SEPERATOR;
					}
					sptr2 = Text::StrConcatC(sptr2, sptr, (UIntOS)(sptrEnd - sptr));
					this->chkStatus = CS_MOVING;
					IO::FileUtil::MoveFile(CSTRZP(sbuff, sptrEnd), CSTRZP(sbuff2, sptr2), IO::FileUtil::FileExistAction::Overwrite, nullptr, bnt);
					this->chkStatus = CS_CHECKING;
				}
			}
			else if (Text::StrEndsWithICaseC(sptr, (UIntOS)(sptr2 - sptr), UTF8STRC(".ZIP")))
			{
				sptrEnd = sptr2;
				sptr2 = Text::StrConcatC(sbuff2, sbuff, (UIntOS)(sptrEnd - sbuff));
				sptr2 = Text::StrConcatC(sptr2, UTF8STRC(".part"));
				if (IO::Path::GetPathType(CSTRZP(sbuff2, sptr2)) == IO::Path::PathType::File)
				{
				}
				else
				{
					sptr2 = Text::StrConcatC(sbuff2, sbuff, (UIntOS)(sptrEnd - sbuff)) - 4;
					sptr2 = Text::StrConcatC(sptr2, UTF8STRC(".mp4"));
					this->chkStatus = CS_EXTRACTING;
					if (ExtractZIP(CSTRZP(sbuff, sptrEnd), CSTRZP(sbuff2, sptr2)))
					{
						this->chkStatus = CS_VALIDATING;
						if (VideoValid(CSTRZP(sbuff2, sptr2)))
						{
							IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff));
							Text::StrConcatC(sbuff, sbuff2, (UIntOS)(sptr2 - sbuff2));

							Int32 webType = 0;
							Int32 id = this->FileGetByName({sptr, (UIntOS)(sptrEnd - sptr)}, webType);
							if (id != 0 && webType != 0)
							{
								this->FileEnd(id, webType);
								if (this->fileEndHdlr)
								{
									this->fileEndHdlr(this->fileEndObj, id, webType);
								}
							}

							sptr2 = succPath->ConcatTo(sbuff2);
							if (sptr2[-1] != IO::Path::PATH_SEPERATOR)
							{
								*sptr2++ = IO::Path::PATH_SEPERATOR;
							}
							sptr2 = Text::StrConcat(sptr2, sptr) - 4;
							sptr2 = Text::StrConcatC(sptr2, UTF8STRC(".mp4"));
							this->chkStatus = CS_MOVING;
							IO::FileUtil::MoveFile(CSTRZP(sbuff, sptrEnd), CSTRZP(sbuff2, sptr2), IO::FileUtil::FileExistAction::Overwrite, nullptr, bnt);
						}
						else
						{
							IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff));

							sptr2 = errPath->ConcatTo(sbuff2);
							if (sptr2[-1] != IO::Path::PATH_SEPERATOR)
							{
								*sptr2++ = IO::Path::PATH_SEPERATOR;
							}
							sptr2 = Text::StrConcat(sptr2, sptr);
							this->chkStatus = CS_MOVING;
							IO::FileUtil::MoveFile(CSTRZP(sbuff, sptrEnd), CSTRZP(sbuff2, sptr2), IO::FileUtil::FileExistAction::Fail, nullptr, bnt);
						}
					}
					this->chkStatus = CS_CHECKING;
				}
			}
			else if (Text::StrEndsWithICaseC(sptr, (UIntOS)(sptr2 - sptr), UTF8STRC(".RAR")))
			{
				if (Text::StrIndexOfC(sptr, (UIntOS)(sptr2 - sptr), UTF8STRC(".part")) != INVALID_INDEX)
				{

				}
				else
				{
					sptrEnd = sptr2;
					sptr2 = Text::StrConcatC(sbuff2, sbuff, (UIntOS)(sptrEnd - sbuff));
					sptr2 = Text::StrConcatC(sptr2, UTF8STRC(".part"));
					if (IO::Path::GetPathType(CSTRZP(sbuff2, sptr2)) == IO::Path::PathType::File)
					{
					}
					else
					{
						sptr2 = Text::StrConcatC(sbuff2, sbuff, (UIntOS)(sptrEnd - sbuff)) - 4;
						sptr2 = Text::StrConcatC(sptr2, UTF8STRC(".mp4"));
						this->chkStatus = CS_EXTRACTING;
						if (ExtractZIP(CSTRZP(sbuff, sptrEnd), CSTRZP(sbuff2, sptr2)))
						{
							this->chkStatus = CS_VALIDATING;
							if (VideoValid(CSTRZP(sbuff2, sptr2)))
							{
								IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff));
								Text::StrConcatC(sbuff, sbuff2, (UIntOS)(sptr2 - sbuff2));

								Int32 webType = 0;
								Int32 id = this->FileGetByName({sptr, (UIntOS)(sptrEnd - sptr)}, webType);
								if (id != 0 && webType != 0)
								{
									this->FileEnd(id, webType);
									if (this->fileEndHdlr)
									{
										this->fileEndHdlr(this->fileEndObj, id, webType);
									}
								}

								sptr2 = succPath->ConcatTo(sbuff2);
								if (sptr2[-1] != IO::Path::PATH_SEPERATOR)
								{
									*sptr2++ = IO::Path::PATH_SEPERATOR;
								}
								sptr2 = Text::StrConcatC(sptr2, sptr, (UIntOS)(sptrEnd - sptr)) - 4;
								sptr2 = Text::StrConcatC(sptr2, UTF8STRC(".mp4"));
								this->chkStatus = CS_MOVING;
								IO::FileUtil::MoveFile(CSTRZP(sbuff, sptrEnd), CSTRZP(sbuff2, sptr2), IO::FileUtil::FileExistAction::Overwrite, nullptr, bnt);
							}
							else
							{
								IO::Path::DeleteFile(Text::CStringZ::FromPtr(sbuff));

								sptr2 = errPath->ConcatTo(sbuff2);
								if (sptr2[-1] != IO::Path::PATH_SEPERATOR)
								{
									*sptr2++ = IO::Path::PATH_SEPERATOR;
								}
								sptr2 = Text::StrConcat(sptr2, sptr);
								this->chkStatus = CS_MOVING;
								IO::FileUtil::MoveFile(CSTRZP(sbuff, sptrEnd), CSTRZP(sbuff2, sptr2), IO::FileUtil::FileExistAction::Fail, nullptr, bnt);
							}
						}
						this->chkStatus = CS_CHECKING;
					}
				}
			}
		}
		IO::Path::FindFileClose(sess);
		if (downFound)
		{
			this->chkStatus = CS_DOWNLOADING;
		}
		else
		{
			this->chkStatus = CS_IDLE;
		}
	}
}

void __stdcall SSWR::DownloadMonitor::DownMonCore::CheckThread(NN<Sync::Thread> thread)
{
	NN<SSWR::DownloadMonitor::DownMonCore> me = thread->GetUserObj().GetNN<SSWR::DownloadMonitor::DownMonCore>();
	while (!thread->IsStopping())
	{
		me->ProcessDir(me->downPath, me->succPath, me->errPath);

		thread->Wait(10000);
	}
}

SSWR::DownloadMonitor::DownMonCore::DownMonCore() : thread(CheckThread, this, CSTR("DownMonCore")), checker(false)
{
	NEW_CLASSNN(this->sockf, Net::OSSocketFactory(true));
	NEW_CLASSNN(this->clif, Net::TCPClientFactory(this->sockf));
	this->ssl = Net::SSLEngineFactory::Create(this->clif, true);
	this->chkStatus = CS_IDLE;

	NEW_CLASSNN(this->parsers, Parser::FullParserList());
	
	this->downPath = Text::String::New(UTF8STRC("D:\\DownTemp"));
	this->succPath = Text::String::New(UTF8STRC("\\\\192.168.0.21\\disk4\\DownVideo\\ToCheck"));
	this->errPath = Text::String::New(UTF8STRC("D:\\DownTemp\\Err"));
	this->ytPath = Text::String::New(UTF8STRC("D:\\DownTemp\\Youtube"));
	this->ffmpegPath = Text::String::New(UTF8STRC("C:\\BDTools\\ffmpeg.exe"));
	this->firefoxPath = Text::String::New(UTF8STRC("C:\\Program Files\\Firefox Developer Edition\\firefox.exe"));
	this->listFile = Text::String::New(UTF8STRC("I:\\PROGS\\DownList2.txt"));
	NN<IO::ConfigFile> cfg;
	if (IO::IniFile::ParseProgConfig(0).SetTo(cfg))
	{
		NN<Text::String> s;
		if (cfg->GetValue(CSTR("DownPath")).SetTo(s))
		{
			this->downPath->Release();
			this->downPath = s->Clone();
		}
		if (cfg->GetValue(CSTR("SuccPath")).SetTo(s))
		{
			this->succPath->Release();
			this->succPath = s->Clone();
		}
		if (cfg->GetValue(CSTR("ErrPath")).SetTo(s))
		{
			this->errPath->Release();
			this->errPath = s->Clone();
		}
		if (cfg->GetValue(CSTR("YTPath")).SetTo(s))
		{
			this->ytPath->Release();
			this->ytPath = s->Clone();
		}
		if (cfg->GetValue(CSTR("FFMPEGPath")).SetTo(s))
		{
			this->ffmpegPath->Release();
			this->ffmpegPath = s->Clone();
		}
		if (cfg->GetValue(CSTR("FirefoxPath")).SetTo(s))
		{
			this->firefoxPath->Release();
			this->firefoxPath = s->Clone();
		}
		if (cfg->GetValue(CSTR("ListFile")).SetTo(s))
		{
			this->listFile->Release();
			this->listFile = s->Clone();
		}
		cfg.Delete();
	}
	this->thread.Start();
}

SSWR::DownloadMonitor::DownMonCore::~DownMonCore()
{
	this->thread.Stop();
	this->parsers.Delete();

	this->fileTypeMap.FreeAll(FileFree);
	this->ssl.Delete();
	this->clif.Delete();
	this->sockf.Delete();
}

Bool SSWR::DownloadMonitor::DownMonCore::IsError()
{
	return !this->thread.IsRunning();
}

NN<Net::SocketFactory> SSWR::DownloadMonitor::DownMonCore::GetSocketFactory()
{
	return this->sockf;
}

NN<Net::TCPClientFactory> SSWR::DownloadMonitor::DownMonCore::GetTCPClientFactory()
{
	return this->clif;
}

Optional<Net::SSLEngine> SSWR::DownloadMonitor::DownMonCore::GetSSLEngine()
{
	return this->ssl;
}

SSWR::DownloadMonitor::DownMonCore::CheckStatus SSWR::DownloadMonitor::DownMonCore::GetCurrStatus()
{
	return this->chkStatus;
}

void SSWR::DownloadMonitor::DownMonCore::SetFileEndHandler(FileEndHandler hdlr, void *userObj)
{
	this->fileEndObj = userObj;
	this->fileEndHdlr = hdlr;
}

NN<Text::String> SSWR::DownloadMonitor::DownMonCore::GetListFile()
{
	return this->listFile;
}

void SSWR::DownloadMonitor::DownMonCore::FileFree(NN<SSWR::DownloadMonitor::DownMonCore::FileInfo> file)
{
	file->dbName->Release();
	file->fileName->Release();
	file.Delete();
}

Bool SSWR::DownloadMonitor::DownMonCore::FileAdd(Int32 id, Int32 webType, NN<Text::String> dbName)
{
	NN<SSWR::DownloadMonitor::DownMonCore::FileInfo> file;
	Text::StringBuilderUTF8 sb;
	Sync::MutexUsage mutUsage(this->fileMut);
	if (this->fileTypeMap.Get((webType << 24) | id).SetTo(file))
	{
		return false;
	}

	NEW_CLASSNN(file, SSWR::DownloadMonitor::DownMonCore::FileInfo());
	file->id = id;
	file->webType = webType;
	file->dbName = dbName->Clone();
	Net::WebSite::WebSite48IdolControl::Title2DisplayName(dbName, sb);
	sb.AppendC(UTF8STRC(".mp4"));
	file->fileName = Text::String::New(sb.ToString(), sb.GetLength());
	file->status = FS_NORMAL;

	this->fileTypeMap.Put((file->webType << 24) | file->id, file);
	this->fileNameMap.PutNN(file->fileName, file);
	return true;
}

Optional<SSWR::DownloadMonitor::DownMonCore::FileInfo> SSWR::DownloadMonitor::DownMonCore::FileGet(Int32 id, Int32 webType, NN<Sync::MutexUsage> mutUsage)
{
	Optional<SSWR::DownloadMonitor::DownMonCore::FileInfo> file;
	NN<SSWR::DownloadMonitor::DownMonCore::FileInfo> nnfile;
	mutUsage->ReplaceMutex(this->fileMut);
	file = this->fileTypeMap.Get((webType << 24) | id);
	if (file.SetTo(nnfile))
	{
		mutUsage->ReplaceMutex(nnfile->mut);
	}
	return file;
}

Int32 SSWR::DownloadMonitor::DownMonCore::FileGetByName(Text::CStringNZ fileName, OutParam<Int32> webType)
{
	Int32 id = 0;
	NN<SSWR::DownloadMonitor::DownMonCore::FileInfo> file;
	Sync::MutexUsage mutUsage(this->fileMut);
	if (this->fileNameMap.GetC(fileName).SetTo(file))
	{
		id = file->id;
		webType.Set(file->webType);
	}
	return id;
}

Bool SSWR::DownloadMonitor::DownMonCore::FileEnd(Int32 id, Int32 webType)
{
	Bool ret = false;
	NN<SSWR::DownloadMonitor::DownMonCore::FileInfo> file;
	Sync::MutexUsage mutUsage(this->fileMut);
	if (this->fileTypeMap.Remove((webType << 24) | id).SetTo(file))
	{
		if (this->fileNameMap.GetNN(file->fileName) == file)
		{
			this->fileNameMap.RemoveNN(file->fileName);
		}
		this->FileFree(file);
		ret = true;
	}
	return ret;
}

Bool SSWR::DownloadMonitor::DownMonCore::FileStart(Int32 id, Int32 webType, Optional<ControlHandle> formHand)
{
	Bool ret = false;
	NN<SSWR::DownloadMonitor::DownMonCore::FileInfo> file;
	Sync::MutexUsage mutUsage(this->fileMut);
	if (this->fileTypeMap.Get((webType << 24) | id).SetTo(file))
	{
		UI::Clipboard::SetString(formHand, file->fileName->ToCString());
		Text::StringBuilderUTF8 sb;
		sb.AppendUTF8Char('"');
		sb.Append(this->firefoxPath);
		sb.AppendC(UTF8STRC("\" "));
//		sb.AppendC(UTF8STRC("-private-window "));
		if (file->webType == 1 || file->webType == 2 || file->webType == 3)
		{
			sb.AppendC(UTF8STRC("https://48idol.tv/archive/video/"));
		}
		else
		{
			sb.AppendC(UTF8STRC("https://48idol.tv/video/"));
		}
		sb.AppendI32(file->id);
		Manage::Process proc(sb.ToString());
		ret = true;
	}
	return ret;
}

Int32 SSWR::DownloadMonitor::DownMonCore::FileGetMaxId(Int32 webType)
{
	IntOS i = this->fileTypeMap.GetIndex((webType << 24) | 0xffffff);
	Int32 id = this->fileTypeMap.GetKey((UIntOS)(~i - 1));
	if ((id >> 24) == webType)
	{
		return id & 0xffffff;
	}
	else
	{
		return 0;
	}
}
