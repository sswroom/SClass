#include "Stdafx.h"
#include "IO/NullWriter.h"
#include "Text/MyString.h"

IO::NullWriter::NullWriter()
{
}

IO::NullWriter::~NullWriter()
{
}

Bool IO::NullWriter::Write(Text::CStringZ str)
{
	return true;
}

Bool IO::NullWriter::WriteLine(Text::CStringZ str)
{
	return true;
}

Bool IO::NullWriter::WriteLine()
{
	return true;
}
