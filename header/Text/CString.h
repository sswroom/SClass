#ifndef _SM_TEXT_CSTRING
#define _SM_TEXT_CSTRING
#include "UnsafeArrayOpt.h"
#include "Text/StringBase.h"
//#define DEBUGNULL
#if defined(DEBUGNULL)
namespace
{
#include <stdio.h>
}
#endif

#define CSTR(str) Text::CStringZ(UTF8STRC(str))
#if defined(DEBUGNULL)
#define CSTRP(str, strEnd) Text::CStringNZ::FromPtrD(str, strEnd, __FILE__, __LINE__)
#else
#define CSTRP(str, strEnd) Text::CStringNZ((str), (UIntOS)((strEnd) - (str)))
#endif
#define CSTRZP(str, strEnd) Text::CStringZ((str), (UIntOS)((strEnd) - (str)))
#define CSTRPZ(str, strEnd) ((strEnd == 0)?CSTR(""):Text::CStringNZ(str, (UIntOS)((strEnd) - (str))))

namespace Text
{
	struct CStringZ;
	struct CStringNZ;
	struct CString
	{
		UnsafeArrayOpt<const UTF8Char> v;
		UIntOS leng;

		CString() = default;

		CString(std::nullptr_t)
		{
			this->v = UnsafeArray<const UTF8Char>::FromPtrNoCheck(0);
			this->leng = 0;
		}
		CString(IntOS) = delete;

		CString(CStringZ);
		CString(UnsafeArrayOpt<const UTF8Char> v, UIntOS leng)
		{
			this->v = v.Ptr();
			this->leng = leng;
		}

		static CString FromPtr(UnsafeArrayOpt<const UTF8Char> v)
		{
			UnsafeArray<const UTF8Char> nnv;
			if (!v.SetTo(nnv))
			{
				return CString(nullptr, 0);
			}
			return CString(nnv, Text::StrCharCnt(nnv));
		}

		Bool IsNull() const
		{
			return this->v.IsNull();
		}

		Bool NotNull() const
		{
			return this->v.NotNull();
		}

		Bool operator==(Text::CString cstr) const
		{
			return this->v == cstr.v && this->leng == cstr.leng;
		}

		FORCEINLINE Bool SetTo(CStringZ &cstr) const;
		FORCEINLINE CStringZ OrEmpty() const;
		FORCEINLINE CStringZ Or(CStringZ cstr) const;
	};

	struct CStringOptNZ
	{
		UnsafeArrayOpt<const UTF8Char> v;
		UIntOS leng;

		CStringOptNZ() = default;

		CStringOptNZ(std::nullptr_t)
		{
			this->v = UnsafeArray<const UTF8Char>::FromPtrNoCheck(0);
			this->leng = 0;
		}
		CStringOptNZ(IntOS) = delete;

		CStringOptNZ(CStringNZ);
		CStringOptNZ(CString);
		CStringOptNZ(UnsafeArrayOpt<const UTF8Char> v, UIntOS leng)
		{
			this->v = v.Ptr();
			this->leng = leng;
		}

		static CStringOptNZ FromPtr(UnsafeArrayOpt<const UTF8Char> v)
		{
			UnsafeArray<const UTF8Char> nnv;
			if (!v.SetTo(nnv))
			{
				return CStringOptNZ(nullptr, 0);
			}
			return CStringOptNZ(nnv, Text::StrCharCnt(nnv));
		}

		Bool IsNull() const
		{
			return this->v.IsNull();
		}

		Bool NotNull() const
		{
			return this->v.NotNull();
		}

		Bool operator==(Text::CStringOptNZ cstr) const
		{
			return this->v == cstr.v && this->leng == cstr.leng;
		}

		FORCEINLINE Bool SetTo(CStringNZ &cstr) const;
		Bool SetTo(CStringZ &cstr) const = delete;
		FORCEINLINE CStringNZ OrEmpty() const;
		FORCEINLINE CStringNZ Or(CStringNZ cstr) const;
	};

	// Some inherited StringBase operations still require a null-terminated input.
	struct CStringNZ : public StringBase<const UTF8Char>
	{
		CStringNZ() = default;
		CStringNZ(UnsafeArray<const UTF8Char> v, UIntOS leng)
		{
			this->v = v;
			this->leng = leng;
		}

