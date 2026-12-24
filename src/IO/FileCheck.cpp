#include "Stdafx.h"
#include "MyMemory.h"
#include "Crypto/Hash/HashCreator.h"
#include "IO/ActiveStreamReader.h"
#include "IO/FileCheck.h"
#include "IO/FileStream.h"
#include "IO/Path.h"
#include "Text/MyString.h"

typedef struct
{
	NN<Crypto::Hash::HashAlgorithm> hash;
	UInt64 readSize;
	UInt64 fileSize;
	Optional<IO::ProgressHandler> progress;
} ReadSess;

Optional<IO::FileCheck> IO::FileCheck::CreateCheck(Text::CStringNN path, Crypto::Hash::HashType chkType, Optional<IO::ProgressHandler> progress, Bool skipError)
{
	UTF8Char sbuff[1024];
	UInt8 hashBuff[32];
	NN<Crypto::Hash::HashAlgorithm> hash;
	Optional<IO::FileCheck> fchk;
	NN<IO::FileCheck> nnfchk;
	IO::Path::PathType pt;
	UInt64 fileSize;
	ReadSess readSess;
	NN<IO::FileStream> fs;
	IO::ActiveStreamReader::BottleNeckType bnt;
	NN<IO::ProgressHandler> nnprogress;

	if (!Crypto::Hash::HashCreator::CreateHash(chkType).SetTo(hash))
	{
		return nullptr;
	}

	IO::ActiveStreamReader reader(CheckData, &readSess, 1048576);
	pt = IO::Path::GetPathType(path);
	if (pt == IO::Path::PathType::File)
	{
		NEW_CLASSNN(nnfchk, IO::FileCheck(path, chkType));
		fchk = nnfchk;
		NEW_CLASSNN(fs, IO::FileStream(path, IO::FileMode::ReadOnly, IO::FileShare::DenyWrite, IO::FileStream::BufferType::NoBuffer));
		if (fs->IsError())
		{
			nnfchk.Delete();
			fs.Delete();
			hash.Delete();
			return nullptr;
		}
		else
		{
			readSess.hash = hash;
			readSess.readSize = 0;
			readSess.progress = progress;
			fileSize = fs->GetLength();
			readSess.fileSize = fileSize;
			if (progress.SetTo(nnprogress))
			{
				nnprogress->ProgressStart(path, fileSize);
			}
			hash->Clear();
			reader.SetUserData(&readSess);
			reader.ReadStream(fs, bnt);
			if (fileSize == readSess.readSize)
			{
				UIntOS i = path.LastIndexOf(IO::Path::PATH_SEPERATOR);
				hash->GetValue(hashBuff);
				nnfchk->AddEntry(path.Substring(i + 1), hashBuff);
			}
			else if (!skipError)
			{
				fs.Delete();
				if (progress.SetTo(nnprogress))
				{
					nnprogress->ProgressEnd();
				}
				nnfchk.Delete();
				hash.Delete();
				return nullptr;
			}
			fs.Delete();
			if (progress.SetTo(nnprogress))
			{
				nnprogress->ProgressEnd();
			}
		}
	}
	else if (pt == IO::Path::PathType::Directory)
	{
		NEW_CLASSNN(nnfchk, IO::FileCheck(path, chkType));
		fchk = nnfchk;
		UIntOS i = (UIntOS)(path.ConcatTo(&sbuff[2]) - sbuff);
		sbuff[0] = '.';
		sbuff[1] = IO::Path::PATH_SEPERATOR;
		if (sbuff[i - 1] == IO::Path::PATH_SEPERATOR)
		{
			sbuff[i - 1] = 0;
			sbuff[i] = 0;
			i -= 1;
		}
		i = Text::StrLastIndexOfCharC(sbuff, i, IO::Path::PATH_SEPERATOR);
		if (i < 2)
		{
			if (CheckDir(reader, sbuff, &sbuff[i + 1], hash, nnfchk, progress, skipError))
			{
				fchk.Delete();
			}
		}
		else
		{
			if (CheckDir(reader, &sbuff[2], &sbuff[i + 1], hash, nnfchk, progress, skipError))
			{
				fchk.Delete();
			}
		}
		if (progress.SetTo(nnprogress))
		{
			nnprogress->ProgressEnd();
		}
	}
	else
	{
		fchk = nullptr;
	}
	hash.Delete();
	return fchk;
}

void __stdcall IO::FileCheck::CheckData(Data::ByteArrayR buff, AnyType userData)
{
	NN<ReadSess> sess = userData.GetNN<ReadSess>();
	sess->hash->Calc(buff.Arr(), buff.GetSize());
	sess->readSize += buff.GetSize();
	NN<IO::ProgressHandler> progress;
	if (sess->progress.SetTo(progress))
	{
		progress->ProgressUpdate(sess->readSize, sess->fileSize);
	}
}

