#include "Stdafx.h"
#include "Text/RIMEDictImporter.h"
#include "Text/CharUtil.h"
#include "Text/MyStringW.h"

static Bool RIMEMarker(Text::CStringNN line, Text::CStringNN marker)
{
	line = line.LTrim();
	if (!line.StartsWith(marker))
		return false;
	UIntOS i = marker.leng;
	while (i < line.leng && (line.v[i] == ' ' || line.v[i] == '\t')) i++;
	return i == line.leng || line.v[i] == '#';
}

static Bool RIMEColumn(Text::CStringNN name, UIntOS index, OutParam<UIntOS> textColumn, OutParam<UIntOS> codeColumn, Bool &hasText, Bool &hasCode)
{
	while (name.leng && (name.v[0] == ' ' || name.v[0] == '\t'))
	{
		name.v++;
		name.leng--;
	}
	while (name.leng && (name.v[name.leng - 1] == ' ' || name.v[name.leng - 1] == '\t'))
		name.leng--;
	if (name.leng >= 2 && ((name.v[0] == '"' && name.v[name.leng - 1] == '"') || (name.v[0] == '\'' && name.v[name.leng - 1] == '\'')))
	{
		name.v++;
		name.leng -= 2;
	}
	if (name.leng == 0)
		return false;
	if (name.Equals(CSTR("text")))
	{
		if (hasText) return false;
		hasText = true;
		textColumn.Set(index);
	}
	else if (name.Equals(CSTR("code")))
	{
		if (hasCode) return false;
		hasCode = true;
		codeColumn.Set(index);
	}
	return true;
}

Bool Text::RIMEDictImporter::MergeCangjie(NN<Text::CangjieData> data, Data::ByteArrayR buff, OutParam<UIntOS> imported, OutParam<UIntOS> skipped)
{
	imported.Set(0);
	skipped.Set(0);
	UIntOS size = buff.GetSize();
	UnsafeArray<const UInt8> bytes = buff.Arr();
	UIntOS pos = 0;
	if (size >= 3 && bytes[0] == 0xef && bytes[1] == 0xbb && bytes[2] == 0xbf)
		pos = 3;
	Bool header = false;
	Bool body = false;
	Bool columnsDeclared = false;
	Bool inColumns = false;
	Bool hasText = false;
	Bool hasCode = false;
	UIntOS textColumn = 0;
	UIntOS codeColumn = 1;
	UIntOS columnCount = 0;
	UIntOS importedCount = 0;
	UIntOS skippedCount = 0;
	Text::CangjieData staged(CSTR("RIME import"));
	while (pos < size)
	{
		UIntOS start = pos;
		while (pos < size && bytes[pos] != '\r' && bytes[pos] != '\n')
			pos++;
		Text::CStringNN line(bytes + start, pos - start);
		if (pos < size && bytes[pos++] == '\r' && pos < size && bytes[pos] == '\n')
			pos++;
		if (!body)
		{
			if (RIMEMarker(line, CSTR("---")))
			{
				if (header) return false;
				header = true;
				continue;
			}
			if (RIMEMarker(line, CSTR("...")))
			{
				if (!header || (columnsDeclared && (!hasText || !hasCode))) return false;
				body = true;
				continue;
			}
			if (!header)
				continue;
			if (line.StartsWith(UTF8STRC("columns:")))
			{
				if (columnsDeclared) return false;
				columnsDeclared = true;
				Text::CStringNN value = line.Substring(8).LTrim();
				if (value.leng == 0 || value.v[0] == '#')
				{
					inColumns = true;
				}
				else
				{
					UIntOS end = 0;
					while (end < value.leng && value.v[end] != '#') end++;
					while (end && (value.v[end - 1] == ' ' || value.v[end - 1] == '\t')) end--;
					if (end < 2 || value.v[0] != '[' || value.v[end - 1] != ']') return false;
					UIntOS itemStart = 1;
					UIntOS i = 1;
					while (i < end)
					{
						if (value.v[i] == ',' || i == end - 1)
						{
							if (!RIMEColumn(Text::CStringNN(value.v + itemStart, i - itemStart), columnCount++, textColumn, codeColumn, hasText, hasCode)) return false;
							itemStart = i + 1;
						}
						i++;
					}
				}
			}
			else if (inColumns)
			{
				Text::CStringNN item = line.LTrim();
				if (item.leng == 0 || item.v[0] == '#')
					continue;
				if (line.leng == item.leng)
				{
					inColumns = false;
				}
				else if (item.leng >= 2 && item.v[0] == '-' && (item.v[1] == ' ' || item.v[1] == '\t'))
				{
					item = item.Substring(2);
					UIntOS i = 0;
					while (i < item.leng && item.v[i] != '#') i++;
					if (!RIMEColumn(Text::CStringNN(item.v, i), columnCount++, textColumn, codeColumn, hasText, hasCode)) return false;
				}
				else
				{
					return false;
				}
			}
			continue;
		}
		Text::CStringNN trimmed = line.LTrim();
		if (trimmed.leng == 0 || trimmed.v[0] == '#')
			continue;
		Text::CStringNN text = CSTR("");
		Text::CStringNN code = CSTR("");
		UIntOS fieldStart = 0;
		UIntOS fieldIndex = 0;
		UIntOS i = 0;
		while (i <= line.leng)
		{
			if (i == line.leng || line.v[i] == '\t')
			{
				if (fieldIndex == textColumn) text = Text::CStringNN(line.v + fieldStart, i - fieldStart);
				if (fieldIndex == codeColumn) code = Text::CStringNN(line.v + fieldStart, i - fieldStart);
				fieldStart = i + 1;
				fieldIndex++;
			}
			i++;
		}
		UTF8Char charBuff[5] = {0, 0, 0, 0, 0};
		UInt8 codeBuff[5] = {0, 0, 0, 0, 0};
		Bool valid = text.leng > 0 && text.leng <= 4 && code.leng > 0 && code.leng <= 5;
		UTF32Char charCode = 0;
		if (valid)
		{
			MemCopyNO(charBuff, text.v.Ptr(), text.leng);
			valid = Text::CharUtil::UTF8CharValid(charBuff);
			if (valid)
			{
				UnsafeArray<const UTF8Char> charEnd = Text::StrReadChar(charBuff, charCode);
				UTF8Char encoded[5];
				UnsafeArray<UTF8Char> encodedEnd = Text::StrWriteChar(encoded, charCode);
				valid = charCode != 0 && charEnd == charBuff + text.leng && (UIntOS)(encodedEnd - encoded) == text.leng;
				i = 0;
				while (valid && i < text.leng)
				{
					if (encoded[i] != charBuff[i]) valid = false;
					i++;
				}
			}
		}
		i = 0;
		while (valid && i < code.leng)
		{
			UTF8Char c = code.v[i];
			if (c >= 'a' && c <= 'z') c = (UTF8Char)(c - 'a' + 'A');
			if (c < 'A' || c > 'Z') valid = false;
			else codeBuff[i] = c;
			i++;
		}
		if (valid)
		{
			UInt8 previousCode[5] = {0, 0, 0, 0, 0};
			staged.GetChar((UInt32)charCode, previousCode);
			if (codeBuff[0] != 'X' || previousCode[0] == 0 || previousCode[0] == 'X')
				staged.SetChar((UInt32)charCode, codeBuff);
			importedCount++;
		}
		else
		{
			skippedCount++;
		}
	}
	if (!body || importedCount == 0 || !data->MergeData(staged))
		return false;
	imported.Set(importedCount);
	skipped.Set(skippedCount);
	return true;
}