		static CStringNZ FromPtr(UnsafeArray<const UTF8Char> v)
		{
			return CStringNZ(v, Text::StrCharCnt(v));
		}

		CStringNZ Substring(UIntOS index) const
		{
			if (index >= this->leng)
			{
				return CStringNZ(this->v, 0);
			}
			else
			{
				return CStringNZ(this->v + index, this->leng - index);
			}
		}

		CStringNZ Substring(UIntOS index, UIntOS length) const
		{
			if (index >= this->leng)
			{
				return CStringNZ(this->v, 0);
			}
			else if (length > this->leng - index)
			{
				return CStringNZ(this->v + index, this->leng - index);
			}
			else
			{
				return CStringNZ(this->v + index, length);
			}
		}

		CStringNZ LTrim() const
		{
			UIntOS i = 0;
			while (i < this->leng)
			{
				if (this->v[i] != ' ' && this->v[i] != '\t')
					break;
				i++;
			}
			return CStringNZ(this->v + i, this->leng - i);
		}

		UIntOS Split(UnsafeArray<Text::CStringNZ> arr, UIntOS maxCount, UTF8Char separator) const
		{
			if (maxCount <= 1)
			{
				arr[0] = *this;
				return 1;
			}
			UIntOS i = 0;
			UIntOS start = 0;
			UIntOS count = 1;
			while (i < this->leng)
			{
				if (this->v[i] == separator)
				{
					arr[count - 1] = CStringNZ(this->v + start, i - start);
					start = i + 1;
					count++;
					if (count >= maxCount)
						break;
				}
				i++;
			}
			arr[count - 1] = CStringNZ(this->v + start, this->leng - start);
			return count;
		}

		UIntOS SplitTrim(UnsafeArray<Text::CStringNZ> arr, UIntOS maxCount, UTF8Char separator) const
		{
			UIntOS count = this->Split(arr, maxCount, separator);
			UIntOS i = count;
			while (i-- > 0)
			{
				arr[i] = arr[i].TrimNZ();
			}
			return count;
		}

		UIntOS SplitWSP(UnsafeArray<Text::CStringNZ> arr, UIntOS maxCount) const
		{
			if (maxCount <= 1)
			{
				arr[0] = *this;
				return 1;
			}
			UIntOS i = 0;
			UIntOS start = 0;
			UIntOS count = 1;
			while (i < this->leng)
			{
				if (this->v[i] == ' ' || this->v[i] == '\t')
				{
					arr[count - 1] = CStringNZ(this->v + start, i - start);
					start = i + 1;
					count++;
					if (count >= maxCount)
						break;
				}
				i++;
			}
			arr[count - 1] = CStringNZ(this->v + start, this->leng - start);
			return count;
		}

		CStringNZ TrimNZ() const
		{
			UIntOS i = 0;
			UIntOS j = this->leng;
			while (i < j && (this->v[i] == ' ' || this->v[i] == '\t' || this->v[i] == '\n' || this->v[i] == '\r' || this->v[i] == '\f'))
				i++;
			while (j > i && (this->v[j - 1] == ' ' || this->v[j - 1] == '\t' || this->v[j - 1] == '\n' || this->v[j - 1] == '\r' || this->v[j - 1] == '\f'))
				j--;
			return CStringNZ(this->v + i, j - i);
		}
	};

	struct CStringZ : public CStringNZ
	{
		CStringZ() = default;

		// v[leng] must be a null terminator.
		CStringZ(UnsafeArray<const UTF8Char> v, UIntOS leng) : CStringNZ(v, leng)
		{
		}

		static CStringZ FromPtr(UnsafeArray<const UTF8Char> v)
		{
			return CStringZ(v, Text::StrCharCnt(v));
		}

		CStringZ Substring(UIntOS index) const
		{
			if (index >= this->leng)
				return CStringZ(this->v + this->leng, 0);
			return CStringZ(this->v + index, this->leng - index);
		}

