#include "Stdafx.h"
#include "MyMemory.h"
#include "Data/Compress/LZWDecStream.h"
#include "IO/BitReaderLSB.h"
#include "IO/BitReaderMSB.h"

#define DECBUFFSIZE 2048

void Data::Compress::LZWDecStream::ResetTable()
{
	this->currTableSize = ((UIntOS)1 << this->minCodeSize) + 2;
	this->currCodeSize = this->minCodeSize + 1;
	this->nextTableSize = ((UIntOS)1 << (this->currCodeSize));
	*(Int32*)&this->lzwTable[this->resetCode * 4] = 0;
	*(Int32*)&this->lzwTable[this->endCode * 4] = 0;

	UInt32 i = 0;
	UInt32 j = this->resetCode;
	while (i < j)
	{
#if IS_BYTEORDER_LE
		*(UInt32*)&this->lzwTable[i * 4] = i << 16;
#else
		*(UInt16*)&this->lzwTable[i * 4] = 0;
		*(UInt16*)&this->lzwTable[i * 4 + 2] = (UInt16)i;
#endif
		i++;
	}
	this->localCode = (UInt32)-1;
}

Data::Compress::LZWDecStream::LZWDecStream(NN<IO::Stream> stm, Bool lsb, UIntOS minCodeSize, UIntOS maxCodeSize, UIntOS codeSizeAdj) : IO::Stream(stm->GetSourceNameObj())
{
	this->tableSize = ((UIntOS)1 << maxCodeSize);
	this->lzwTable = MemAllocArr(UInt8, this->tableSize * 4);
	this->minCodeSize = minCodeSize;
	this->maxCodeSize = maxCodeSize;
	this->decBuff = MemAllocArr(UInt8, DECBUFFSIZE);
	this->decBuffSize = 0;
	this->codeSizeAdj = codeSizeAdj;
	this->resetCode = (UInt32)(1 << minCodeSize);
	this->endCode = this->resetCode + 1;
	if (lsb)
	{
		NEW_CLASSNN(this->reader, IO::BitReaderLSB(stm));
	}
	else
	{
		NEW_CLASSNN(this->reader, IO::BitReaderMSB(stm));
	}
	this->toRelease = true;
	this->error = false;
	this->ended = false;
	ResetTable();
}

Data::Compress::LZWDecStream::LZWDecStream(NN<IO::BitReader> reader, Bool toRelease, UIntOS minCodeSize, UIntOS maxCodeSize, UIntOS codeSizeAdj) : IO::Stream(CSTR("LZWStream"))
{
	this->tableSize = ((UIntOS)1 << maxCodeSize);
	this->lzwTable = MemAllocArr(UInt8, this->tableSize * 4);
	this->minCodeSize = minCodeSize;
	this->maxCodeSize = maxCodeSize;
	this->decBuff = MemAllocArr(UInt8, DECBUFFSIZE);
	this->decBuffSize = 0;
	this->codeSizeAdj = codeSizeAdj;
	this->resetCode = (UInt32)(1 << minCodeSize);
	this->endCode = this->resetCode + 1;
	this->reader = reader;
	this->toRelease = toRelease;
	this->error = false;
	this->ended = false;
	ResetTable();
}

Data::Compress::LZWDecStream::~LZWDecStream()
{
	MemFreeArr(this->decBuff);
	MemFreeArr(this->lzwTable);
	if (this->toRelease)
	{
		this->reader.Delete();
	}
}

Bool Data::Compress::LZWDecStream::IsDown() const
{
	return false;
}

