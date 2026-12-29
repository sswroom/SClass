#include "Stdafx.h"
#include "Core/Core.h"
#include "IO/CSVTableWriter.h"
#include "IO/MemoryStream.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	IO::MemoryStream stm;
	const UTF8Char value[] = {'a', '"', 'b', 'X', 0};
	{
		IO::CSVTableWriter writer(stm);
		writer.NextColStr(Text::CStringNZ(value, 3));
		writer.NextColStr(Text::CStringNZ(value, 0));
		writer.NextColStr(CSTR("end"));
		writer.EndWrite();
	}
	if (!stm.ToCString().Equals(CSTR("\"a\"\"b\",\"\",\"end\"")))
		return 1;
	return 0;
}
