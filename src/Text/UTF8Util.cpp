#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/CString.h"
#include "Text/UTF8Util.h"

Bool Text::UTF8Util::ValidStr(Text::CStringNZ s)
{
	Bool valid = true;
	UTF8Char c;
	UnsafeArray<const UTF8Char> sArr = s.v;
	UIntOS len = s.leng;
	while (len-- > 0)
	{
		c = *sArr++;
		if (c == 0)
		{
			valid = false;
			break;
		}
		else if (c < 0x80)
		{

		}
		else if (c < 0xc0)
		{
			valid = false;
			break;
		}
		else if (c < 0xe0)
		{
			if (len < 1)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
		}
		else if (c < 0xf0)
		{
			if (len < 2)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
		}
		else if (c < 0xf8)
		{
			if (len < 3)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
		}
		else if (c < 0xfc)
		{
			if (len < 4)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
		}
		else if (c < 0xfe)
		{
			if (len < 5)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
			{
				valid = false;
				break;
			}
		}
		else
		{
			valid = false;
			break;
		}
	}
	return valid;
}

Bool Text::UTF8Util::IsUTF8MB3(Text::CStringNZ s)
{
	UTF8Char c;
	UnsafeArray<const UTF8Char> sArr = s.v;
	UIntOS len = s.leng;
	while (len-- > 0)
	{
		c = *sArr++;
		if (c == 0)
			return false;
		else if (c < 0x80)
		{
		}
		else if (c < 0xc0)
			return false;
		else if (c < 0xe0)
		{
			if (len < 1)
				return false;
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
				return false;
		}
		else if (c < 0xf0)
		{
			if (len < 2)
				return false;
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
				return false;
			c = *sArr++;
			if ((c & 0xc0) != 0x80)
				return false;
		}
		else
			return false;
	}
	return true;
}
