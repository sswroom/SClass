#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "Media/AudioSource.h"
#include "Media/MediaFile.h"
#include "Exporter/WAVExporter.h"

Exporter::WAVExporter::WAVExporter()
{
	this->codePage = 65001;
}

Exporter::WAVExporter::~WAVExporter()
{
}

Int32 Exporter::WAVExporter::GetName()
{
	return *(Int32*)"WAVE";
}

IO::FileExporter::SupportType Exporter::WAVExporter::IsObjectSupported(NN<IO::ParsedObject> pobj)
{
	if (pobj->GetParserType() != IO::ParserType::MediaFile)
	{
		return IO::FileExporter::SupportType::NotSupported;
	}
	NN<Media::MediaFile> file = NN<Media::MediaFile>::ConvertFrom(pobj);
	if (file->GetStream(1, 0).NotNull())
		return IO::FileExporter::SupportType::NotSupported;
	NN<Media::MediaSource> stm;
	if (!file->GetStream(0, 0).SetTo(stm))
		return IO::FileExporter::SupportType::NotSupported;
	if (stm->GetMediaType() != Media::MEDIA_TYPE_AUDIO)
		return IO::FileExporter::SupportType::NotSupported;
	return IO::FileExporter::SupportType::NormalStream;
}

Bool Exporter::WAVExporter::GetOutputName(UIntOS index, UnsafeArray<UTF8Char> nameBuff, UnsafeArray<UTF8Char> fileNameBuff)
{
	if (index == 0)
	{
		Text::StrConcatC(nameBuff, UTF8STRC("WAV File"));
		Text::StrConcatC(fileNameBuff, UTF8STRC("*.wav"));
		return true;
	}
	return false;
}

void Exporter::WAVExporter::SetCodePage(UInt32 codePage)
{
	this->codePage = codePage;
}

Bool Exporter::WAVExporter::ExportFile(NN<IO::SeekableStream> stm, Text::CStringNN fileName, NN<IO::ParsedObject> pobj, Optional<ParamData> param)
{
	if (pobj->GetParserType() != IO::ParserType::MediaFile)
	{
		return false;
	}
	UnsafeArray<UInt8> buff;
	NN<Media::MediaFile> file = NN<Media::MediaFile>::ConvertFrom(pobj);
	if (file->GetStream(1, 0).NotNull())
		return false;
	NN<Media::MediaSource> src;
	if (!file->GetStream(0, 0).SetTo(src))
		return false;
	if (src->GetMediaType() != Media::MEDIA_TYPE_AUDIO)
		return false;

	NN<Media::AudioSource> audio = NN<Media::AudioSource>::ConvertFrom(src);
	Media::AudioFormat format;
	audio->GetFormat(format);
	UInt64 fileSize = 0;
	UInt64 headerSize = 0;
	UInt64 initPos = stm->GetPosition();
	buff = MemAllocArr(UInt8, 1048576);
	WriteNInt32(&buff[0], *(Int32*)"RIFF");
	WriteLUInt32(&buff[4], 0);
	WriteNInt32(&buff[8], *(Int32*)"WAVE");
	WriteNInt32(&buff[12], *(Int32*)"JUNK");
	WriteLUInt32(&buff[16], 28);
	MemClear(&buff[20], 28);
	WriteNInt32(&buff[48], *(Int32*)"fmt ");
	WriteLUInt32(&buff[52], 18 + format.extraSize);
	WriteLUInt16(&buff[56], (UInt16)format.formatId);
	WriteLUInt16(&buff[58], format.nChannels);
	WriteLUInt32(&buff[60], format.frequency);
	WriteLUInt32(&buff[64], format.bitRate >> 3);
	WriteLUInt16(&buff[68], format.align);
	WriteLUInt16(&buff[70], format.bitpersample);
	WriteLUInt16(&buff[72], format.extraSize);
	UnsafeArray<UInt8> extra;
	if (format.extraSize > 0 && format.extra.SetTo(extra))
	{
		headerSize = 82 + format.extraSize;
		MemCopyNO(&buff[74], &extra[0], format.extraSize);
		WriteNInt32(&buff[(UIntOS)(headerSize - 8)], *(Int32*)"data");
		WriteLInt32(&buff[(UIntOS)(headerSize - 4)], 0);
	}
	else
	{
		headerSize = 82;
		WriteNInt32(&buff[74], *(Int32*)"data");
		WriteLUInt32(&buff[78], 0);
	}
	stm->Write(Data::ByteArrayR(buff, (UIntOS)headerSize));
	fileSize = headerSize;
	UIntOS blockSize;
	NN<Sync::Event> evt;
	NEW_CLASSNN(evt, Sync::Event(true));
	if (audio->Start(evt, (UIntOS)(1048576 - headerSize)))
	{
		while ((blockSize = audio->ReadBlock(Data::ByteArray(&buff[(UIntOS)headerSize], (UIntOS)(1048576 - headerSize)))) > 0)
		{
			stm->Write(Data::ByteArrayR(&buff[(UIntOS)headerSize], blockSize));
			fileSize += blockSize;
		}
		audio->Stop();
	}
	evt.Delete();
	if (fileSize >= 0x100000000LL)
	{
		WriteNInt32(&buff[12], *(Int32*)"ds64");
		WriteLUInt64(&buff[20], fileSize - 8);
		WriteLUInt64(&buff[28], fileSize - headerSize);
		WriteLUInt64(&buff[36], 0);
		WriteLUInt32(&buff[44], 0);

		WriteLInt32(&buff[4], -1);
		WriteLInt32(&buff[(UIntOS)(headerSize - 4)], -1);

		WriteNInt32(&buff[0], *(Int32*)"RF64");
	}
	else
	{
		WriteLUInt32(&buff[4], (UInt32)(fileSize - 8));
		WriteLUInt32(&buff[(UIntOS)(headerSize - 4)], (UInt32)(fileSize - headerSize));
	}
	stm->SeekFromBeginning(initPos);
	stm->Write(Data::ByteArrayR(buff, (UIntOS)headerSize));
	MemFreeArr(buff);

	return true;
}
