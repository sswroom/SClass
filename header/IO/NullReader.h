#ifndef _SM_IO_NULLREADER
#define _SM_IO_NULLREADER
#include "IO/Reader.h"

namespace IO
{
	class NullReader : public IO::Reader
	{
	public:
		NullReader();
		virtual ~NullReader();

		virtual void Close();
		virtual UnsafeArrayOpt<UTF8Char> ReadLine(UnsafeArray<UTF8Char> buff, UIntOS maxCharCnt);
		virtual Bool ReadLine(NN<Text::StringBuilderUTF8> sb, UIntOS maxCharCnt);
		virtual UnsafeArray<UTF8Char> GetLastLineBreak(UnsafeArray<UTF8Char> buff);
		virtual Bool GetLastLineBreak(NN<Text::StringBuilderUTF8> sb);
		virtual Bool IsLineBreak();
		virtual Bool ReadToEnd(NN<Text::StringBuilderUTF8> sb);
	};
}
#endif
