#include "Stdafx.h"
#include "Core/Core.h"
#include "Exporter/CJDExporter.h"
#include "IO/MemoryReadingStream.h"
#include "IO/MemoryStream.h"
#include "Text/CangjieData.h"
#include "Text/RIMEDictImporter.h"

class FailingPayloadStream : public IO::MemoryStream
{
public:
	virtual UIntOS Write(Data::ByteArrayR buff)
	{
		if (this->GetPosition() >= 8)
			return 0;
		return IO::MemoryStream::Write(buff);
	}
};

static Bool CheckCode(NN<Text::CangjieData> data, UInt32 ch, Text::CStringNN expected)
{
	UInt8 code[6] = {0, 0, 0, 0, 0, 0};
	return data->GetChar(ch, code) && Text::CStringNN::FromPtr(code).Equals(expected);
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Text::CangjieData data(CSTR("test"));
	Exporter::CJDExporter exporter;
	IO::MemoryStream output;
	if (exporter.ExportFile(output, CSTR("test.cjd"), data, nullptr))
		return 1;
	UInt8 existing[5] = {'O', 'L', 'D', 0, 0};
	data.SetChar(0x4e00, existing);
	data.SetChar(0x4e01, existing);
	if (!exporter.ExportFile(output, CSTR("test.cjd"), data, nullptr) ||
		output.GetLength() != 8 + data.GetUsedCharCount() * 5 ||
		ReadLUInt32(&output.GetBuff()[4]) != data.GetUsedCharCount())
		return 1;
	IO::MemoryReadingStream readOnly(output.GetArray());
	FailingPayloadStream failingPayload;
	if (exporter.ExportFile(readOnly, CSTR("test.cjd"), data, nullptr) ||
		exporter.ExportFile(failingPayload, CSTR("test.cjd"), data, nullptr))
		return 1;
	Text::CStringNN sample = CSTR(
		"\xef\xbb\xbf# dictionary\r\n---\r\n"
		"columns:\r\n  - text\r\n  - code\r\n  - stem\r\n...\r\n"
		"  # comment\r\n"
		"\xe4\xb8\x80\ta\t1\r\n"
		"\xe4\xb8\x80\tbcdef\t2\r\n"
		"\xf0\xa0\x80\x80\tz\r\n"
		"\xe4\xb8\x80\xe4\xb8\x81\tabc\r\n"
		"\xe4\xb8\x89\tabcdef\r\n"
		"\xe4\xb8\x89\tab1\r\n"
		"\xed\xa0\x80\tabc\r\n");
	UIntOS imported;
	UIntOS skipped;
	if (!Text::RIMEDictImporter::MergeCangjie(data, Data::ByteArrayR(sample.v, sample.leng), imported, skipped) ||
		imported != 3 || skipped != 4 ||
		!CheckCode(data, 0x4e00, CSTR("BCDEF")) ||
		!CheckCode(data, 0x4e01, CSTR("OLD")) ||
		!CheckCode(data, 0x20000, CSTR("Z")))
		return 1;

	Text::CStringNN reordered = CSTR("--- # header\ncolumns: [code, text, weight] # fields\n... # entries\nq\t\xe4\xb8\x81\t10");
	if (!Text::RIMEDictImporter::MergeCangjie(data, Data::ByteArrayR(reordered.v, reordered.leng), imported, skipped) ||
		imported != 1 || skipped != 0 || !CheckCode(data, 0x4e01, CSTR("Q")))
		return 1;

	data.SetChar(0x4e14, existing);
	Text::CStringNN duplicates = CSTR("---\n...\n"
		"\xe4\xb8\x90\ta\n\xe4\xb8\x90\txb\n"
		"\xe4\xb8\x91\txa\n\xe4\xb8\x91\tb\n"
		"\xe4\xb8\x92\txa\n\xe4\xb8\x92\tXB\n"
		"\xe4\xb8\x93\ta\n\xe4\xb8\x93\tb\n"
		"\xe4\xb8\x95\tx\n"
		"\xe4\xb8\x94\txa\n");
	if (!Text::RIMEDictImporter::MergeCangjie(data, Data::ByteArrayR(duplicates.v, duplicates.leng), imported, skipped) ||
		imported != 10 || skipped != 0 ||
		!CheckCode(data, 0x4e10, CSTR("A")) ||
		!CheckCode(data, 0x4e11, CSTR("B")) ||
		!CheckCode(data, 0x4e12, CSTR("XB")) ||
		!CheckCode(data, 0x4e13, CSTR("B")) ||
		!CheckCode(data, 0x4e14, CSTR("XA")) ||
		!CheckCode(data, 0x4e15, CSTR("X")))
		return 1;

	Text::CStringNN invalid = CSTR("---\ncolumns:\n  - text\n...\n\xe4\xb8\x80\tx\n");
	if (Text::RIMEDictImporter::MergeCangjie(data, Data::ByteArrayR(invalid.v, invalid.leng), imported, skipped) ||
		!CheckCode(data, 0x4e00, CSTR("BCDEF")))
		return 1;
	Text::CStringNN noHeader = CSTR("\xe4\xb8\x80\tx\n");
	if (Text::RIMEDictImporter::MergeCangjie(data, Data::ByteArrayR(noHeader.v, noHeader.leng), imported, skipped) ||
		!CheckCode(data, 0x4e00, CSTR("BCDEF")))
		return 1;
	Text::CStringNN noUsable = CSTR("---\n...\n\xe4\xb8\x80\t123\n");
	if (Text::RIMEDictImporter::MergeCangjie(data, Data::ByteArrayR(noUsable.v, noUsable.leng), imported, skipped) ||
		!CheckCode(data, 0x4e00, CSTR("BCDEF")))
		return 1;
	return 0;
}
