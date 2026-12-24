#include "Stdafx.h"
#include "Text/Builder/MDTableBuilder.h"

void Text::Builder::MDTableBuilder::AppendCell(NN<Text::StringBuilderUTF8> sb, Text::CStringNN value)
{
	UIntOS i = 0;
	while (i < value.leng)
	{
		UTF8Char c = value.v[i++];
		switch (c)
		{
		case '&':
			sb->Append(CSTR("&amp;"));
			break;
		case '<':
			sb->Append(CSTR("&lt;"));
			break;
		case '>':
			sb->Append(CSTR("&gt;"));
			break;
		case '\\':
		case '`':
		case '*':
		case '_':
		case '[':
		case ']':
		case '!':
		case '|':
		case '~':
			sb->AppendUTF8Char('\\');
			sb->AppendUTF8Char(c);
			break;
		case '\r':
			if (i < value.leng && value.v[i] == '\n')
				i++;
			sb->Append(CSTR("<br>"));
			break;
		case '\n':
			sb->Append(CSTR("<br>"));
			break;
		default:
			sb->AppendUTF8Char(c);
			break;
		}
	}
}

Text::Builder::MDTableBuilder::MDTableBuilder(NN<Text::StringBuilderUTF8> sb)
{
	this->sb = sb;
}

void Text::Builder::MDTableBuilder::AppendHeader(Data::DataArray<Text::CStringNN> columns)
{
	this->AppendRow(columns);
	this->sb->AppendUTF8Char('|');
	UIntOS i = 0;
	while (i < columns.GetCount())
	{
		this->sb->Append(CSTR(" --- |"));
		i++;
	}
	this->sb->Append(CSTR("\r\n"));
}

void Text::Builder::MDTableBuilder::AppendRow(Data::DataArray<Text::CStringNN> columns)
{
	this->sb->AppendUTF8Char('|');
	UIntOS i = 0;
	while (i < columns.GetCount())
	{
		this->sb->AppendUTF8Char(' ');
		AppendCell(this->sb, columns[i]);
		this->sb->Append(CSTR(" |"));
		i++;
	}
	this->sb->Append(CSTR("\r\n"));
}
