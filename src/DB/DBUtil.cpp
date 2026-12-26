#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "DB/ColDef.h"
#include "DB/DBUtil.h"
#include "IO/MemoryStream.h"
#include "Math/Math_C.h"
#include "Math/WKBWriter.h"
#include "Math/WKTWriter.h"
#include "Math/CSys/CoordinateSystemManager.h"
#include "Math/Geometry/Point.h"
#include "Text/CharUtil.h"
#include "Text/MyString.h"
#include "Text/MyStringFloat.h"
#include "Text/MyStringW.h"
#include "Text/StringBuilderUTF8.h"
#include "Text/StringTool.h"

UnsafeArray<UTF8Char> DB::DBUtil::SDBStr(UnsafeArray<UTF8Char> sqlstr, Text::CStringNZ str, SQLType sqlType)
{
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<const UTF8Char> val = str.v;
	UIntOS valLeng = str.leng;
	UTF8Char c;
	if (sqlType == DB::SQLType::MySQL)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\\')
			{
				*sptr++ = '\\';
				*sptr++ = '\\';
			}
			else if (c == '\'')
			{
				*sptr++ = '\\';
				*sptr++ = '\'';
			}
			else if (c == '\"')
			{
				*sptr++ = '\\';
				*sptr++ = '"';
			}
			else if (c == '\r')
			{
				*sptr++ = '\\';
				*sptr++ = 'r';
			}
			else if (c == '\n')
			{
				*sptr++ = '\\';
				*sptr++ = 'n';
			}
			else if (c == '\t')
			{
				*sptr++ = '\\';
				*sptr++ = 't';
			}
			else if (c == '\b')
			{
				*sptr++ = '\\';
				*sptr++ = 'b';
			}
			else if (c == '\0')
			{
				*sptr++ = '\\';
				*sptr++ = '0';
			}
			else if (c == 26)
			{
				*sptr++ = '\\';
				*sptr++ = 'Z';
			}
			else if ((c & 0x80) == 0)
			{
				*sptr++ = c;
			}
			else if ((c & 0xe0) == 0xc0 && valLeng > 0)
			{
				*sptr++ = c;
				*sptr++ = *val++;
				valLeng--;
			}
			else if ((c & 0xf0) == 0xe0 && valLeng > 1)
			{
				*sptr++ = c;
				*sptr++ = *val++;
				*sptr++ = *val++;
				valLeng -= 2;
			}
			else if ((c & 0xf8) == 0xf0 && valLeng > 2)
			{
				*sptr++ = '?';
				val += 3;
				valLeng -= 3;
			}
			else if ((c & 0xfc) == 0xf8 && valLeng > 3)
			{
				*sptr++ = '?';
				val += 4;
				valLeng -= 4;
			}
			else if ((c & 0xfe) == 0xfc && valLeng > 4)
			{
				*sptr++ = '?';
				val += 5;
				valLeng -= 5;
			}
			else
			{
				*sptr++ = '?';
			}
		}
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::MySQLU8MB4)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\\')
			{
				*sptr++ = '\\';
				*sptr++ = '\\';
			}
			else if (c == '\'')
			{
				*sptr++ = '\\';
				*sptr++ = '\'';
			}
			else if (c == '\"')
			{
				*sptr++ = '\\';
				*sptr++ = '"';
			}
			else if (c == '\r')
			{
				*sptr++ = '\\';
				*sptr++ = 'r';
			}
			else if (c == '\n')
			{
				*sptr++ = '\\';
				*sptr++ = 'n';
			}
			else if (c == '\t')
			{
				*sptr++ = '\\';
				*sptr++ = 't';
			}
			else if (c == '\b')
			{
				*sptr++ = '\\';
				*sptr++ = 'b';
			}
			else if (c == '\0')
			{
				*sptr++ = '\\';
				*sptr++ = '0';
			}
			else if (c == 26)
			{
				*sptr++ = '\\';
				*sptr++ = 'Z';
			}
			else if ((c & 0x80) == 0)
			{
				*sptr++ = c;
			}
			else if ((c & 0xe0) == 0xc0 && valLeng > 0)
			{
				*sptr++ = c;
				*sptr++ = *val++;
				valLeng--;
			}
			else if ((c & 0xf0) == 0xe0 && valLeng > 1)
			{
				*sptr++ = c;
				*sptr++ = *val++;
				*sptr++ = *val++;
				valLeng -= 2;
			}
			else if ((c & 0xf8) == 0xf0 && valLeng > 2)
			{
				*sptr++ = c;
				*sptr++ = *val++;
				*sptr++ = *val++;
				*sptr++ = *val++;
				valLeng -= 3;
			}
			else if ((c & 0xfc) == 0xf8 && valLeng > 3)
			{
				*sptr++ = '?';
				val += 4;
				valLeng -= 4;
			}
			else if ((c & 0xfe) == 0xfc && valLeng > 4)
			{
				*sptr++ = '?';
				val += 5;
				valLeng -= 5;
			}
			else
			{
				*sptr++ = '?';
			}
		}
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::SQLite)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\'')
			{
				*sptr++ = '\'';
				*sptr++ = '\'';
			}
			else if (c == '\0')
			{
				*sptr++ = '?';
			}
			else if ((c & 0x80) == 0)
			{
				*sptr++ = c;
			}
			else
			{
				if ((c & 0xe0) == 0xc0 && valLeng > 0)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					valLeng--;
				}
				else if ((c & 0xf0) == 0xe0 && valLeng > 1)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 2;
				}
				else if ((c & 0xf8) == 0xf0 && valLeng > 2)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 3;
				}
				else if ((c & 0xfc) == 0xf8 && valLeng > 3)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 4;
				}
				else if ((c & 0xfe) == 0xfc && valLeng > 4)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 5;
				}
				else
				{
					*sptr++ = '?';
				}
			}
		}
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::MSSQL)
	{
		sptr = sqlstr;
		*sptr++ = 'N';
		*sptr++ = '\'';
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\'')
			{
				*sptr++ = '\'';
				*sptr++ = '\'';
			}
			else if (c == '\0')
			{
				*sptr++ = '?';
			}
			else if ((c & 0x80) == 0)
			{
				*sptr++ = c;
			}
			else
			{
				if ((c & 0xe0) == 0xc0 && valLeng > 0)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					valLeng--;
				}
				else if ((c & 0xf0) == 0xe0 && valLeng > 1)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 2;
				}
				else if ((c & 0xf8) == 0xf0 && valLeng > 2)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 3;
				}
				else if ((c & 0xfc) == 0xf8 && valLeng > 3)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 4;
				}
				else if ((c & 0xfe) == 0xfc && valLeng > 4)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 5;
				}
				else
				{
					*sptr++ = '?';
				}
			}
		}
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::Access)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\'')
			{
				*sptr++ = '\'';
				*sptr++ = '\'';
			}
			else if (c == '\0')
			{
				*sptr++ = '?';
			}
			else if ((c & 0x80) == 0)
			{
				*sptr++ = c;
			}
			else
			{
				if ((c & 0xe0) == 0xc0 && valLeng > 0)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					valLeng--;
				}
				else if ((c & 0xf0) == 0xe0 && valLeng > 1)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 2;
				}
				else if ((c & 0xf8) == 0xf0 && valLeng > 2)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 3;
				}
				else if ((c & 0xfc) == 0xf8 && valLeng > 3)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 4;
				}
				else if ((c & 0xfe) == 0xfc && valLeng > 4)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 5;
				}
				else
				{
					*sptr++ = '?';
				}
			}
		}
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::PostgreSQL)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\'')
			{
				*sptr++ = '\'';
				*sptr++ = '\'';
			}
			else if (c == '\0')
			{
				*sptr++ = '?';
			}
			else if ((c & 0x80) == 0)
			{
				*sptr++ = c;
			}
			else
			{
				if ((c & 0xe0) == 0xc0 && valLeng > 0)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					valLeng--;
				}
				else if ((c & 0xf0) == 0xe0 && valLeng > 1)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 2;
				}
				else if ((c & 0xf8) == 0xf0 && valLeng > 2)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 3;
				}
				else if ((c & 0xfc) == 0xf8 && valLeng > 3)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 4;
				}
				else if ((c & 0xfe) == 0xfc && valLeng > 4)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 5;
				}
				else
				{
					*sptr++ = '?';
				}
			}
		}
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;		
	}
	else
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\'')
			{
				*sptr++ = '\\';
				*sptr++ = '\'';
			}
			else if (c == '\0')
			{
				*sptr++ = '?';
			}
			else if ((c & 0x80) == 0)
			{
				*sptr++ = c;
			}
			else
			{
				if ((c & 0xe0) == 0xc0 && valLeng > 0)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					valLeng--;
				}
				else if ((c & 0xf0) == 0xe0 && valLeng > 1)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 2;
				}
				else if ((c & 0xf8) == 0xf0 && valLeng > 2)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 3;
				}
				else if ((c & 0xfc) == 0xf8 && valLeng > 3)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 4;
				}
				else if ((c & 0xfe) == 0xfc && valLeng > 4)
				{
					*sptr++ = c;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					*sptr++ = *val++;
					valLeng -= 5;
				}
				else
				{
					*sptr++ = '?';
				}
			}
		}
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
}

