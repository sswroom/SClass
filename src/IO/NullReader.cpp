#include "Stdafx.h"
#include "IO/NullReader.h"

IO::NullReader::NullReader()
{
}

IO::NullReader::~NullReader()
{
}

void IO::NullReader::Close()
{
}

UnsafeArrayOpt<UTF8Char> IO::NullReader::ReadLine(UnsafeArray<UTF8Char> buff, UIntOS maxCharCnt)
{
	return nullptr;
}

Bool IO::NullReader::ReadLine(NN<Text::StringBuilderUTF8> sb, UIntOS maxCharCnt)
{
	return false;
}

UnsafeArray<UTF8Char> IO::NullReader::GetLastLineBreak(UnsafeArray<UTF8Char> buff)
{
	return buff;
}

Bool IO::NullReader::GetLastLineBreak(NN<Text::StringBuilderUTF8> sb)
{
	return false;
}

Bool IO::NullReader::IsLineBreak()
{
	return false;
}

Bool IO::NullReader::ReadToEnd(NN<Text::StringBuilderUTF8> sb)
{
	return false;
}