		CStringNZ Substring(UIntOS index, UIntOS leng) const
		{
			if (index >= this->leng)
				return CStringNZ(this->v + this->leng, 0);
			if (index + leng > this->leng)
				leng = this->leng - index;
			return CStringNZ(this->v + index, leng);
		}

		CStringZ LTrim() const
		{
			UIntOS i = 0;
			while (i < this->leng && (this->v[i] == ' ' || this->v[i] == '\t'))
				i++;
			return CStringZ(this->v + i, this->leng - i);
		}
	};

	FORCEINLINE CString::CString(Text::CStringZ cstr)
	{
		this->v = cstr.v;
		this->leng = cstr.leng;
	}

	FORCEINLINE Bool CString::SetTo(CStringZ &cstr) const
	{
		UnsafeArray<const UTF8Char> nnv;
		if (this->v.SetTo(nnv))
		{
			cstr.v = nnv;
			cstr.leng = this->leng;
			return true;			
		}
		return false;
	}

	FORCEINLINE CStringZ CString::OrEmpty() const
	{
		UnsafeArray<const UTF8Char> nnv;
		if (this->v.SetTo(nnv))
			return CStringZ(nnv, this->leng);
		else
			return CSTR("");
	}

	FORCEINLINE CStringZ CString::Or(CStringZ cstr) const
	{
		UnsafeArray<const UTF8Char> nnv;
		if (this->v.SetTo(nnv))
			return CStringZ(nnv, this->leng);
		else
			return cstr;
	}


	FORCEINLINE CStringOptNZ::CStringOptNZ(Text::CStringNZ cstr)
	{
		this->v = cstr.v;
		this->leng = cstr.leng;
	}

	FORCEINLINE CStringOptNZ::CStringOptNZ(Text::CString cstr)
	{
		this->v = cstr.v;
		this->leng = cstr.leng;
	}

	FORCEINLINE Bool CStringOptNZ::SetTo(CStringNZ &cstr) const
	{
		UnsafeArray<const UTF8Char> nnv;
		if (this->v.SetTo(nnv))
		{
			cstr.v = nnv;
			cstr.leng = this->leng;
			return true;			
		}
		return false;
	}

	FORCEINLINE CStringNZ CStringOptNZ::OrEmpty() const
	{
		UnsafeArray<const UTF8Char> nnv;
		if (this->v.SetTo(nnv))
			return CStringNZ(nnv, this->leng);
		else
			return CSTR("");
	}

	FORCEINLINE CStringNZ CStringOptNZ::Or(CStringNZ cstr) const
	{
		UnsafeArray<const UTF8Char> nnv;
		if (this->v.SetTo(nnv))
			return CStringNZ(nnv, this->leng);
		else
			return cstr;
	}

	FORCEINLINE UnsafeArray<UTF8Char> StrCSVJoinC(UnsafeArray<UTF8Char> oriStr, UnsafeArray<Text::CStringOptNZ> strs, UIntOS nStrs)
	{
		UIntOS i = 0;
		Text::CStringNZ cstr;
		UnsafeArray<const UTF8Char> sptr;
		UIntOS len;
		UTF8Char c;
		while (i < nStrs)
		{
			if (i)
				*oriStr++ = ',';
			*oriStr++ = '"';
			if (strs[i].SetTo(cstr))
			{
				sptr = cstr.v;
				len = cstr.leng;
				while (len-- > 0)
				{
					c = *sptr++;
					if (c != 0)
					{
						if (c == '"')
						{
							*oriStr++ = '"';
						}
						*oriStr++ = c;
					}
				}
			}
			*oriStr++ = '"';
			i++;
		}
		*oriStr = 0;
		return oriStr;
	}
#if defined(DEBUGNULL)
	static CStringNZ FromPtrD(UnsafeArray<const UTF8Char> str, UnsafeArrayOpt<const UTF8Char> strEnd, const Char *fileName, UInt32 lineNum)
	{
		UnsafeArray<const UTF8Char> nnstrEnd;
		if (!strEnd.SetTo(nnstrEnd))
		{
			printf("CSTRP found null at %s (%d)\r\n", fileName, lineNum);
			return CSTR("");
		}
		return CStringNZ(str, (UIntOS)(nnstrEnd - str));
	}
#endif
}
#endif