UIntOS DB::DBUtil::SDBStrLeng(Text::CStringNZ str, SQLType sqlType)
{
	UIntOS leng = 0;
	UnsafeArray<const UTF8Char> val = str.v;
	UIntOS valLeng = str.leng;
	UTF8Char c;
	if (sqlType == DB::SQLType::MySQL)
	{
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\\')
			{
				leng += 2;
			}
			else if (c == '\'')
			{
				leng += 2;
			}
			else if (c == '\"')
			{
				leng += 2;
			}
			else if (c == '\r')
			{
				leng += 2;
			}
			else if (c == '\n')
			{
				leng += 2;
			}
			else if (c == '\t')
			{
				leng += 2;
			}
			else if (c == '\b')
			{
				leng += 2;
			}
			else if (c == '\0')
			{
				leng += 2;
			}
			else if (c == 26)
			{
				leng += 2;
			}
			else if ((c & 0x80) == 0)
			{
				leng += 1;
			}
			else if ((c & 0xe0) == 0xc0 && valLeng > 0)
			{
				leng += 2;
				val += 1;
				valLeng--;
			}
			else if ((c & 0xf0) == 0xe0 && valLeng > 1)
			{
				leng += 3;
				val += 2;
				valLeng -= 2;
			}
			else if ((c & 0xf8) == 0xf0 && valLeng > 2)
			{
				leng += 1;
				val += 3;
				valLeng -= 3;
			}
			else if ((c & 0xfc) == 0xf8 && valLeng > 3)
			{
				leng += 1;
				val += 4;
				valLeng -= 4;
			}
			else if ((c & 0xfe) == 0xfc && valLeng > 4)
			{
				leng += 1;
				val += 5;
				valLeng -= 5;
			}
			else
			{
				leng += 1;
			}
		}
		leng += 2;
		return leng;
	}
	else if (sqlType == DB::SQLType::MySQLU8MB4)
	{
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\\')
			{
				leng += 2;
			}
			else if (c == '\'')
			{
				leng += 2;
			}
			else if (c == '\"')
			{
				leng += 2;
			}
			else if (c == '\r')
			{
				leng += 2;
			}
			else if (c == '\n')
			{
				leng += 2;
			}
			else if (c == '\t')
			{
				leng += 2;
			}
			else if (c == '\b')
			{
				leng += 2;
			}
			else if (c == '\0')
			{
				leng += 2;
			}
			else if (c == 26)
			{
				leng += 2;
			}
			else if ((c & 0x80) == 0)
			{
				leng += 1;
			}
			else if ((c & 0xe0) == 0xc0 && valLeng > 0)
			{
				leng += 2;
				val += 1;
				valLeng--;
			}
			else if ((c & 0xf0) == 0xe0 && valLeng > 1)
			{
				leng += 3;
				val += 2;
				valLeng -= 2;
			}
			else if ((c & 0xf8) == 0xf0 && valLeng > 2)
			{
				leng += 4;
				val += 3;
				valLeng -= 3;
			}
			else if ((c & 0xfc) == 0xf8 && valLeng > 3)
			{
				leng += 1;
				val += 4;
				valLeng -= 4;
			}
			else if ((c & 0xfe) == 0xfc && valLeng > 4)
			{
				leng += 1;
				val += 5;
				valLeng -= 5;
			}
			else
			{
				leng += 1;
			}
		}
		leng += 2;
		return leng;		
	}
	else if (sqlType == DB::SQLType::SQLite)
	{
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\'')
			{
				leng += 2;
			}
			else if ((c & 0x80) == 0)
			{
				leng += 1;
			}
			else
			{
				if ((c & 0xe0) == 0xc0 && valLeng > 0)
				{
					val += 1;
					valLeng--;
					leng += 2;
				}
				else if ((c & 0xf0) == 0xe0 && valLeng > 1)
				{
					val += 2;
					valLeng -= 2;
					leng += 3;
				}
				else if ((c & 0xf8) == 0xf0 && valLeng > 2)
				{
					val += 3;
					valLeng -= 3;
					leng += 4;
				}
				else if ((c & 0xfc) == 0xf8 && valLeng > 3)
				{
					val += 4;
					valLeng -= 4;
					leng += 5;
				}
				else if ((c & 0xfe) == 0xfc && valLeng > 4)
				{
					val += 5;
					valLeng -= 5;
					leng += 6;
				}
				else
				{
					leng += 1;
				}
			}
		}
		leng += 2;
		return leng;
	}
	else if (sqlType == DB::SQLType::MSSQL)
	{
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\'')
			{
				leng += 2;
			}
			else if ((c & 0x80) == 0)
			{
				leng += 1;
			}
			else
			{
				if ((c & 0xe0) == 0xc0 && valLeng > 0)
				{
					val += 1;
					valLeng--;
					leng += 2;
				}
				else if ((c & 0xf0) == 0xe0 && valLeng > 1)
				{
					val += 2;
					valLeng -= 2;
					leng += 3;
				}
				else if ((c & 0xf8) == 0xf0 && valLeng > 2)
				{
					val += 3;
					valLeng -= 3;
					leng += 4;
				}
				else if ((c & 0xfc) == 0xf8 && valLeng > 3)
				{
					val += 4;
					valLeng -= 4;
					leng += 5;
				}
				else if ((c & 0xfe) == 0xfc && valLeng > 4)
				{
					val += 5;
					valLeng -= 5;
					leng += 6;
				}
				else
				{
					leng += 1;
				}
			}
		}
		leng += 3;
		return leng;
	}
	else if (sqlType == DB::SQLType::Access)
	{
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\'')
			{
				leng += 2;
			}
			else if ((c & 0x80) == 0)
			{
				leng += 1;
			}
			else
			{
				if ((c & 0xe0) == 0xc0 && valLeng > 0)
				{
					val += 1;
					valLeng--;
					leng += 2;
				}
				else if ((c & 0xf0) == 0xe0 && valLeng > 1)
				{
					val += 2;
					valLeng -= 2;
					leng += 3;
				}
				else if ((c & 0xf8) == 0xf0 && valLeng > 2)
				{
					val += 3;
					valLeng -= 3;
					leng += 4;
				}
				else if ((c & 0xfc) == 0xf8 && valLeng > 3)
				{
					val += 4;
					valLeng -= 4;
					leng += 5;
				}
				else if ((c & 0xfe) == 0xfc && valLeng > 4)
				{
					val += 5;
					valLeng -= 5;
					leng += 6;
				}
				else
				{
					leng += 1;
				}
			}
		}
		leng += 2;
		return leng;
	}
	else if (sqlType == DB::SQLType::PostgreSQL)
	{
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\'')
			{
				leng += 2;
			}
			else if ((c & 0x80) == 0)
			{
				leng += 1;
			}
			else
			{
				if ((c & 0xe0) == 0xc0 && valLeng > 0)
				{
					val += 1;
					valLeng--;
					leng += 2;
				}
				else if ((c & 0xf0) == 0xe0 && valLeng > 1)
				{
					val += 2;
					valLeng -= 2;
					leng += 3;
				}
				else if ((c & 0xf8) == 0xf0 && valLeng > 2)
				{
					val += 3;
					valLeng -= 3;
					leng += 4;
				}
				else if ((c & 0xfc) == 0xf8 && valLeng > 3)
				{
					val += 4;
					valLeng -= 4;	
					leng += 5;
				}
				else if ((c & 0xfe) == 0xfc && valLeng > 4)
				{
					val += 5;
					valLeng -= 5;
					leng += 6;
				}
				else
				{
					leng += 1;
				}
			}
		}
		leng += 2;
		return leng;
	}
	else
	{
		while (valLeng-- > 0)
		{
			c = *val++;
			if (c == '\'')
			{
				leng += 2;
			}
			else if ((c & 0x80) == 0)
			{
				leng += 1;
			}
			else
			{
				if ((c & 0xe0) == 0xc0 && valLeng > 0)
				{
					val += 1;
					valLeng--;
					leng += 2;
				}
				else if ((c & 0xf0) == 0xe0 && valLeng > 1)
				{
					val += 2;
					valLeng -= 2;
					leng += 3;
				}
				else if ((c & 0xf8) == 0xf0 && valLeng > 2)
				{
					val += 3;
					valLeng -= 3;
					leng += 4;
				}
				else if ((c & 0xfc) == 0xf8 && valLeng > 3)
				{
					val += 4;
					valLeng -= 4;
					leng += 5;
				}
				else if ((c & 0xfe) == 0xfc && valLeng > 4)
				{
					val += 5;
					valLeng -= 5;
					leng += 6;
				}
				else
				{
					leng += 1;
				}
			}
		}
		leng += 2;
		return leng;
	}
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBStrOpt(UnsafeArray<UTF8Char> sqlstr, Text::CStringOptNZ str, SQLType sqlType)
{
	Text::CStringNZ nnstr;
	if (!str.SetTo(nnstr))
		return SDBNull(sqlstr, sqlType);
	return SDBStr(sqlstr, nnstr, sqlType);
}

UIntOS DB::DBUtil::SDBStrOptLeng(Text::CStringOptNZ str, SQLType sqlType)
{
	Text::CStringNZ nnstr;
	if (!str.SetTo(nnstr))
		return 4;
	return SDBStrLeng(nnstr, sqlType);
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBStrW(UnsafeArray<UTF8Char> sqlstr, UnsafeArrayOpt<const WChar> val, DB::SQLType sqlType)
{
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<const WChar> nnval;
	UTF32Char c;
	if (!val.SetTo(nnval))
		return SDBNull(sqlstr, sqlType);

	if (sqlType == DB::SQLType::MySQL)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		while (true)
		{
			nnval = Text::StrReadChar(nnval, c);
			if (c == 0)
			{
				break;
			}
			if (c == '\\')
			{
				*sptr++ = '\\';
				*sptr++ = '\\';
			}
			else if (c == '\'')
			{
				*sptr++ = '\\';
				*sptr++ = '\'';
			}
			else if (c == '\"')
			{
				*sptr++ = '\\';
				*sptr++ = '"';
			}
			else if (c == '\r')
			{
				*sptr++ = '\\';
				*sptr++ = 'r';
			}
			else if (c == '\n')
			{
				*sptr++ = '\\';
				*sptr++ = 'n';
			}
			else if (c == '\t')
			{
				*sptr++ = '\\';
				*sptr++ = 't';
			}
			else if (c == '\b')
			{
				*sptr++ = '\\';
				*sptr++ = 'b';
			}
			else if (c == 26)
			{
				*sptr++ = '\\';
				*sptr++ = 'Z';
			}
			else
			{
				if (c >= 0x200000)
				{
					*sptr++ = '?';
				}
				else
				{
					sptr = Text::StrWriteChar(sptr, c);
				}
			}
		}
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::SQLite)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		while (true)
		{
			nnval = Text::StrReadChar(nnval, c);
			if (c == 0)
			{
				break;
			}
			if (c == '\'')
			{
				*sptr++ = '\'';
				*sptr++ = '\'';
			}
			else
			{
				sptr = Text::StrWriteChar(sptr, c);
			}
		}
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::MSSQL)
	{
		sptr = sqlstr;
		*sptr++ = 'N';
		*sptr++ = '\'';
		while (true)
		{
			nnval = Text::StrReadChar(nnval, c);
			if (c == 0)
			{
				break;
			}
			if (c == '\'')
			{
				*sptr++ = '\\';
				*sptr++ = '\'';
			}
			else
			{
				sptr = Text::StrWriteChar(sptr, c);
			}
		}
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::Access)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		while (true)
		{
			nnval = Text::StrReadChar(nnval, c);
			if (c == 0)
			{
				break;
			}
			if (c == '\'')
			{
				*sptr++ = '\'';
				*sptr++ = '\'';
			}
			else
			{
				sptr = Text::StrWriteChar(sptr, c);
			}
		}
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::PostgreSQL)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		while (true)
		{
			nnval = Text::StrReadChar(nnval, c);
			if (c == 0)
			{
				break;
			}
			if (c == '\'')
			{
				*sptr++ = '\'';
				*sptr++ = '\'';
			}
			else
			{
				sptr = Text::StrWriteChar(sptr, c);
			}
		}
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		while (true)
		{
			nnval = Text::StrReadChar(nnval, c);
			if (c == 0)
			{
				break;
			}
			if (c == '\'')
			{
				*sptr++ = '\\';
				*sptr++ = '\'';
			}
			else
			{
				sptr = Text::StrWriteChar(sptr, c);
			}
		}
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
}

