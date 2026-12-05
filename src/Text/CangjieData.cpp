#include "Stdafx.h"
#include "Text/CangjieData.h"
#include "Text/MyStringW.h"

UTF32Char Text::CangjieData::cangjieCodeMap[27] = {
	0x65E5, 0x6708, 0x91D1, 0x6728, 0x6C34, 0x706B, 0x571F, 0x7AF9, 0x6208, 0x5341,
	0x5927, 0x7AF9, 0x4E00, 0x5F13, 0x4EBA, 0x5FC3, 0x624B, 0x53E3, 0x5C38, 0x5EFF,
	0x5C71, 0x5973, 0x7530, 0x96E3, 0x535C, 0x005A, 0
};

Text::CangjieData::CangjieData(Text::CStringNN sourceName) : IO::ParsedObject(sourceName)
{
	this->usedCharCount = 0;
	this->cangjieData = MemAllocArr(UInt8, 0x110000 * 5);
	MemClear(&this->cangjieData[0], 0x110000 * 5);
}

Text::CangjieData::CangjieData(NN<Text::String> sourceName) : IO::ParsedObject(sourceName)
{
	this->usedCharCount = 0;
	this->cangjieData = MemAllocArr(UInt8, 0x110000 * 5);
	MemClear(&this->cangjieData[0], 0x110000 * 5);
}

Text::CangjieData::~CangjieData()
{
	MemFreeArr(this->cangjieData);
}

IO::ParserType Text::CangjieData::GetParserType() const
{
	return IO::ParserType::CangjieData;
}

Bool Text::CangjieData::ImportStreamData(NN<IO::StreamData> fd, UInt64 ofst, UIntOS charCount)
{
	if (fd->GetDataSize() < ofst + charCount * 5 || charCount == 0 || charCount > 0x110000)
		return false;
	fd->GetRealData(ofst, charCount * 5, Data::ByteArray(this->cangjieData, charCount * 5));
	if (charCount > this->usedCharCount)
		this->usedCharCount = charCount;
	return true;
}

Bool Text::CangjieData::ImportBuffer(UnsafeArray<UInt8> buff, UIntOS charCount)
{
	if (charCount == 0 || charCount > 0x110000)
		return false;
	MemCopyNO(&this->cangjieData[0], &buff[0], charCount * 5);
	if (charCount > this->usedCharCount)
		this->usedCharCount = charCount;
	return true;
}

Bool Text::CangjieData::MergeBuffer(UnsafeArray<UInt8> buff, UIntOS charCount)
{
	if (charCount == 0 || charCount > 0x110000)
		return false;
	UnsafeArray<UInt8> destData = this->cangjieData;
	UIntOS i = 0;
	while (i < charCount)
	{
		if (buff[0])
		{
			MemCopyNO(&destData[0], &buff[0], 5);
		}
		i++;
		buff += 5;
		destData += 5;
	}
	if (charCount > this->usedCharCount)
		this->usedCharCount = charCount;
	return true;
}

Bool Text::CangjieData::MergeData(NN<Text::CangjieData> data)
{
	return this->MergeBuffer(data->cangjieData, data->usedCharCount);
}

Bool Text::CangjieData::GetChar(UInt32 charCode, UnsafeArray<UInt8> cangjieCode)
{
	if (charCode >= this->usedCharCount)
		return false;
	MemCopyNO(&cangjieCode[0], &this->cangjieData[charCode * 5], 5);
	return true;
}

Bool Text::CangjieData::SetChar(UInt32 charCode, UnsafeArray<UInt8> cangjieCode)
{
	if (charCode >= 0x110000)
		return false;
	MemCopyNO(&this->cangjieData[charCode * 5], &cangjieCode[0], 5);
	if (cangjieCode[0])
	{
		if (charCode >= this->usedCharCount)
			this->usedCharCount = charCode + 1;
	}
	else
	{
		if (charCode == this->usedCharCount - 1)
		{
			while (this->usedCharCount > 0 && this->cangjieData[(this->usedCharCount - 1) * 5] == 0)
				this->usedCharCount--;
		}
	}
	return true;
}

UIntOS Text::CangjieData::GetUsedCharCount() const
{
	return this->usedCharCount;
}

Bool Text::CangjieData::Validate() const
{
	UIntOS i = 0;
	UIntOS j;
	while (i < this->usedCharCount)
	{
		j = 0;
		while (j < 5)
		{
			if (this->cangjieData[i * 5 + j] == 0)
				break;
			if (this->cangjieData[i * 5 + j] < 'A' || this->cangjieData[i * 5 + j] > 'Z')
				return false;
			j++;
		}
		i++;
	}
	return true;
}

UnsafeArray<const UInt8> Text::CangjieData::GetData() const
{
	return this->cangjieData;
}

UnsafeArray<UTF8Char> Text::CangjieData::DisplayCangjie(UnsafeArray<UTF8Char> buff, UnsafeArray<const UInt8> cangjieCode)
{
	UIntOS i = 0;
	while (i < 5 && cangjieCode[i])
	{
		if (cangjieCode[i] >= 'A' && cangjieCode[i] <= 'Z')
		{
			buff = Text::StrWriteChar(buff, (UTF32Char)cangjieCodeMap[cangjieCode[i] - 'A']);
		}
		i++;
	}
	*buff = 0;
	return buff;
}

Bool Text::CangjieData::Display2Code(UnsafeArray<UInt8> cangjieCode, UnsafeArray<const UTF8Char> displayBuff)
{
	UIntOS codeCnt = 0;
	UIntOS i;
	UTF32Char c;
	while (true)
	{
		displayBuff = Text::StrReadChar(displayBuff, c);
		if (c == 0)
		{
			if (codeCnt < 5)
			{
				*cangjieCode = 0;
			}
			return true;
		}
		if (codeCnt >= 5)
			return false;
		i = Text::StrIndexOfCharW(cangjieCodeMap, c);
		if (i == INVALID_INDEX)
			return false;
		*cangjieCode = (UInt8)('A' + i);
		cangjieCode++;
		codeCnt++;
	}
}