Bool IO::FileCheck::CheckDir(NN<IO::ActiveStreamReader> reader, UnsafeArray<UTF8Char> fullPath, UnsafeArray<UTF8Char> hashPath, NN<Crypto::Hash::HashAlgorithm> hash, NN<IO::FileCheck> fchk, Optional<IO::ProgressHandler> progress, Bool skipError)
{
	UnsafeArray<UTF8Char> sptr = &hashPath[Text::StrCharCnt(hashPath)];
	UnsafeArray<UTF8Char> sptr2;
	NN<IO::Path::FindFileSession> sess;
	IO::Path::PathType pt;
	NN<IO::FileStream> fs;
	ReadSess readSess;
	UInt64 fileSize;
	UInt8 hashBuff[32];
	IO::ActiveStreamReader::BottleNeckType bnt;
	NN<IO::ProgressHandler> nnprogress;

	*sptr++ = IO::Path::PATH_SEPERATOR;
	sptr2 = Text::StrConcatC(sptr, IO::Path::ALL_FILES, IO::Path::ALL_FILES_LEN);
	if (IO::Path::FindFile(CSTRZP(fullPath, sptr2)).SetTo(sess))
	{
		while (IO::Path::FindNextFile(sptr, sess, 0, pt, 0).SetTo(sptr2))
		{
			if (pt == IO::Path::PathType::Directory)
			{
				if (sptr[0] == '.')
				{
				}
				else
				{
					if (CheckDir(reader, fullPath, hashPath, hash, fchk, progress, skipError))
					{
						IO::Path::FindFileClose(sess);
						return true;
					}
				}
			}
			else if (pt == IO::Path::PathType::File)
			{
				NEW_CLASSNN(fs, IO::FileStream({fullPath, (UIntOS)(sptr2 - fullPath)}, IO::FileMode::ReadOnly, IO::FileShare::DenyWrite, IO::FileStream::BufferType::NoBuffer));
				if (fs->IsError())
				{
					fs.Delete();
					if (!skipError)
					{
						IO::Path::FindFileClose(sess);
						return true;
					}
				}
				else
				{
					readSess.hash = hash;
					readSess.readSize = 0;
					readSess.progress = progress;
					fileSize = fs->GetLength();
					readSess.fileSize = fileSize;
					if (progress.SetTo(nnprogress))
					{
						nnprogress->ProgressStart(CSTRZP(hashPath, sptr2), fileSize);
					}
					hash->Clear();
					reader->SetUserData(&readSess);
					reader->ReadStream(fs, bnt);
					if (fileSize == readSess.readSize)
					{
						hash->GetValue(hashBuff);
						fchk->AddEntry(CSTRZP(hashPath, sptr2), hashBuff);
					}
					else if (!skipError)
					{
						fs.Delete();
						IO::Path::FindFileClose(sess);
						return true;
					}
					fs.Delete();
				}
			}
			else
			{
				IO::Path::FindFileClose(sess);
				return true;
			}
		}

		IO::Path::FindFileClose(sess);
	}
	return false;
}

IO::FileCheck::FileCheck(NN<Text::String> name, Crypto::Hash::HashType chkType) : IO::ParsedObject(name)
{
	this->chkType = chkType;
	NN<Crypto::Hash::HashAlgorithm> hash;
	if (!Crypto::Hash::HashCreator::CreateHash(chkType).SetTo(hash))
	{
		this->hashSize = 4;
		this->chkType = Crypto::Hash::HashType::CRC32;
		this->hashSize = 0;
	}
	else
	{
		this->hashSize = hash->GetResultSize();
		hash.Delete();
	}
	this->chkCapacity = 40;
	this->chkValues = MemAllocArr(UInt8, this->hashSize * this->chkCapacity);
}

IO::FileCheck::FileCheck(Text::CStringNN name, Crypto::Hash::HashType chkType) : IO::ParsedObject(name)
{
	this->chkType = chkType;
	NN<Crypto::Hash::HashAlgorithm> hash;
	if (!Crypto::Hash::HashCreator::CreateHash(chkType).SetTo(hash))
	{
		this->hashSize = 4;
		this->chkType = Crypto::Hash::HashType::CRC32;
		this->hashSize = 0;
	}
	else
	{
		this->hashSize = hash->GetResultSize();
		hash.Delete();
	}
	this->chkCapacity = 40;
	this->chkValues = MemAllocArr(UInt8, this->hashSize * this->chkCapacity);
}

IO::FileCheck::~FileCheck()
{
	this->fileNames.FreeAll();
	MemFreeArr(this->chkValues);
}

UIntOS IO::FileCheck::GetHashSize() const
{
	return this->hashSize;
}

Crypto::Hash::HashType IO::FileCheck::GetCheckType() const
{
	return this->chkType;
}

UIntOS IO::FileCheck::GetCount() const
{
	return this->fileNames.GetCount();
}

Optional<Text::String> IO::FileCheck::GetEntryName(UIntOS index) const
{
	return this->fileNames.GetItem(index);
}

Bool IO::FileCheck::GetEntryHash(UIntOS index, UnsafeArray<UInt8> hashVal) const
{
	if (index >= this->fileNames.GetCount())
		return false;
	MemCopyNO(hashVal.Ptr(), &this->chkValues[index * this->hashSize], this->hashSize);
	return true;
}