UIntOS DB::DBUtil::SDBStrWLeng(UnsafeArrayOpt<const WChar> val, DB::SQLType sqlType)
{
	UIntOS leng = 0;
	UTF32Char c;
	UnsafeArray<const WChar> nnval;
	if (!val.SetTo(nnval))
		return 4;

	if (sqlType == DB::SQLType::MySQL)
	{
		while (true)
		{
			nnval = Text::StrReadChar(nnval, c);
			if (c == 0)
			{
				break;
			}
			if (c == '\\')
			{
				leng += 2;
			}
			else if (c == '\'')
			{
				leng += 2;
			}
			else if (c == '\"')
			{
				leng += 2;
			}
			else if (c == '\r')
			{
				leng += 2;
			}
			else if (c == '\n')
			{
				leng += 2;
			}
			else if (c == '\t')
			{
				leng += 2;
			}
			else if (c == '\b')
			{
				leng += 2;
			}
			else if (c == 26)
			{
				leng += 2;
			}
			else if (c < 0x80)
			{
				leng += 1;
			}
			else if (c < 0x800)
			{
				leng += 2;
			}
			else if (c < 0x10000)
			{
				leng += 3;
			}
			else if (c < 0x200000)
			{
//				leng += 4;
				leng += 1;
			}
			else if (c < 0x4000000)
			{
//				leng += 5;
				leng += 1;
			}
			else
			{
//				leng += 6;
				leng += 1;
			}
		}
		leng += 2;
		return leng;
	}
	else if (sqlType == DB::SQLType::SQLite)
	{
		while (true)
		{
			nnval = Text::StrReadChar(nnval, c);
			if (c == 0)
			{
				break;
			}
			if (c == '\'')
			{
				leng += 2;
			}
			else if (c < 0x80)
			{
				leng += 1;
			}
			else if (c < 0x800)
			{
				leng += 2;
			}
			else if (c < 0x10000)
			{
				leng += 3;
			}
			else if (c < 0x200000)
			{
				leng += 4;
			}
			else if (c < 0x4000000)
			{
				leng += 5;
			}
			else
			{
				leng += 6;
			}
		}
		leng += 2;
		return leng;
	}
	else if (sqlType == DB::SQLType::MSSQL)
	{
		while (true)
		{
			nnval = Text::StrReadChar(nnval, c);
			if (c == 0)
			{
				break;
			}
			if (c == '\'')
			{
				leng += 2;
			}
			else if (c < 0x80)
			{
				leng += 1;
			}
			else if (c < 0x800)
			{
				leng += 2;
			}
			else if (c < 0x10000)
			{
				leng += 3;
			}
			else if (c < 0x200000)
			{
				leng += 4;
			}
			else if (c < 0x4000000)
			{
				leng += 5;
			}
			else
			{
				leng += 6;
			}
		}
		leng += 3;
		return leng;
	}
	else if (sqlType == DB::SQLType::Access)
	{
		while (true)
		{
			nnval = Text::StrReadChar(nnval, c);
			if (c == 0)
			{
				break;
			}
			if (c == '\'')
			{
				leng += 2;
			}
			else if (c < 0x80)
			{
				leng += 1;
			}
			else if (c < 0x800)
			{
				leng += 2;
			}
			else if (c < 0x10000)
			{
				leng += 3;
			}
			else if (c < 0x200000)
			{
				leng += 4;
			}
			else if (c < 0x4000000)
			{
				leng += 5;
			}
			else
			{
				leng += 6;
			}
		}
		leng += 3;
		return leng;
	}
	else
	{
		while (true)
		{
			nnval = Text::StrReadChar(nnval, c);
			if (c == 0)
			{
				break;
			}
			if (c == '\'')
			{
				leng += 2;
			}
			else if (c < 0x80)
			{
				leng += 1;
			}
			else if (c < 0x800)
			{
				leng += 2;
			}
			else if (c < 0x10000)
			{
				leng += 3;
			}
			else if (c < 0x200000)
			{
				leng += 4;
			}
			else if (c < 0x4000000)
			{
				leng += 5;
			}
			else
			{
				leng += 6;
			}
		}
		leng += 2;
		return leng;
	}
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBInt32(UnsafeArray<UTF8Char> sqlstr, Int32 val, DB::SQLType sqlType)
{
	return Text::StrInt32(sqlstr, val);
}

UIntOS DB::DBUtil::SDBInt32Leng(Int32 val, DB::SQLType sqlType)
{
	UTF8Char buff[12];
	return (UIntOS)(Text::StrInt32(buff, val) - buff);
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBInt64(UnsafeArray<UTF8Char> sqlstr, Int64 val, DB::SQLType sqlType)
{
	return Text::StrInt64(sqlstr, val);
}

UIntOS DB::DBUtil::SDBInt64Leng(Int64 val, DB::SQLType sqlType)
{
	UTF8Char buff[22];
	return (UIntOS)(Text::StrInt64(buff, val) - buff);
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBUInt32(UnsafeArray<UTF8Char> sqlstr, UInt32 val, DB::SQLType sqlType)
{
	return Text::StrUInt32(sqlstr, val);
}

UIntOS DB::DBUtil::SDBUInt32Leng(UInt32 val, DB::SQLType sqlType)
{
	UTF8Char buff[12];
	return (UIntOS)(Text::StrUInt32(buff, val) - buff);
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBUInt64(UnsafeArray<UTF8Char> sqlstr, UInt64 val, DB::SQLType sqlType)
{
	return Text::StrUInt64(sqlstr, val);
}

UIntOS DB::DBUtil::SDBUInt64Leng(UInt64 val, DB::SQLType sqlType)
{
	UTF8Char buff[22];
	return (UIntOS)(Text::StrUInt64(buff, val) - buff);
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBDateTime(UnsafeArray<UTF8Char> sqlstr, Optional<Data::DateTime> dat, DB::SQLType sqlType, Int8 tzQhr)
{
	UnsafeArray<UTF8Char> sptr;
	NN<Data::DateTime> nnDat;
	if (!dat.SetTo(nnDat))
		return SDBNull(sqlstr, sqlType);
	Data::DateTime dt(nnDat);
	if (sqlType == DB::SQLType::Access)
	{
		dt.ToUTCTime();
		sptr = sqlstr;
		*sptr++ = '#';
		sptr = dt.ToLocalStr(sptr);
		*sptr++ = '#';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::MSSQL)
	{
		dt.ConvertTimeZoneQHR(tzQhr);
		sptr = sqlstr;
		*sptr++ = '\'';
		sptr = dt.ToString(sptr, "yyyy-MM-dd HH:mm:ss.fff");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::SQLite)
	{
		dt.ToUTCTime();
		sptr = sqlstr;
		*sptr++ = '\'';
		sptr = dt.ToString(sptr, "yyyy-MM-dd HH:mm:ss.fff");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::Oracle)
	{
		dt.ToUTCTime();
		sptr = sqlstr;
		sptr = Text::StrConcatC(sptr, UTF8STRC("TIMESTAMP '"));
		sptr = dt.ToString(sptr, "yyyy-MM-dd HH:mm:ss.fff");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::MySQL)
	{
		dt.ToUTCTime();
		sptr = sqlstr;
		*sptr++ = '\'';
		sptr = dt.ToString(sptr, "yyyy-MM-dd HH:mm:ss.fff");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else
	{
		dt.ToUTCTime();
		sptr = sqlstr;
		*sptr++ = '\'';
		sptr = dt.ToString(sptr, "yyyy-MM-dd HH:mm:ss");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
}

UIntOS DB::DBUtil::SDBDateTimeLeng(Optional<Data::DateTime> dat, DB::SQLType sqlType)
{
	NN<Data::DateTime> nnDat;
	if (!dat.SetTo(nnDat))
		return 4;

	if (sqlType == DB::SQLType::Access)
	{
		UTF8Char buff[100];
		return (UIntOS)(nnDat->ToLocalStr(buff) - buff + 2);
	}
	else if (sqlType == DB::SQLType::MSSQL || sqlType == DB::SQLType::SQLite)
	{
		return 25;
	}
	else if (sqlType == DB::SQLType::Oracle)
	{
		return 31;
	}
	else if (sqlType == DB::SQLType::MySQL)
	{
		return 25;
	}
	else
	{
		return 21;
	}
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBTS(UnsafeArray<UTF8Char> sqlstr, const Data::Timestamp &ts, SQLType sqlType, Int8 tzQhr)
{
	UnsafeArray<UTF8Char> sptr;
	if (ts.IsNull())
		return SDBNull(sqlstr, sqlType);
	if (sqlType == DB::SQLType::Access)
	{
		sptr = sqlstr;
		*sptr++ = '#';
		sptr = ts.ToUTCTime().ToString(sptr, "dd/MM/yyyy HH:mm:ss");
		*sptr++ = '#';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::MSSQL)
	{
		sptr = sqlstr;
		sptr = Text::StrConcatC(sptr, UTF8STRC("CAST('"));
		sptr = ts.ConvertTimeZoneQHR(tzQhr).ToString(sptr, "yyyy-MM-dd HH:mm:ss.fffffff");
		sptr = Text::StrConcatC(sptr, UTF8STRC("' as datetime2(7))"));
		return sptr;
	}
	else if (sqlType == DB::SQLType::SQLite)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		sptr = ts.ToUTCTime().ToString(sptr, "yyyy-MM-dd HH:mm:ss.fff");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::Oracle)
	{
		sptr = sqlstr;
		sptr = Text::StrConcatC(sptr, UTF8STRC("TIMESTAMP '"));
		sptr = ts.ToUTCTime().ToString(sptr, "yyyy-MM-dd HH:mm:ss.fffffffff");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::MySQL)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		sptr = ts.ToUTCTime().ToString(sptr, "yyyy-MM-dd HH:mm:ss.ffffff");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::PostgreSQL)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		sptr = ts.ConvertTimeZoneQHR(tzQhr).ToString(sptr, "yyyy-MM-dd HH:mm:ss.ffffffzzz");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		sptr = ts.ToUTCTime().ToString(sptr, "yyyy-MM-dd HH:mm:ss");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
}

UIntOS DB::DBUtil::SDBTSLeng(const Data::Timestamp &ts, SQLType sqlType)
{
	if (ts.IsNull())
		return 4;
	switch (sqlType)
	{
	case DB::SQLType::Access:
	case DB::SQLType::MDBTools:
		return 21;
	case DB::SQLType::MSSQL:
		return 51;
	case DB::SQLType::Oracle:
		return 41;
	case DB::SQLType::SQLite:
		return 25;
	case DB::SQLType::MySQL:
	case DB::SQLType::MySQLU8MB4:
		return 28;
	case DB::SQLType::PostgreSQL:
		return 33;
	default:
	case DB::SQLType::WBEM:
	case DB::SQLType::Unknown:
		return 21;
	}
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBDate(UnsafeArray<UTF8Char> sqlstr, const Data::Date &d, SQLType sqlType)
{
	UnsafeArray<UTF8Char> sptr;
	if (d.IsNull())
		return SDBNull(sqlstr, sqlType);
	if (sqlType == DB::SQLType::Access)
	{
		sptr = sqlstr;
		*sptr++ = '#';
		sptr = d.ToString(sptr, "dd/MM/yyyy");
		*sptr++ = '#';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::MSSQL)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		sptr = d.ToString(sptr, "yyyy-MM-dd");
		*sptr++ = '\'';
		return sptr;
	}
	else if (sqlType == DB::SQLType::SQLite)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		sptr = d.ToString(sptr, "yyyy-MM-dd");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::Oracle)
	{
		sptr = sqlstr;
		sptr = Text::StrConcatC(sptr, UTF8STRC("TIMESTAMP '"));
		sptr = d.ToString(sptr, "yyyy-MM-dd");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::MySQL)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		sptr = d.ToString(sptr, "yyyy-MM-dd");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::PostgreSQL)
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		sptr = d.ToString(sptr, "yyyy-MM-dd");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else
	{
		sptr = sqlstr;
		*sptr++ = '\'';
		sptr = d.ToString(sptr, "yyyy-MM-dd");
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
}

UIntOS DB::DBUtil::SDBDateLeng(const Data::Date &d, SQLType sqlType)
{
	if (d.IsNull())
		return 4;
	switch (sqlType)
	{
	case DB::SQLType::Access:
	case DB::SQLType::MDBTools:
		return 12;
	case DB::SQLType::MSSQL:
		return 12;
	case DB::SQLType::Oracle:
		return 12;
	case DB::SQLType::SQLite:
		return 12;
	case DB::SQLType::MySQL:
	case DB::SQLType::MySQLU8MB4:
		return 12;
	case DB::SQLType::PostgreSQL:
		return 12;
	default:
	case DB::SQLType::WBEM:
	case DB::SQLType::Unknown:
		return 12;
	}
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBDbl(UnsafeArray<UTF8Char> sqlstr, Double val, DB::SQLType sqlType)
{
	if (Math::IsInfinity(val) || Math::IsNAN(val))
	{
		return Text::StrDouble(sqlstr, 0);
	}
	else
	{
		return Text::StrDouble(sqlstr, val);
	}
}

UIntOS DB::DBUtil::SDBDblLeng(Double val, DB::SQLType sqlType)
{
	UTF8Char buff[128];
	return (UIntOS)(Text::StrDouble(buff, val) - buff);
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBSng(UnsafeArray<UTF8Char> sqlstr, Single val, DB::SQLType sqlType)
{
	return Text::StrDouble(sqlstr, val);
}

UIntOS DB::DBUtil::SDBSngLeng(Single val, DB::SQLType sqlType)
{
	UTF8Char buff[128];
	return (UIntOS)(Text::StrDouble(buff, val) - buff);
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBBool(UnsafeArray<UTF8Char> sqlStr, Bool val, DB::SQLType sqlType)
{
	if (sqlType == DB::SQLType::Oracle || sqlType == DB::SQLType::SQLite || sqlType == DB::SQLType::MSSQL)
	{
		if (val)
		{
			*sqlStr++ = '1';
		}
		else
		{
			*sqlStr++ = '0';
		}
	}
	else
	{
		if (val)
		{
			*sqlStr++ = 'T';
			*sqlStr++ = 'R';
			*sqlStr++ = 'U';
			*sqlStr++ = 'E';
		}
		else
		{
			*sqlStr++ = 'F';
			*sqlStr++ = 'A';
			*sqlStr++ = 'L';
			*sqlStr++ = 'S';
			*sqlStr++ = 'E';
		}
	}
	*sqlStr = 0;
	return sqlStr;
}

UIntOS DB::DBUtil::SDBBoolLeng(Bool val, DB::SQLType sqlType)
{
	if (sqlType == DB::SQLType::Oracle)
	{
		return 1;
	}
	else
	{
		if (val)
			return 4;
		else
			return 5;
	}
}


UnsafeArray<UTF8Char> DB::DBUtil::SDBBin(UnsafeArray<UTF8Char> sqlstr, UnsafeArrayOpt<const UInt8> buff, UIntOS size, DB::SQLType sqlType)
{
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<const UInt8> nnbuff;
	if (!buff.SetTo(nnbuff))
	{
		return SDBNull(sqlstr, sqlType);
	}
	if (sqlType == DB::SQLType::MySQL || sqlType == DB::SQLType::SQLite)
	{
		sptr = sqlstr;
		sptr = Text::StrConcatC(sptr, UTF8STRC("x'"));
		sptr = Text::StrHexBytes(sptr, nnbuff, size, 0);
		*sptr++ = '\'';
		*sptr = 0;
		return sptr;
	}
	else if (sqlType == DB::SQLType::MSSQL)
	{
		return Text::StrHexBytes(Text::StrConcatC(sqlstr, UTF8STRC("0x")), nnbuff, size, 0);
	}
	else
	{
		/////////////////////////////////////
		return Text::StrConcatC(sqlstr, UTF8STRC("''"));
	}
}

UIntOS DB::DBUtil::SDBBinLeng(UnsafeArrayOpt<const UInt8> buff, UIntOS size, DB::SQLType sqlType)
{
	if (buff.Ptr() == 0)
	{
		return 4;
	}
	if (sqlType == DB::SQLType::MySQL || sqlType == DB::SQLType::SQLite)
	{
		return (size << 1) + 3;
	}
	else if (sqlType == DB::SQLType::MSSQL)
	{
		return (size << 1) + 2;
	}
	else
	{
		return 2;
	}
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBVector(UnsafeArray<UTF8Char> sqlstr, Optional<Math::Geometry::Vector2D> vec, DB::SQLType sqlType, Bool axisAware)
{
	NN<Math::Geometry::Vector2D> nnvec;
	if (!vec.SetTo(nnvec))
	{
		return SDBNull(sqlstr, sqlType);
	}
	if (sqlType == DB::SQLType::MSSQL)
	{
		if (nnvec->GetVectorType() == Math::Geometry::Vector2D::VectorType::Point)
		{
			NN<Math::Geometry::Point> pt = NN<Math::Geometry::Point>::ConvertFrom(nnvec);
			UInt8 buff[22];
			WriteLUInt32(buff, nnvec->GetSRID());
			buff[4] = 1;
			buff[5] = 12;
			Math::Coord2DDbl coord = pt->GetCenter();
			WriteLDouble(&buff[6], coord.x);
			WriteLDouble(&buff[14], coord.y);
			return SDBBin(sqlstr, buff, 22, sqlType);
		}
		else
		{
			return sqlstr;
		}
	}
	else if (sqlType == DB::SQLType::MySQL)
	{
		Math::WKTWriter writer;
		if (axisAware)
		{
			if (Math::CSys::CoordinateSystemManager::SRAxisReversed(nnvec->GetSRID()))
			{
				writer.SetReverseAxis(true);
			}
		}
		writer.SetNo3D(true);
		Text::StringBuilderUTF8 sb;
		if (nnvec->HasCurve())
		{
			if (nnvec->ToSimpleShape().SetTo(nnvec))
			{
				if (writer.ToText(sb, nnvec))
				{
					sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("ST_GeomFromText('"));
					sqlstr = Text::StrConcatC(sqlstr, sb.ToString(), sb.GetLength());
					sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("', "));
					sqlstr = Text::StrUInt32(sqlstr, nnvec->GetSRID());
					sqlstr = Text::StrConcatC(sqlstr, UTF8STRC(")"));
					nnvec.Delete();
					return sqlstr;
				}
				else
				{
					nnvec.Delete();
					return sqlstr;
				}
			}
			else
			{
				return sqlstr;
			}
		}
		else
		{
			if (writer.ToText(sb, nnvec))
			{
				sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("ST_GeomFromText('"));
				sqlstr = Text::StrConcatC(sqlstr, sb.ToString(), sb.GetLength());
				sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("', "));
				sqlstr = Text::StrUInt32(sqlstr, nnvec->GetSRID());
				sqlstr = Text::StrConcatC(sqlstr, UTF8STRC(")"));
				return sqlstr;
			}
			else
			{
				return sqlstr;
			}
		}
	}
	else if (sqlType == DB::SQLType::PostgreSQL)
	{
		Math::WKTWriter writer;
		Text::StringBuilderUTF8 sb;
		if (writer.ToText(sb, nnvec))
		{
			sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("ST_GeomFromText('"));
			sqlstr = Text::StrConcatC(sqlstr, sb.ToString(), sb.GetLength());
			sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("', "));
			sqlstr = Text::StrUInt32(sqlstr, nnvec->GetSRID());
			sqlstr = Text::StrConcatC(sqlstr, UTF8STRC(")"));
			return sqlstr;
		}
		else
		{
			return sqlstr;
		}
	}
	else if (sqlType == DB::SQLType::SQLite)
	{
		Math::WKBWriter writer(false);
		IO::MemoryStream mstm;
		UInt8 buff[72];
		buff[0] = 'G';
		buff[1] = 'P';
		buff[2] = 0;
		buff[3] = IS_BYTEORDER_LE;
		WriteNUInt32(&buff[4], nnvec->GetSRID());
		Math::RectAreaDbl bounds = nnvec->GetBounds();
		WriteNDouble(&buff[8], bounds.min.x);
		WriteNDouble(&buff[16], bounds.min.y);
		WriteNDouble(&buff[24], bounds.max.x);
		WriteNDouble(&buff[32], bounds.max.y);
		Double min;
		Double max;
		if (nnvec->GetZBounds(min, max))
		{
			WriteNDouble(&buff[40], min);
			WriteNDouble(&buff[48], max);
			if (nnvec->GetMBounds(min, max))
			{
				WriteNDouble(&buff[56], min);
				WriteNDouble(&buff[64], max);
				buff[3] = (UInt8)(buff[3] + 8);
				mstm.Write(Data::ByteArrayR(buff, 72));
			}
			else
			{
				buff[3] = (UInt8)(buff[3] + 4);
				mstm.Write(Data::ByteArrayR(buff, 56));
			}
		}
		else if (nnvec->GetMBounds(min, max))
		{
			WriteNDouble(&buff[40], min);
			WriteNDouble(&buff[48], max);
			buff[3] = (UInt8)(buff[3] + 6);
			mstm.Write(Data::ByteArrayR(buff, 56));
		}
		else
		{
			buff[3] = (UInt8)(buff[3] + 2);
			mstm.Write(Data::ByteArrayR(buff, 40));
		}
		if (writer.Write(mstm, nnvec))
		{
			return SDBBin(sqlstr, UnsafeArray<const UInt8>(mstm.GetBuff()), (UIntOS)mstm.GetLength(), sqlType);
		}
		else
		{
			return sqlstr;
		}
	}
	else
	{
		return sqlstr;
	}
}

UIntOS DB::DBUtil::SDBVectorLeng(Optional<Math::Geometry::Vector2D> vec, DB::SQLType sqlType)
{
	NN<Math::Geometry::Vector2D> nnvec;
	if (!vec.SetTo(nnvec))
	{
		return 4;
	}
	if (sqlType == DB::SQLType::MSSQL)
	{
		if (nnvec->GetVectorType() == Math::Geometry::Vector2D::VectorType::Point)
		{
			return SDBBinLeng(nullptr, 22, sqlType);
		}
		else
		{
			return 0;
		}
	}
	else if (sqlType == DB::SQLType::MySQL)
	{
		Math::WKTWriter writer;
		Text::StringBuilderUTF8 sb;
		writer.SetNo3D(true);
		if (nnvec->HasCurve())
		{
			if (nnvec->ToSimpleShape().SetTo(nnvec))
			{
				if (writer.ToText(sb, nnvec))
				{
					UIntOS ret = 21 + sb.GetLength();
					sb.ClearStr();
					sb.AppendU32(nnvec->GetSRID());
					ret += sb.GetLength();
					nnvec.Delete();
					return ret;
				}
				else
				{
					nnvec.Delete();
					return 0;
				}
			}
			else
			{
				return 0;
			}
		}
		else
		{
			if (writer.ToText(sb, nnvec))
			{
				UIntOS ret = 21 + sb.GetLength();
				sb.ClearStr();
				sb.AppendU32(nnvec->GetSRID());
				ret += sb.GetLength();
				return ret;
			}
			else
			{
				return 0;
			}
		}
	}
	else if (sqlType == DB::SQLType::PostgreSQL)
	{
		Math::WKTWriter writer;
		Text::StringBuilderUTF8 sb;
		if (writer.ToText(sb, nnvec))
		{
			UIntOS ret = 21 + sb.GetLength();
			sb.ClearStr();
			sb.AppendU32(nnvec->GetSRID());
			ret += sb.GetLength();
			return ret;
		}
		else
		{
			return 0;
		}
	}
	else if (sqlType == DB::SQLType::SQLite)
	{
		Math::WKBWriter writer(false);
		IO::MemoryStream mstm;
		if (writer.Write(mstm, nnvec))
		{
			UIntOS headerSize = 40;
			if (nnvec->HasZ())
				headerSize += 16;
			if (nnvec->HasM())
				headerSize += 16;
			return SDBBinLeng(UnsafeArray<const UInt8>(mstm.GetBuff()), (UIntOS)mstm.GetLength() + headerSize, sqlType);
		}
		else
		{
			return 0;
		}
	}
	else
	{
		return 0;
	}
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBNull(UnsafeArray<UTF8Char> sqlstr, SQLType sqlType)
{
	return Text::StrConcatC(sqlstr, UTF8STRC("NULL"));	
}

UIntOS DB::DBUtil::SDBNullLeng(SQLType sqlType)
{
	return 4;
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBColUTF8(UnsafeArray<UTF8Char> sqlstr, UnsafeArray<const UTF8Char> colName, DB::SQLType sqlType)
{
	UnsafeArray<UTF8Char> sptr;
	UTF8Char c;
	switch (sqlType)
	{
	case DB::SQLType::MySQL:
	case DB::SQLType::MySQLU8MB4:
		sptr = sqlstr;
		*sptr++ = '`';
		while ((c = *colName++) != 0)
		{
			if (c == '`')
			{
				*sptr++ = '`';
				*sptr++ = '`';
			}
			else
			{
				*sptr++ = c;
			}
		}
		*sptr++ = '`';
		*sptr = 0;
		return sptr;
	case DB::SQLType::MSSQL:
	case DB::SQLType::Access:
		sptr = sqlstr;
		*sptr++ = '[';
		while ((c = *colName++) != 0)
		{
			if (c == ']')
			{
				*sptr++ = ']';
				*sptr++ = ']';
			}
			else if (c == '.')
			{
				*sptr++ = ']';
				*sptr++ = '.';
				*sptr++ = '[';
			}
			else
			{
				*sptr++ = c;
			}
		}
		*sptr++ = ']';
		*sptr = 0;
		return sptr;
	case DB::SQLType::MDBTools:
		sptr = sqlstr;
		*sptr++ = '"';
		while ((c = *colName++) != 0)
		{
			if (c == '"')
			{
				*sptr++ = '"';
				*sptr++ = '"';
			}
			else
			{
				*sptr++ = c;
			}
		}
		*sptr++ = '"';
		*sptr = 0;
		return sptr;
	case DB::SQLType::PostgreSQL:
		sptr = sqlstr;
		if (Text::StringTool::IsNonASCII(colName))
		{
			UTF32Char c;
			*sptr++ = 'U';
			*sptr++ = '&';
			*sptr++ = '\"';
			while (true)
			{
				colName = Text::StrReadChar(colName, c);
				if (c == 0)
					break;
				else if (c < 0x80)
					*sptr++ = (UTF8Char)c;
				else
				{
					*sptr++ = '\\';
					sptr = Text::StrHexVal16(sptr, (UInt16)c);
				}
			}
			*sptr++ = '\"';
			*sptr = 0;
		}
		else
		{
			*sptr++ = '\"';
			sptr = Text::StrConcat(sptr, colName);
			*sptr++ = '\"';
			*sptr = 0;
		}
		return sptr;
	case DB::SQLType::SQLite:
		sptr = sqlstr;
		*sptr++ = '\"';
		sptr = Text::StrConcat(sptr, colName);
		*sptr++ = '\"';
		*sptr = 0;
		return sptr;
	case DB::SQLType::Oracle:
	case DB::SQLType::Unknown:
	case DB::SQLType::WBEM:
	default:
		return Text::StrConcat(sqlstr, colName);
	}
}

UIntOS DB::DBUtil::SDBColUTF8Leng(UnsafeArray<const UTF8Char> colName, DB::SQLType sqlType)
{
	UIntOS leng = 0;
	UTF8Char c;
	switch (sqlType)
	{
	case DB::SQLType::MySQL:
	case DB::SQLType::MySQLU8MB4:
		while ((c = *colName++) != 0)
		{
			if (c == '`')
			{
				leng += 2;
			}
			else
			{
				leng += 1;
			}
		}
		leng += 2;
		return leng;
	case DB::SQLType::MSSQL:
	case DB::SQLType::Access:
		while ((c = *colName++) != 0)
		{
			if (c == ']')
			{
				leng += 2;
			}
			else
			{
				leng += 1;
			}
		}
		leng += 2;
		return leng;
	case DB::SQLType::MDBTools:
		while ((c = *colName++) != 0)
		{
			if (c == '\"')
			{
				leng += 2;
			}
			else
			{
				leng += 1;
			}
		}
		leng += 2;
		return leng;
	case DB::SQLType::PostgreSQL:
		if (Text::StringTool::IsNonASCII(colName))
		{
			UTF32Char c;
			leng += 4;
			while (true)
			{
				colName = Text::StrReadChar(colName, c);
				if (c == 0)
					break;
				else if (c < 0x80)
					leng++;
				else
				{
					leng += 5;
				}
			}
			return leng;
		}
		else
		{
			leng += 2;
			leng += Text::StrCharCnt(colName);
			return leng;
		}
	case DB::SQLType::Oracle:
	case DB::SQLType::SQLite:
	case DB::SQLType::Unknown:
	case DB::SQLType::WBEM:
	default:
		return Text::StrCharCnt(colName);
	}
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBCol(UnsafeArray<UTF8Char> sqlstr, Text::CStringNZ colName, DB::SQLType sqlType)
{
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<const UTF8Char> colNamePtr = colName.v;
	UIntOS colNameLen = colName.leng;
	UTF8Char c;
	switch (sqlType)
	{
	case DB::SQLType::MySQL:
	case DB::SQLType::MySQLU8MB4:
		sptr = sqlstr;
		*sptr++ = '`';
		while (colNameLen-- > 0)
		{
			c = *colNamePtr++;
			if (c == '`')
			{
				*sptr++ = '`';
				*sptr++ = '`';
			}
			else
			{
				*sptr++ = c;
			}
		}
		*sptr++ = '`';
		*sptr = 0;
		return sptr;
	case DB::SQLType::MSSQL:
	case DB::SQLType::Access:
		sptr = sqlstr;
		*sptr++ = '[';
		while (colNameLen-- > 0)
		{
			c = *colNamePtr++;
			if (c == ']')
			{
				*sptr++ = ']';
				*sptr++ = ']';
			}
			else if (c == '.')
			{
				*sptr++ = ']';
				*sptr++ = '.';
				*sptr++ = '[';
			}
			else
			{
				*sptr++ = c;
			}
		}
		*sptr++ = ']';
		*sptr = 0;
		return sptr;
	case DB::SQLType::MDBTools:
		sptr = sqlstr;
		*sptr++ = '"';
		while (colNameLen-- > 0)
		{
			c = *colNamePtr++;
			if (c == '"')
			{
				*sptr++ = '"';
				*sptr++ = '"';
			}
			else
			{
				*sptr++ = c;
			}
		}
		*sptr++ = '"';
		*sptr = 0;
		return sptr;
	case DB::SQLType::PostgreSQL:
		sptr = sqlstr;
		if (Text::StringTool::IsNonASCII(colName))
		{
			UTF32Char c;
			*sptr++ = 'U';
			*sptr++ = '&';
			*sptr++ = '\"';
			while (true)
			{
				if (!Text::StrReadChar(colNamePtr, colName.GetEndPtr(), c).SetTo(colNamePtr))
					break;
				else if (c < 0x80)
					*sptr++ = (UTF8Char)c;
				else
				{
					*sptr++ = '\\';
					sptr = Text::StrHexVal16(sptr, (UInt16)c);
				}
			}
			*sptr++ = '\"';
			*sptr = 0;
		}
		else
		{
			*sptr++ = '\"';
			sptr = colName.ConcatTo(sptr);
			*sptr++ = '\"';
			*sptr = 0;
		}
		return sptr;
	case DB::SQLType::SQLite:
		sptr = sqlstr;
		*sptr++ = '\"';
		sptr = colName.ConcatTo(sptr);
		*sptr++ = '\"';
		*sptr = 0;
		return sptr;
	case DB::SQLType::Oracle:
	case DB::SQLType::Unknown:
	case DB::SQLType::WBEM:
	default:
		return colName.ConcatTo(sqlstr);
	}
}

UIntOS DB::DBUtil::SDBColLeng(Text::CStringNZ colName, DB::SQLType sqlType)
{
	UIntOS leng = 0;
	UnsafeArray<const UTF8Char> colNamePtr = colName.v;
	UIntOS colNameLen = colName.leng;
	UTF8Char c;
	switch (sqlType)
	{
	case DB::SQLType::MySQL:
	case DB::SQLType::MySQLU8MB4:
		while (colNameLen-- > 0)
		{
			c = *colNamePtr++;
			if (c == '`')
			{
				leng += 2;
			}
			else
			{
				leng += 1;
			}
		}
		leng += 2;
		return leng;
	case DB::SQLType::MSSQL:
	case DB::SQLType::Access:
		while (colNameLen-- > 0)
		{
			c = *colNamePtr++;
			if (c == ']')
			{
				leng += 2;
			}
			else
			{
				leng += 1;
			}
		}
		leng += 2;
		return leng;
	case DB::SQLType::MDBTools:
		while (colNameLen-- > 0)
		{
			c = *colNamePtr++;
			if (c == '\"')
			{
				leng += 2;
			}
			else
			{
				leng += 1;
			}
		}
		leng += 2;
		return leng;
	case DB::SQLType::PostgreSQL:
		if (Text::StringTool::IsNonASCII(colName))
		{
			UTF32Char c;
			leng += 4;
			while (true)
			{
				if (!Text::StrReadChar(colNamePtr, colName.GetEndPtr(), c).SetTo(colNamePtr))
					break;
				else if (c < 0x80)
					leng++;
				else
				{
					leng += 5;
				}
			}
			return leng;
		}
		else
		{
			leng += 2;
			leng += colNameLen;
			return leng;
		}
	case DB::SQLType::Oracle:
	case DB::SQLType::SQLite:
	case DB::SQLType::Unknown:
	case DB::SQLType::WBEM:
	default:
		return colName.leng;
	}
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBColW(UnsafeArray<UTF8Char> sqlstr, UnsafeArray<const WChar> colName, DB::SQLType sqlType)
{
	UnsafeArray<const UTF8Char> sptr = Text::StrToUTF8New(colName);
	UnsafeArray<UTF8Char> ret = SDBColUTF8(sqlstr, sptr, sqlType);
	Text::StrDelNew(sptr);
	return ret;
}

UIntOS DB::DBUtil::SDBColWLeng(UnsafeArray<const WChar> colName, DB::SQLType sqlType)
{
	UnsafeArray<const UTF8Char> sptr = Text::StrToUTF8New(colName);
	UIntOS ret = SDBColUTF8Leng(sptr, sqlType);
	Text::StrDelNew(sptr);
	return ret;
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBTrim(UnsafeArray<UTF8Char> sqlstr, Text::CStringNZ val, DB::SQLType sqlType)
{
	if (sqlType == DB::SQLType::MSSQL)
	{
		return Text::StrConcatC(val.ConcatTo(Text::StrConcatC(sqlstr, UTF8STRC("LTRIM(RTRIM("))), UTF8STRC("))"));
	}
	else
	{
		return Text::StrConcatC(val.ConcatTo(Text::StrConcatC(sqlstr, UTF8STRC("TRIM("))), UTF8STRC(")"));
	}
}

UIntOS DB::DBUtil::SDBTrimLeng(Text::CStringNZ val, DB::SQLType sqlType)
{
	if (sqlType == DB::SQLType::MSSQL)
	{
		return val.leng + 14;
	}
	else
	{
		return val.leng + 6;
	}
}

DB::DBUtil::ColType DB::DBUtil::ParseColType(DB::SQLType sqlType, UnsafeArray<const UTF8Char> tName, InOutParam<UIntOS> colSize, InOutParam<UIntOS> colDP)
{
	UTF8Char typeName[256];
	UIntOS typeNameLen;
	UIntOS i;
	typeNameLen = Text::StrCharCnt(tName);
	Text::StrConcatC(typeName, tName, typeNameLen);

	if (sqlType == DB::SQLType::MySQL)
	{
		if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("varchar")))
		{
			if (typeName[7] == '(')
			{
				i = Text::StrIndexOfChar(typeName, ')');
				if (i != INVALID_INDEX)
				{
					typeName[i] = 0;
					colSize.Set(Text::StrToUInt32(&typeName[8]));
					typeName[i] = ')';
				}
				else
				{
					colSize.Set(Text::StrToUInt32(&typeName[8]));
				}
			}
			else
			{
				colSize.Set(0);
			}
			return DB::DBUtil::CT_VarUTF32Char;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("char")))
		{
			if (typeName[4] == '(')
			{
				i = Text::StrIndexOfChar(typeName, ')');
				if (i != INVALID_INDEX)
				{
					typeName[i] = 0;
					colSize.Set(Text::StrToUInt32(&typeName[5]));
					typeName[i] = ')';
				}
				else
				{
					colSize.Set(Text::StrToUInt32(&typeName[5]));
				}
			}
			else
			{
				colSize.Set(0);
			}
			return DB::DBUtil::CT_UTF32Char;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("bigint")))
		{
			if (Text::StrIndexOfC(typeName, typeNameLen, UTF8STRC("unsigned")) == INVALID_INDEX)
			{
				colSize.Set(21);
				return DB::DBUtil::CT_Int64;
			}
			else
			{
				colSize.Set(20);
				return DB::DBUtil::CT_UInt64;
			}
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("int")))
		{
			if (Text::StrIndexOfC(typeName, typeNameLen, UTF8STRC("unsigned")) == INVALID_INDEX)
			{
				colSize.Set(11);
				return DB::DBUtil::CT_Int32;
			}
			else
			{
				colSize.Set(10);
				return DB::DBUtil::CT_UInt32;
			}
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("smallint")))
		{
			if (Text::StrIndexOfC(typeName, typeNameLen, UTF8STRC("unsigned")) == INVALID_INDEX)
			{
				colSize.Set(6);
				return DB::DBUtil::CT_Int16;
			}
			else
			{
				colSize.Set(5);
				return DB::DBUtil::CT_UInt16;
			}
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("time")))
		{
			if (typeName[4] == '(')
			{
				i = Text::StrIndexOfChar(typeName, ')');
				if (i != INVALID_INDEX)
				{
					typeName[i] = 0;
					colSize.Set(Text::StrToUInt32(&typeName[5]));
					typeName[i] = ')';
				}
				else
				{
					colSize.Set(Text::StrToUInt32(&typeName[5]));
				}
			}
			else
			{
				colSize.Set(0);
			}
			return DB::DBUtil::CT_DateTime;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("datetime")))
		{
			if (typeName[8] == '(')
			{
				i = Text::StrIndexOfChar(typeName, ')');
				if (i != INVALID_INDEX)
				{
					typeName[i] = 0;
					colSize.Set(Text::StrToUInt32(&typeName[9]));
					typeName[i] = ')';
				}
				else
				{
					colSize.Set(Text::StrToUInt32(&typeName[9]));
				}
			}
			else
			{
				colSize.Set(0);
			}
			return DB::DBUtil::CT_DateTime;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("timestamp")))
		{
			if (typeName[9] == '(')
			{
				i = Text::StrIndexOfChar(typeName, ')');
				if (i != INVALID_INDEX)
				{
					typeName[i] = 0;
					colSize.Set(Text::StrToUInt32(&typeName[10]));
					typeName[i] = ')';
				}
				else
				{
					colSize.Set(Text::StrToUInt32(&typeName[10]));
				}
			}
			else
			{
				colSize.Set(0);
			}
			return DB::DBUtil::CT_DateTime;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("date")))
		{
			colSize.Set(0);
			return DB::DBUtil::CT_Date;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("double")))
		{
			colSize.Set(8);
			return DB::DBUtil::CT_Double;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("float")))
		{
			colSize.Set(4);
			return DB::DBUtil::CT_Float;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("longtext")))
		{
			colSize.Set(0xffffffff);
			return DB::DBUtil::CT_VarUTF32Char;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("mediumtext")))
		{
			colSize.Set(0xffffff);
			return DB::DBUtil::CT_VarUTF32Char;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("text")))
		{
			colSize.Set(65535);
			return DB::DBUtil::CT_VarUTF32Char;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("numeric")) || Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("decimal")))
		{
			if (typeName[7] == '(')
			{
				i = Text::StrIndexOfChar(typeName, ')');
				if (i != INVALID_INDEX)
					typeName[i] = 0;
				i = Text::StrIndexOfChar(typeName, ',');
				if (i != INVALID_INDEX)
				{
					typeName[i] = 0;
					colSize.Set(Text::StrToUInt32(&typeName[8]));
					colDP.Set(Text::StrToUInt32(&typeName[i + 1]));
				}
				else
				{
					colSize.Set(Text::StrToUInt32(&typeName[8]));
				}
			}
			else
			{
				colSize.Set(0);
			}
			return DB::DBUtil::CT_Decimal;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("tinyint(1) unsigned")))
		{
			colSize.Set(1);
			return DB::DBUtil::CT_Bool;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("tinyint unsigned")))
		{
			colSize.Set(1);
			return DB::DBUtil::CT_Bool;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("tinyint(1)")))
		{
			colSize.Set(1);
			return DB::DBUtil::CT_Bool;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("bit(1)")))
		{
			colSize.Set(1);
			return DB::DBUtil::CT_Bool;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("bit")))
		{
			colSize.Set(1);
			return DB::DBUtil::CT_Bool;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("tinyint(3) unsigned")))
		{
			colSize.Set(3);
			return DB::DBUtil::CT_Byte;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("tinyint(2)")))
		{
			colSize.Set(2);
			return DB::DBUtil::CT_Byte;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("tinyint(3)")))
		{
			colSize.Set(3);
			return DB::DBUtil::CT_Int16;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("tinyint(4)")))
		{
			colSize.Set(4);
			return DB::DBUtil::CT_Int16;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("tinyint(4) unsigned")))
		{
			colSize.Set(4);
			return DB::DBUtil::CT_UInt16;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("bit(1)")))
		{
			colSize.Set(1);
			return DB::DBUtil::CT_Bool;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("geometry")))
		{
			return DB::DBUtil::CT_Vector;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("mediumblob")))
		{
			colSize.Set(0xffffff);
			return DB::DBUtil::CT_Binary;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("blob")))
		{
			colSize.Set(0xffffffff);
			return DB::DBUtil::CT_Binary;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("longblob")))
		{
			colSize.Set(0xffffffff);
			return DB::DBUtil::CT_Binary;
		}
		else
		{
			colSize.Set(0);
			return DB::DBUtil::CT_Unknown;
		}
	}
	else if (sqlType == DB::SQLType::MSSQL)
	{
		if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("varchar")))
		{
			return DB::DBUtil::CT_VarUTF8Char;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("text")))
		{
			colSize.Set(0x7FFFFFFF);
			return DB::DBUtil::CT_VarUTF8Char;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("char")))
		{
			return DB::DBUtil::CT_UTF8Char;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("int")))
		{
			return DB::DBUtil::CT_Int32;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("datetime")))
		{
			colSize.Set(3);
			return DB::DBUtil::CT_DateTime;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("time")))
		{
			if (colSize.Get() >= 10 && colSize.Get() <= 16)
			{
				colSize.Set(colSize.Get() - 9);
			}
			else if (colSize.Get() == 8)
			{
				colSize.Set(0);
			}
			else
			{
				colSize.Set(7);
			}
			return DB::DBUtil::CT_DateTime;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("datetime2")))
		{
			if (typeName[9] == '(')
			{
				i = Text::StrIndexOfChar(typeName, ')');
				if (i != INVALID_INDEX)
				{
					typeName[i] = 0;
					colSize.Set(Text::StrToUInt32(&typeName[10]));
					typeName[i] = ')';
				}
				else
				{
					colSize.Set(Text::StrToUInt32(&typeName[10]));
				}
			}
			else
			{
				colSize.Set(7);
			}
			colSize.Set(7);
			return DB::DBUtil::CT_DateTime;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("datetimeoffset")))
		{
			if (typeName[14] == '(')
			{
				i = Text::StrIndexOfChar(typeName, ')');
				if (i != INVALID_INDEX)
				{
					typeName[i] = 0;
					colSize.Set(Text::StrToUInt32(&typeName[15]));
					typeName[i] = ')';
				}
				else
				{
					colSize.Set(Text::StrToUInt32(&typeName[15]));
				}
			}
			else
			{
				colSize.Set(7);
			}
			return DB::DBUtil::CT_DateTimeTZ;
		}
		else if (Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("numeric")) || Text::StrStartsWithC(typeName, typeNameLen, UTF8STRC("decimal")))
		{
			if (typeName[7] == '(')
			{
				i = Text::StrIndexOfChar(typeName, ')');
				if (i != INVALID_INDEX)
					typeName[i] = 0;
				i = Text::StrIndexOfChar(typeName, ',');
				if (i != INVALID_INDEX)
				{
					typeName[i] = 0;
					colSize.Set(Text::StrToUInt32(&typeName[8]));
					colDP.Set(Text::StrToUInt32(&typeName[i + 1]));
				}
				else
				{
					colSize.Set(Text::StrToUInt32(&typeName[8]));
				}
			}
			return DB::DBUtil::CT_Decimal;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("float")))
		{
			return DB::DBUtil::CT_Double;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("real")))
		{
			return DB::DBUtil::CT_Float;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("bit")))
		{
			return DB::DBUtil::CT_Bool;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("bigint")))
		{
			return DB::DBUtil::CT_Int64;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("smallint")))
		{
			return DB::DBUtil::CT_Int16;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("tinyint")))
		{
			return DB::DBUtil::CT_Byte;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("nvarchar")))
		{
			return DB::DBUtil::CT_VarUTF16Char;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("ntext")))
		{
			colSize.Set(0x3FFFFFFF);
			return DB::DBUtil::CT_VarUTF16Char;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("nchar")))
		{
			return DB::DBUtil::CT_UTF16Char;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("numeric")))
		{
			return DB::DBUtil::CT_Double;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("geometry")))
		{
			return DB::DBUtil::CT_Vector;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("geography")))
		{
			return DB::DBUtil::CT_Vector;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("date")))
		{
			return DB::DBUtil::CT_Date;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("sysname")))
		{
			colSize.Set(128);
			return DB::DBUtil::CT_VarUTF16Char;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("binary")))
		{
			return DB::DBUtil::CT_Binary;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("varbinary")))
		{
			return DB::DBUtil::CT_Binary;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("image")))
		{
			colSize.Set(0x7fffffff);
			return DB::DBUtil::CT_Binary;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("uniqueidentifier")))
		{
			return DB::DBUtil::CT_UUID;
		}
		else if (Text::StrEqualsC(typeName, typeNameLen, UTF8STRC("xml")))
		{
			colSize.Set(1073741823);
			return DB::DBUtil::CT_VarUTF16Char;
		}
		else
		{
			return DB::DBUtil::CT_Unknown;
		}
	}
	else if (sqlType == DB::SQLType::SQLite)
	{
		if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("INTEGER")))
		{
			colSize.Set(4);
			return DB::DBUtil::CT_Int32;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("INT")))
		{
			colSize.Set(4);
			return DB::DBUtil::CT_Int32;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("SMALLINT")))
		{
			colSize.Set(2);
			return DB::DBUtil::CT_Int16;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("MEDIUMINT")))
		{
			colSize.Set(2);
			return DB::DBUtil::CT_Int16;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("TINYINT")))
		{
			colSize.Set(1);
			return DB::DBUtil::CT_Byte;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("BIGINT")))
		{
			colSize.Set(8);
			return DB::DBUtil::CT_Int64;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("INT2")))
		{
			colSize.Set(2);
			return DB::DBUtil::CT_Int16;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("INT8")))
		{
			colSize.Set(8);
			return DB::DBUtil::CT_Int64;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("REAL")))
		{
			colSize.Set(8);
			return DB::DBUtil::CT_Double;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("DOUBLE")))
		{
			colSize.Set(8);
			return DB::DBUtil::CT_Double;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("DATE")))
		{
			colSize.Set(3);
			return DB::DBUtil::CT_Date;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("DATETIME")))
		{
			colSize.Set(3);
			return DB::DBUtil::CT_DateTime;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("BLOB")))
		{
			colSize.Set(2147483647);
			return DB::DBUtil::CT_Binary;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("TEXT")))
		{
			colSize.Set(2147483647);
			return DB::DBUtil::CT_VarUTF8Char;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("VARCHAR")))
		{
			colSize.Set(2147483647);
			return DB::DBUtil::CT_VarUTF8Char;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("POINT")))
		{
			colSize.Set((UIntOS)DB::ColDef::GeometryType::Point);
			return DB::DBUtil::CT_Vector;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("LINESTRING")))
		{
			colSize.Set((UIntOS)DB::ColDef::GeometryType::Polyline);
			return DB::DBUtil::CT_Vector;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("POLYGON")))
		{
			colSize.Set((UIntOS)DB::ColDef::GeometryType::Polygon);
			return DB::DBUtil::CT_Vector;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("MULTIPOLYGON")))
		{
			colSize.Set((UIntOS)DB::ColDef::GeometryType::MultiPolygon);
			return DB::DBUtil::CT_Vector;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("GEOMETRY")))
		{
			colSize.Set((UIntOS)DB::ColDef::GeometryType::Any);
			return DB::DBUtil::CT_Vector;
		}
		else if (Text::StrEqualsICaseC(typeName, typeNameLen, UTF8STRC("BOOLEAN")))
		{
			colSize.Set(1);
			return DB::DBUtil::CT_Byte;
		}
		else
		{
			colSize.Set(0);
			return DB::DBUtil::CT_Unknown;
		}
	}
	else
	{
		return DB::DBUtil::CT_Unknown;
	}
}