UIntOS Data::Compress::LZWDecStream::Read(const Data::ByteArray &buff)
{
	UIntOS writeSize = 0;
	UInt32 code;
	Data::ByteArray myBuff = buff;
	if (this->error || this->ended)
		return 0;

	if (this->decBuffSize > 0)
	{
		if (this->decBuffSize >= myBuff.GetSize())
		{
			myBuff.CopyFrom(Data::ByteArrayR(this->decBuff, myBuff.GetSize()));
			this->decBuffSize -= myBuff.GetSize();
			if (this->decBuffSize > 0)
			{
				this->decBuff.CopyFromO(&this->decBuff[myBuff.GetSize()], this->decBuffSize);
			}
			return myBuff.GetSize();
		}
		else
		{
			myBuff.CopyFrom(Data::ByteArrayR(this->decBuff, this->decBuffSize));
			writeSize += this->decBuffSize;
			myBuff += this->decBuffSize;
			this->decBuffSize = 0;
		}
	}
	if (myBuff.GetSize() <= 0)
	{
		return writeSize;
	}
	while (reader->ReadBits(code, this->currCodeSize))
	{
		if (code == this->endCode)
		{
			this->ended = true;
			break;
		}
		else if (code == this->resetCode)
		{
			this->ResetTable();
		}
		else
		{
			if (code > this->currTableSize || (this->localCode == (UInt32)-1 && code >= this->resetCode))
			{
				printf("LZWDecStream: Invalid code %u\n", code);
				this->error = true;
				break;
				////////////////////////
			}
			else
			{
				if (this->localCode == (UInt32)-1)
				{
					*myBuff++ = (UInt8)code;
					this->localCode = code;
					writeSize++;
					if (myBuff.GetSize() <= 0)
					{
						return writeSize;
					}
				}
				else if (this->currTableSize >= this->nextTableSize)
				{
					this->error = true;
					break;
				}
				else
				{
					UIntOS codeSize = 1;
					UIntOS i;
					*(UInt16*)&this->lzwTable[this->currTableSize * 4] = (UInt16)this->localCode;
					this->localCode = code;
					while (code >= this->resetCode)
					{
						code = *(UInt16*)&this->lzwTable[code * 4];
						codeSize++;
					}
					this->lzwTable[this->currTableSize * 4 + 2] = (UInt8)code;
					this->currTableSize++;

					if (this->currTableSize >= this->nextTableSize - codeSizeAdj)
					{
						if (this->currCodeSize < this->maxCodeSize)
						{
							this->currCodeSize = this->currCodeSize + 1;
							this->nextTableSize = ((UIntOS)1 << this->currCodeSize);
						}
					}
	
					code = this->localCode;
					if (codeSize >= myBuff.GetSize())
					{
						i = codeSize - myBuff.GetSize();
						this->decBuffSize = i;
						while (i-- > 0)
						{
							this->decBuff[i] = this->lzwTable[code * 4 + 2];
							code = *(UInt16*)&this->lzwTable[code * 4];
						}
						i = myBuff.GetSize();
						while (i-- > 0)
						{
							myBuff[i] = this->lzwTable[code * 4 + 2];
							code = *(UInt16*)&this->lzwTable[code * 4];
						}
						writeSize += myBuff.GetSize();
						return writeSize;
					}
					else
					{
						writeSize += codeSize;
						i = codeSize;
						while (i-- > 0)
						{
							myBuff[i] = this->lzwTable[code * 4 + 2];
							code = *(UInt16*)&this->lzwTable[code * 4];
						}
						myBuff += codeSize;
					}
				}
			}
		}
	}
	return writeSize;
}

UIntOS Data::Compress::LZWDecStream::Write(Data::ByteArrayR buff)
{
	return 0;
}

Int32 Data::Compress::LZWDecStream::Flush()
{
	return 0;
}

void Data::Compress::LZWDecStream::Close()
{
}

Bool Data::Compress::LZWDecStream::Recover()
{
	return true;
}

IO::StreamType Data::Compress::LZWDecStream::GetStreamType() const
{
	return IO::StreamType::LZWDec;
}

Bool Data::Compress::LZWDecStream::IsError() const
{
	return this->error;
}

Bool Data::Compress::LZWDecStream::IsEnd() const
{
	return this->ended;
}
