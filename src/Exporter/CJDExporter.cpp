#include "Stdafx.h"
#include "Exporter/CJDExporter.h"
#include "Text/CangjieData.h"

Exporter::CJDExporter::CJDExporter()
{
}

Exporter::CJDExporter::~CJDExporter()
{
}

Int32 Exporter::CJDExporter::GetName()
{
	return *(Int32*)"CJDP";
}

IO::FileExporter::SupportType Exporter::CJDExporter::IsObjectSupported(NN<IO::ParsedObject> pobj)
{
	return (pobj->GetParserType() == IO::ParserType::CangjieData)?IO::FileExporter::SupportType::NormalStream:IO::FileExporter::SupportType::NotSupported;
}

Bool Exporter::CJDExporter::GetOutputName(UIntOS index, UnsafeArray<UTF8Char> nameBuff, UnsafeArray<UTF8Char> fileNameBuff)
{
	if (index == 0)
	{
		Text::StrConcatC(nameBuff, UTF8STRC("CJD file"));
		Text::StrConcatC(fileNameBuff, UTF8STRC("*.cjd"));
		return true;
	}
	return false;
}

Bool Exporter::CJDExporter::ExportFile(NN<IO::SeekableStream> stm, Text::CStringNN fileName, NN<IO::ParsedObject> pobj, Optional<ParamData> param)
{
	NN<Text::CangjieData> cjd;
	if (pobj->GetParserType() != IO::ParserType::CangjieData)
	{
		return false;
	}
	cjd = NN<Text::CangjieData>::ConvertFrom(pobj);
	UInt8 hdr[8];
	hdr[0] = 'S';
	hdr[1] = 'm';
	hdr[2] = 'C';
	hdr[3] = 'j';
	UIntOS usedCharCount = cjd->GetUsedCharCount();
	if (usedCharCount == 0)
		return false;
	WriteLUInt32(&hdr[4], (UInt32)usedCharCount);
	if (stm->WriteCont(hdr, 8) != 8)
		return false;
	return stm->WriteCont(cjd->GetData(), usedCharCount * 5) == usedCharCount * 5;
}