UnsafeArray<UTF8Char> DB::DBUtil::ColTypeGetString(UnsafeArray<UTF8Char> sbuff, DB::DBUtil::ColType colType, UIntOS colSize, UIntOS colDP)
{
	switch (colType)
	{
	case DB::DBUtil::CT_UInt32:
		return Text::StrConcatC(sbuff, UTF8STRC("UNSIGNED INTEGER"));
	case DB::DBUtil::CT_Int32:
		return Text::StrConcatC(sbuff, UTF8STRC("INTEGER"));
	case DB::DBUtil::CT_UTF8Char:
		return Text::StrConcatC(Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("CHAR(")), colSize), UTF8STRC(")"));
	case DB::DBUtil::CT_UTF16Char:
		return Text::StrConcatC(Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("UTF16CHAR(")), colSize), UTF8STRC(")"));
	case DB::DBUtil::CT_UTF32Char:
		return Text::StrConcatC(Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("UTF32CHAR(")), colSize), UTF8STRC(")"));
	case DB::DBUtil::CT_VarUTF8Char:
		return Text::StrConcatC(Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("VARCHAR(")), colSize), UTF8STRC(")"));
	case DB::DBUtil::CT_VarUTF16Char:
		return Text::StrConcatC(Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("VARUTF16CHAR(")), colSize), UTF8STRC(")"));
	case DB::DBUtil::CT_VarUTF32Char:
		return Text::StrConcatC(Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("VARUTF32CHAR(")), colSize), UTF8STRC(")"));
	case DB::DBUtil::CT_Date:
		return Text::StrConcatC(sbuff, UTF8STRC("DATE"));
	case DB::DBUtil::CT_DateTime:
		return Text::StrConcatC(Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("DATETIME(")), colSize), UTF8STRC(")"));
	case DB::DBUtil::CT_DateTimeTZ:
		return Text::StrConcatC(Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("DATETIMETZ(")), colSize), UTF8STRC(")"));
	case DB::DBUtil::CT_Double:
		return Text::StrConcatC(sbuff, UTF8STRC("DOUBLE"));
	case DB::DBUtil::CT_Float:
		return Text::StrConcatC(sbuff, UTF8STRC("FLOAT"));
	case DB::DBUtil::CT_Decimal:
		return Text::StrConcatC(Text::StrUIntOS(Text::StrConcatC(Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("DECIMAL(")), colSize), UTF8STRC(",")), colDP), UTF8STRC(")"));
	case DB::DBUtil::CT_Bool:
		return Text::StrConcatC(sbuff, UTF8STRC("BIT"));
	case DB::DBUtil::CT_Byte:
		return Text::StrConcatC(sbuff, UTF8STRC("TINYINT"));
	case DB::DBUtil::CT_Int16:
		return Text::StrConcatC(sbuff, UTF8STRC("SMALLINT"));
	case DB::DBUtil::CT_Int64:
		return Text::StrConcatC(sbuff, UTF8STRC("BIGINT"));
	case DB::DBUtil::CT_UInt16:
		return Text::StrConcatC(sbuff, UTF8STRC("UNSIGNED SMALLINT"));
	case DB::DBUtil::CT_UInt64:
		return Text::StrConcatC(sbuff, UTF8STRC("UNSIGNED BIGINT"));
	case DB::DBUtil::CT_Binary:
		return Text::StrConcatC(Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("BINARY(")), colSize), UTF8STRC(")"));
	case DB::DBUtil::CT_Vector:
		if (colDP == 0 && colSize == 0)
			return Text::StrConcatC(sbuff, UTF8STRC("GEOMETRY"));
		else
		{
			sbuff = Text::StrConcatC(sbuff, UTF8STRC("GEOMETRY("));
			sbuff = DB::ColDef::GeometryTypeGetName((DB::ColDef::GeometryType)colSize).ConcatTo(sbuff);
			*sbuff++ = ',';
			sbuff = Text::StrUIntOS(sbuff, colDP);
			return Text::StrConcatC(sbuff, UTF8STRC(")"));
		}
	case DB::DBUtil::CT_UUID:
		return Text::StrConcatC(sbuff, UTF8STRC("UUID"));
	case DB::DBUtil::CT_Unknown:
	default:
		return Text::StrConcatC(Text::StrUIntOS(Text::StrConcatC(sbuff, UTF8STRC("UNKNOWN(")), colSize), UTF8STRC(")"));
	}
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBCharset(UnsafeArray<UTF8Char> sqlstr, Charset charset, SQLType sqlType)
{
	switch (charset)
	{
	default:
	case Charset::UTF8:
		return Text::StrConcatC(sqlstr, UTF8STRC("utf8"));
	case Charset::UTF8MB4:
		if (sqlType == SQLType::MySQL)
			return Text::StrConcatC(sqlstr, UTF8STRC("utf8mb4"));
		else
			return Text::StrConcatC(sqlstr, UTF8STRC("utf8"));
	case Charset::Latin1:
		return Text::StrConcatC(sqlstr, UTF8STRC("latin1"));
	}
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBCollationName(UnsafeArray<UTF8Char> sqlstr, Charset charset, Language lang, SQLType sqlType, OutParam<Bool> requireAS)
{
	requireAS.Set(false);
	sqlstr = SDBCharset(sqlstr, charset, sqlType);
	switch (lang)
	{
	default:
	case Language::General:
		sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("_general"));
		break;
	case Language::Swedish:
		sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("_swedish"));
		break;
	case Language::Unicode0900:
		sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("_0900"));
		requireAS.Set(true);
		break;
	}
	return sqlstr;
}