void IO::FileCheck::AddEntry(Text::CStringNN fileName, UnsafeArray<UInt8> hashVal)
{
	UIntOS index = this->fileNames.Add(Text::String::New(fileName));
	if (index >= this->chkCapacity)
	{
		this->chkCapacity = this->chkCapacity << 1;
		UnsafeArray<UInt8> newVals = MemAllocArr(UInt8, this->chkCapacity * this->hashSize);
		MemCopyNO(newVals.Ptr(), this->chkValues.Ptr(), index * this->hashSize);
		MemFreeArr(this->chkValues);
		this->chkValues = newVals;
	}
	MemCopyNO(&this->chkValues[index * this->hashSize], hashVal.Ptr(), this->hashSize);
}

Bool IO::FileCheck::CheckEntryHash(UIntOS index, UnsafeArray<UInt8> hashVal, Optional<IO::ProgressHandler> progress, Optional<IO::Writer> verboseWriter) const
{
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UTF8Char> sptrEnd;
	UIntOS i;
	NN<Crypto::Hash::HashAlgorithm> hash;
	NN<IO::Writer> writer;
	NN<IO::ProgressHandler> nnprogress;

	NN<Text::String> fileName;
	if (!this->fileNames.GetItem(index).SetTo(fileName))
	{
		if (verboseWriter.SetTo(writer))
			writer->WriteLine(CSTR("Unknown file name"));
		return false;
	}
	if (verboseWriter.SetTo(writer))
	{
		writer->Write(CSTR("Checking file: "));
		writer->WriteLine(fileName->ToCString());
	}
	sptr = this->sourceName->ConcatTo(sbuff);
	i = Text::StrLastIndexOfCharC(sbuff, (UIntOS)(sptr - sbuff), IO::Path::PATH_SEPERATOR);
	if (i == INVALID_INDEX)
	{
		sptr = sbuff;
		*sptr++ = '.';
		*sptr++ = IO::Path::PATH_SEPERATOR;
	}
	else
	{
		sptr = &sbuff[i + 1];
	}
	if (fileName->v[0] == '/' || fileName->v[0] == '\\')
	{
		sptrEnd = fileName->Substring(1).ConcatTo(sptr);
	}
	else
	{
		sptrEnd = fileName->ConcatTo(sptr);
	}
	if (IO::Path::PATH_SEPERATOR == '/')
	{
		Text::StrReplace(sptr, '\\', '/');
	}
	else
	{
		Text::StrReplace(sptr, '/', '\\');
	}
	if (!Crypto::Hash::HashCreator::CreateHash(this->chkType).SetTo(hash))
	{
		if (verboseWriter.SetTo(writer))
			writer->WriteLine(CSTR("Error in creating hash calculator"));
		return false;
	}

	IO::FileStream fs(CSTRZP(sbuff, sptrEnd), IO::FileMode::ReadOnly, IO::FileShare::DenyWrite, IO::FileStream::BufferType::NoBuffer);
	if (fs.IsError())
	{
		if (verboseWriter.SetTo(writer))
		{
			writer->Write(CSTR("Error in opening file: "));
			writer->WriteLine(CSTRZP(sbuff, sptrEnd));
		}
		hash.Delete();
		return false;
	}
	else
	{
		Bool ret = false;
		ReadSess readSess;
		UInt64 fileSize;
		IO::ActiveStreamReader::BottleNeckType bnt;
		readSess.hash = hash;
		readSess.readSize = 0;
		readSess.progress = progress;
		fileSize = fs.GetLength();
		readSess.fileSize = fileSize;
		if (progress.SetTo(nnprogress))
		{
			nnprogress->ProgressStart(CSTRZP(sbuff, sptrEnd), fileSize);
		}
		hash->Clear();
		IO::ActiveStreamReader reader(CheckData, &readSess, 1048576);
		reader.ReadStream(fs, bnt);
		if (fileSize == readSess.readSize)
		{
			hash->GetValue(hashVal);
			ret = true;
		}
		else
		{
			if (verboseWriter.SetTo(writer))
			{
				writer->Write(CSTR("Error in reading file: "));
				writer->WriteLine(CSTRZP(sbuff, sptrEnd));
			}
		}
		hash.Delete();
		return ret;
	}
}

Bool IO::FileCheck::MergeFrom(NN<FileCheck> chk)
{
	if (this->chkType != chk->chkType)
		return false;
	NN<Text::String> s;
	UInt8 val[64];
	UIntOS i = 0;
	UIntOS j = chk->GetCount();
	while (i < j)
	{
		if (chk->GetEntryName(i).SetTo(s) && chk->GetEntryHash(i, val))
		{
			this->AddEntry(s->ToCString(), val);
		}
		i++;
	}
	return true;
}

IO::ParserType IO::FileCheck::GetParserType() const
{
	return IO::ParserType::FileCheck;
}
