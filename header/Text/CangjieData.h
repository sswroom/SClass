#ifndef _SM_TEXT_CANGJIEDATA
#define _SM_TEXT_CANGJIEDATA
#include "IO/ParsedObject.h"
#include "IO/StreamData.h"

namespace Text
{
	class CangjieData : public IO::ParsedObject
	{
	private:
		UIntOS usedCharCount;
		UnsafeArray<UInt8> cangjieData;

		static UTF32Char cangjieCodeMap[27];
	public:
		CangjieData(Text::CStringNN sourceName);
		CangjieData(NN<Text::String> sourceName);
		virtual ~CangjieData();

		virtual IO::ParserType GetParserType() const;
		Bool ImportStreamData(NN<IO::StreamData> fd, UInt64 ofst, UIntOS charCount);
		Bool ImportBuffer(UnsafeArray<UInt8> buff, UIntOS charCount);
		Bool MergeBuffer(UnsafeArray<UInt8> buff, UIntOS charCount);
		Bool MergeData(NN<Text::CangjieData> data);

		Bool GetChar(UInt32 charCode, UnsafeArray<UInt8> cangjieCode);
		Bool SetChar(UInt32 charCode, UnsafeArray<UInt8> cangjieCode);
		UIntOS GetUsedCharCount() const;
		Bool Validate() const;
		UnsafeArray<const UInt8> GetData() const;
		static UnsafeArray<UTF8Char> DisplayCangjie(UnsafeArray<UTF8Char> buff, UnsafeArray<const UInt8> cangjieCode);
		static Bool Display2Code(UnsafeArray<UInt8> cangjieCode, UnsafeArray<const UTF8Char> displayBuff);
	};
}
#endif