UnsafeArray<UTF8Char> DB::DBUtil::SDBCollation(UnsafeArray<UTF8Char> sqlstr, NN<const Collation> collation, SQLType sqlType)
{
	if (sqlType == SQLType::MySQL)
	{
		Bool requireAS;
		sqlstr = SDBCollationName(sqlstr, collation->charset, collation->lang, sqlType, requireAS);
		if (requireAS)
		{
			if (collation->accentSensitive)
				sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("_as"));
			else
				sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("_ai"));
		}
		if (collation->caseSensitive)
			sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("_cs"));
		else
			sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("_ci"));
		return sqlstr;
	}
	else if (sqlType == SQLType::MSSQL)
	{
		Bool requireAS;
		sqlstr = SDBCollationName(sqlstr, collation->charset, collation->lang, sqlType, requireAS);
		if (collation->caseSensitive)
			sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("_cs"));
		else
			sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("_ci"));
		if (collation->accentSensitive)
			sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("_as"));
		else
			sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("_ai"));
		if (collation->kanaSensitive)
			sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("_ks"));
		if (collation->widthSensitive)
			sqlstr = Text::StrConcatC(sqlstr, UTF8STRC("_ws"));
		return sqlstr;
	}
	else
	{
		return sqlstr;
	}
}

Bool DB::DBUtil::CollationParseMySQL(Text::CStringNZ collName, NN<Collation> collation)
{
	UIntOS i;
	UTF8Char sbuff[128];
	UnsafeArray<UTF8Char> sptr;
	if (collName.leng > 127)
		return false;
	sptr = collName.ConcatTo(sbuff);
	collation->accentSensitive = false;
	collation->caseSensitive = false;
	collation->kanaSensitive = false;
	collation->widthSensitive = false;
	while (true)
	{
		if (Text::StrEndsWithICaseC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("_ws")))
		{
			collation->widthSensitive = true;
			sptr -= 3;
			*sptr = 0;
			continue;
		}
		if (Text::StrEndsWithICaseC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("_ks")))
		{
			collation->kanaSensitive = true;
			sptr -= 3;
			*sptr = 0;
			continue;
		}
		if (Text::StrEndsWithICaseC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("_cs")))
		{
			collation->caseSensitive = true;
			sptr -= 3;
			*sptr = 0;
			continue;
		}
		if (Text::StrEndsWithICaseC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("_ci")))
		{
			collation->caseSensitive = false;
			sptr -= 3;
			*sptr = 0;
			continue;
		}
		if (Text::StrEndsWithICaseC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("_as")))
		{
			collation->accentSensitive = true;
			sptr -= 3;
			*sptr = 0;
			continue;
		}
		if (Text::StrEndsWithICaseC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("_ai")))
		{
			collation->accentSensitive = false;
			sptr -= 3;
			*sptr = 0;
			continue;
		}
		break;
	}
	if (Text::StrStartsWithICaseC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("utf8_")))
	{
		i = 5;
		collation->charset = Charset::UTF8;
	}
	else if (Text::StrStartsWithICaseC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("utf8mb4_")))
	{
		i = 8;
		collation->charset = Charset::UTF8MB4;
	}
	else if (Text::StrStartsWithICaseC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("utf8mb3_")))
	{
		i = 8;
		collation->charset = Charset::UTF8;
	}
	else if (Text::StrStartsWithICaseC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("latin1_")))
	{
		i = 7;
		collation->charset = Charset::Latin1;
	}
	else
	{
		return false;
	}

	if (Text::StrEqualsICaseC(&sbuff[i], (UIntOS)(sptr - &sbuff[i]), UTF8STRC("general")))
	{
		collation->lang = Language::General;	
	}
	else if (Text::StrEqualsICaseC(&sbuff[i], (UIntOS)(sptr - &sbuff[i]), UTF8STRC("0900")))
	{
		collation->lang = Language::Unicode0900;	
	}
	else if (Text::StrEqualsICaseC(&sbuff[i], (UIntOS)(sptr - &sbuff[i]), UTF8STRC("swedish")))
	{
		collation->lang = Language::Swedish;	
	}
	else
	{
		return false;
	}
	return true;
}

