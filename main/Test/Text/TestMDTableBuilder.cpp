#include "Stdafx.h"
#include "Core/Core.h"
#include "Text/Builder/MDTableBuilder.h"

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Text::StringBuilderUTF8 sb;
	Text::Builder::MDTableBuilder md(sb);
	Text::CStringNN headers[] = {CSTR("Path"), CSTR("Return Type"), CSTR("Name")};
	md.AppendHeader(Data::DataArray<Text::CStringNN>(headers, 3));
	if (!sb.ToCString().Equals(CSTR("| Path | Return Type | Name |\r\n| --- | --- | --- |\r\n")))
		return 1;
	Text::CStringNN row[] = {CSTR("/a|b\\c"), CSTR("List<A&B>"), CSTR("")};
	md.AppendRow(Data::DataArray<Text::CStringNN>(row, 3));
	Text::CStringNN row2[] = {CSTR("a\r\nb\rc\nd"), CSTR("`*_[]!~"), CSTR("\xE4\xB8\xAD")};
	md.AppendRow(Data::DataArray<Text::CStringNN>(row2, 3));
	if (!sb.ToCString().Equals(CSTR("| Path | Return Type | Name |\r\n| --- | --- | --- |\r\n"
		"| /a\\|b\\\\c | List&lt;A&amp;B&gt; |  |\r\n"
		"| a<br>b<br>c<br>d | \\`\\*\\_\\[\\]\\!\\~ | \xE4\xB8\xAD |\r\n")))
		return 1;

	sb.ClearStr();
	Text::CStringNN single[] = {CSTR("Header|Value")};
	md.AppendHeader(Data::DataArray<Text::CStringNN>(single, 1));
	single[0] = CSTR("Only cell");
	md.AppendRow(Data::DataArray<Text::CStringNN>(single, 1));
	if (!sb.ToCString().Equals(CSTR("| Header\\|Value |\r\n| --- |\r\n| Only cell |\r\n")))
		return 1;
	return 0;
}