UnsafeArray<UTF8Char> DB::DBUtil::DB2FieldName(UnsafeArray<UTF8Char> fieldNameBuff, UnsafeArray<const UTF8Char> dbName)
{
	Bool nextUpper = false;
	UTF8Char c;
	while (true)
	{
		c = *dbName++;
		if (c == 0)
		{
			break;
		}
		else if (c == '_')
		{
			nextUpper = true;
		}
		else if (nextUpper)
		{
			nextUpper = false;
			*fieldNameBuff++ = Text::CharUtil::ToUpper(c);
		}
		else
		{
			*fieldNameBuff++ = Text::CharUtil::ToLower(c);
		}
	}
	*fieldNameBuff = 0;
	return fieldNameBuff;
}

UnsafeArray<UTF8Char> DB::DBUtil::Field2DBName(UnsafeArray<UTF8Char> dbNameBuff, Optional<Text::String> fieldName)
{
	NN<Text::String> s;
	if (fieldName.SetTo(s))
	{
		return Field2DBName(dbNameBuff, s->v);
	}
	return dbNameBuff;
}

UnsafeArray<UTF8Char> DB::DBUtil::Field2DBName(UnsafeArray<UTF8Char> dbNameBuff, UnsafeArray<const UTF8Char> fieldName)
{
	Bool isFirst = true;
	UTF8Char c;
	while (true)
	{
		c = *fieldName++;
		if (c == 0)
		{
			break;
		}
		else if (c >= 'A' && c <= 'Z')
		{
			if (isFirst)
			{
				*dbNameBuff++ = (UTF8Char)(c + 0x20);
				isFirst = false;
			}
			else
			{
				*dbNameBuff++ = '_';
				*dbNameBuff++ = (UTF8Char)(c + 0x20);
			}
		}
		else
		{
			*dbNameBuff++ = c;
			isFirst = false;
		}
	}
	*dbNameBuff = 0;
	return dbNameBuff;
}

Bool DB::DBUtil::HasSchema(SQLType sqlType)
{
	return (sqlType == SQLType::MSSQL || sqlType == SQLType::Oracle || sqlType == SQLType::PostgreSQL);
}

Bool DB::DBUtil::IsNo3DGeometry(SQLType sqlType)
{
	return sqlType == SQLType::MySQL;
}

Text::CStringZ DB::SQLTypeGetName(SQLType val)
{
	switch (val)
	{
	default:
	case SQLType::Unknown:
		return CSTR("Unknown");
	case SQLType::MSSQL:
		return CSTR("MSSQL");
	case SQLType::MySQL:
		return CSTR("MySQL");
	case SQLType::MySQLU8MB4:
		return CSTR("MySQLU8MB4");
	case SQLType::Oracle:
		return CSTR("Oracle");
	case SQLType::Access:
		return CSTR("Access");
	case SQLType::SQLite:
		return CSTR("SQLite");
	case SQLType::WBEM:
		return CSTR("WBEM");
	case SQLType::MDBTools:
		return CSTR("MDBTools");
	case SQLType::PostgreSQL:
		return CSTR("PostgreSQL");
	}
}
