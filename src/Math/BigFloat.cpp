#include "Stdafx.h"
#include "MyMemory.h"
#include "Text/MyString.h"
#include "Math/BigFloat.h"
#include "Math/BigIntUtil.h"

static Int32 BigFloatCompareUInt(UnsafeArray<UIntOS> val1, UnsafeArray<UIntOS> val2, UIntOS valCnt)
{
	while (valCnt-- > 0)
	{
		if (val1[valCnt] > val2[valCnt])
			return 1;
		if (val1[valCnt] < val2[valCnt])
			return -1;
	}
	return 0;
}

static Bool BigFloatIsZeroUInt(UnsafeArray<UIntOS> val, UIntOS valCnt)
{
	while (valCnt-- > 0)
	{
		if (val[valCnt] != 0)
			return false;
	}
	return true;
}

static void BigFloatSubtractUInt(UnsafeArray<UIntOS> val1, UnsafeArray<UIntOS> val2, UIntOS valCnt)
{
	UIntOS borrow = 0;
	UIntOS i = 0;
	while (i < valCnt)
	{
		UIntOS oldVal = val1[i];
		UIntOS subVal = val2[i];
		UIntOS result = oldVal - subVal;
		UIntOS borrow1 = oldVal < subVal;
		UIntOS result2 = result - borrow;
		UIntOS borrow2 = result < borrow;
		val1[i] = result2;
		borrow = borrow1 | borrow2;
		i++;
	}
}

void Math::BigFloat::RemZero()
{
	UnsafeArray<UIntOS> tarr;
	UIntOS maxCnt = this->valCnt;
	while (maxCnt-- > 0)
	{
		if (this->valArr[maxCnt])
		{
			break;
		}
	}
	maxCnt++;
	if (maxCnt == 0)
	{
		this->valIndex = 0;
	}
	while (maxCnt > 0)
	{
		MemCopyNO(tmpArr.Ptr(), valArr.Ptr(), maxCnt * sizeof(UIntOS));
		if (maxCnt < this->valCnt)
			MemClear(&tmpArr[maxCnt], (this->valCnt - maxCnt) * sizeof(UIntOS));
		if (BigIntUtil::LSBDivUOS(tmpArr, maxCnt, 10) != 0)
		{
			break;
		}
		tarr = this->tmpArr;
		this->tmpArr = this->valArr;
		this->valArr = tarr;
		this->valIndex++;
		if (this->valArr[maxCnt - 1] == 0)
		{
			maxCnt--;
		}
	}
}

void Math::BigFloat::PrepareTmpBuff(UIntOS tmpCnt)
{
	if (tmpCnt > this->valCnt)
	{
		tmpCnt = this->valCnt;
	}
	MemCopyNO(this->tmpArr.Ptr(), this->valArr.Ptr(), this->valCnt * sizeof(UIntOS));
	this->tmpIndex = this->valIndex;

	UnsafeArray<UIntOS> tarr = this->tmpArr;
	UIntOS i = this->valCnt;
	while (i > tmpCnt)
	{
		if (tarr[i - 1])
		{
			BigIntUtil::LSBDivUOS(tarr, i, 10);
			this->tmpIndex++;
		}
		else
		{
			i--;
		}
	}
}

void Math::BigFloat::PrepareTmpBuff(NN<const BigFloat> val)
{
	if (this->valCnt >= val->valCnt)
	{
		MemCopyNO(this->tmpArr.Ptr(), val->valArr.Ptr(), val->valCnt * sizeof(UIntOS));
		if (this->valCnt > val->valCnt)
		{
			MemClear(&this->tmpArr[val->valCnt], (this->valCnt - val->valCnt) * sizeof(UIntOS));
		}
		this->tmpIndex = val->valIndex;
	}
	else
	{
		NN<BigFloat>::ConvertFrom(val)->PrepareTmpBuff(this->valCnt);
		MemCopyNO(this->tmpArr.Ptr(), val->valArr.Ptr(), this->valCnt * sizeof(UIntOS));
		this->tmpIndex = val->tmpIndex;
	}
}

void Math::BigFloat::PrepareSum()
{
	UIntOS vCnt = this->valCnt;
	Int32 tindex = this->tmpIndex;
	UnsafeArray<UIntOS> tarr = this->tmpArr;
	Int32 vindex = this->valIndex;
	UnsafeArray<UIntOS> varr = this->valArr;
	while (tindex > vindex)
	{
		if (tarr[vCnt - 1])
		{
			BigIntUtil::LSBDivUOS(varr, vCnt, 10);
			vindex++;
		}
		else
		{
			BigIntUtil::LSBMulUOS(tarr, vCnt, 10);
			tindex--;
		}
	}

	while (tindex < vindex)
	{
		if (varr[vCnt - 1])
		{
			BigIntUtil::LSBDivUOS(tarr, vCnt, 10);
			tindex++;
		}
		else
		{
			BigIntUtil::LSBMulUOS(varr, vCnt, 10);
			vindex--;
		}
	}
	this->tmpIndex = tindex;
	this->valIndex = vindex;
}

void Math::BigFloat::DoSum()
{
	BigIntUtil::LSBAdd(this->valArr, this->tmpArr, this->valCnt, this->valCnt);
}

Bool Math::BigFloat::DoSubtract()
{
	UnsafeArray<UIntOS> tarr = this->tmpArr;
	UnsafeArray<UIntOS> varr = this->valArr;
	UIntOS vCnt = this->valCnt;
	UIntOS tActCnt = this->valCnt;
	UIntOS vActCnt = this->valCnt;
	Int32 mode;
	UIntOS i;
	UIntOS j;
	Bool ret = false;
	while (tActCnt > 0)
	{
		if (tarr[tActCnt - 1])
			break;
		tActCnt -= 1;
	}
	while (vActCnt > 0)
	{
		if (varr[vActCnt - 1])
			break;
		vActCnt -= 1;
	}
	if (tActCnt > vActCnt)
	{
		mode = 2;
	}
	else if (tActCnt < vActCnt)
	{
		mode = 0;
	}
	else
	{
		mode = 1;
		while (tActCnt > 0)
		{
			i = tarr[tActCnt - 1];
			j = varr[tActCnt - 1];
			if (i > j)
			{
				mode = 2;
				break;
			}
			else if (i < j)
			{
				mode = 0;
				break;
			}
			tActCnt -= 1;
		}
	}

	if (mode == 1)
	{
		MemClear(&this->valArr[0], vCnt * sizeof(UIntOS));
		this->valIndex = 0;
		this->neg = false;
	}
	else if (mode == 0)
	{
		BigIntUtil::LSBSub(varr, tarr, vCnt, tActCnt);
	}
	else
	{
		BigIntUtil::LSBSub(tarr, varr, vCnt, vActCnt);
		this->valArr = tarr;
		this->tmpArr = varr;
		ret = true;
	}
	return ret;
}

Math::BigFloat::BigFloat(NN<const BigFloat> val)
{
	this->valCnt = val->valCnt;
	this->valArr = MemAllocArr(UIntOS, this->valCnt);
	this->tmpArr = MemAllocArr(UIntOS, this->valCnt);
	this->valIndex = val->valIndex;
	this->tmpIndex = val->tmpIndex;
	this->neg = val->neg;
	this->nanVal = val->nanVal;
	MemCopyNO(this->valArr.Ptr(), val->valArr.Ptr(), this->valCnt * sizeof(UIntOS));
	MemCopyNO(this->tmpArr.Ptr(), val->tmpArr.Ptr(), this->valCnt * sizeof(UIntOS));
}

Math::BigFloat::BigFloat(UIntOS valSize, Text::CStringNN val)
{
	if (valSize < 16)
		valSize = 16;
	if (valSize & (sizeof(UIntOS) - 1))
	{
		valSize += sizeof(UIntOS) - (valSize & (sizeof(UIntOS) - 1));
	}
	this->valCnt = valSize / sizeof(UIntOS);
	this->valArr = MemAllocArr(UIntOS, valCnt);
	this->tmpArr = MemAllocArr(UIntOS, valCnt);
	this->valIndex = 0;
	this->tmpIndex = 0;
	this->nanVal = 0.0;
	*this = val;
}

Math::BigFloat::BigFloat(UIntOS valSize, IntOS val)
{
	if (valSize < 16)
		valSize = 16;
	if (valSize & (sizeof(UIntOS) - 1))
	{
		valSize += sizeof(UIntOS) - (valSize & (sizeof(UIntOS) - 1));
	}
	this->valCnt = valSize / sizeof(UIntOS);
	this->valArr = MemAllocArr(UIntOS, this->valCnt);
	this->tmpArr = MemAllocArr(UIntOS, this->valCnt);
	this->valIndex = 0;
	this->tmpIndex = 0;
	this->nanVal = 0.0;
	*this = val;
}

Math::BigFloat::BigFloat(UIntOS valSize)
{
	if (valSize < 16)
		valSize = 16;
	if (valSize & (sizeof(UIntOS) - 1))
	{
		valSize += sizeof(UIntOS) - (valSize & (sizeof(UIntOS) - 1));
	}
	this->valCnt = valSize / sizeof(UIntOS);
	this->valArr = MemAllocArr(UIntOS, this->valCnt);
	this->tmpArr = MemAllocArr(UIntOS, this->valCnt);
	this->valIndex = 0;
	this->tmpIndex = 0;
	this->neg = false;
	this->nanVal = 0.0;
	MemClear(this->valArr.Ptr(), valSize);
	MemClear(this->tmpArr.Ptr(), valSize);
}

Math::BigFloat::~BigFloat()
{
	MemFreeArr(this->valArr);
	MemFreeArr(this->tmpArr);
}

void Math::BigFloat::SetNaN()
{
	MemClear(this->valArr.Ptr(), this->valCnt * sizeof(UIntOS));
	MemClear(this->tmpArr.Ptr(), this->valCnt * sizeof(UIntOS));
	this->valIndex = 0;
	this->tmpIndex = 0;
	this->neg = false;
	this->nanVal = Math::GetNAN();
}

IntOS Math::BigFloat::operator =(IntOS val)
{
	this->nanVal = 0.0;
	UnsafeArray<UIntOS> varr = this->valArr;
	this->valIndex = 0;
	if (val < 0)
	{
		varr[0] = (UIntOS)-val;
		this->neg = true;
	}
	else 
	{
		varr[0] = (UIntOS)val;
		this->neg = false;
	}
	MemClear(&varr[1], (this->valCnt - 1) * sizeof(UIntOS));
	this->RemZero();
	return val;
}

/*Double Math::BigFloat::operator =(Double val)
{
	Char *strBuff;
	Int32 digit;
	Int32 sign;
#ifdef __linux__
	strBuff = ecvt(val, 20, &digit, &sign);
#else
	strBuff = _ecvt(val, 20, &digit, &sign);
#endif
	MemClear(this->valArr, this->valSize);
	UInt8 *varr = valArr;
	Int32 vsize = valSize;
	Int32 strLen = 0;
	_asm
	{
		mov esi,strBuff
		mov ebx,10
bfequlop:
		mov ecx,vsize
		mov edi,varr
		mov edx,0
		shr ecx,2
		cmp byte ptr [esi],0
		jz bfequlop5
bfequlop2:
		mov eax,dword ptr [edi]
		mov dword ptr [edi],edx
		mul ebx
		add dword ptr [edi],eax
		adc edx,0
		add edi,4
		dec ecx
		jnz bfequlop2
		movzx eax,byte ptr [esi]
		inc esi
		mov edi,varr
		sub eax,0x30
		add dword ptr [edi],eax
		jnb bfequlop4
bfequlop3:
		add edi,4
		inc dword ptr [edi]
		jb bfequlop3
bfequlop4:
		inc strLen
		jmp bfequlop
bfequlop5:
	}
	this->isNeg = (sign != 0);
	this->valIndex = -strLen + digit;
	this->RemZero();
	return val;
}*/

NN<Math::BigFloat> Math::BigFloat::operator =(Text::CStringNN val)
{
	this->nanVal = 0.0;
	if (val.leng == 3 && Text::StrEqualsICaseC(val.v, val.leng, UTF8STRC("NaN")))
	{
		this->SetNaN();
		return *this;
	}
	Int32 refIndex = 0;
	Int32 refIndex2 = 0;
	UnsafeArray<UIntOS> varr = valArr;
	UIntOS vCnt = valCnt;
	Bool isDot = false;
	Int32 isExt = 0;
	UTF8Char c;
	UIntOS cInd = 0;
	if (val.v[0] == '-')
	{
		this->neg = true;
		val = val.Substring(1);
	}
	else
	{
		this->neg = false;
	}
	MemClear(&varr[0], vCnt * sizeof(UIntOS));
	
	while ((c = val.v[cInd++]) != 0)
	{
		if (c == '.')
		{
			if (isDot)
				return *this;
			isDot = true;
		}
		else if (c == '+')
		{
			if (isExt)
				return *this;
			isExt = 1;
		}
		else if (c == '-')
		{
			if (isExt)
				return *this;
			isExt = 2;
		}
		else if (c >= 0x30 && c <= 0x39)
		{
			if (isExt)
			{
				refIndex2 = refIndex2 * 10 + (c - 0x30);
			}
			else if (varr[valCnt - 1])
			{
				if (!isDot)
				{
					refIndex++;
				}
			}
			else
			{
				BigIntUtil::LSBMulUOS(varr, vCnt, 10);
				BigIntUtil::LSBAddUOS(varr, vCnt, (UIntOS)c - 0x30);
				if (isDot)
					refIndex--;
			}
		}
		else
		{
			return *this;
		}
	}

	if (isExt == 2)
	{
		refIndex2 = -refIndex2;
	}
	valIndex = refIndex + refIndex2;
	RemZero();
	return *this;
}

NN<Math::BigFloat> Math::BigFloat::operator =(NN<const BigFloat> val)
{
	if (val->IsNaN())
	{
		this->SetNaN();
		return *this;
	}
	this->nanVal = 0.0;
	if (val->valCnt > this->valCnt)
	{
		this->valCnt = val->valCnt;
		MemFreeArr(this->valArr);
		this->valArr = MemAllocArr(UIntOS, this->valCnt);
		MemCopyNO(this->valArr.Ptr(), val->valArr.Ptr(), this->valCnt * sizeof(UIntOS));
		this->valIndex = val->valIndex;
	}
	else
	{
		this->valIndex = val->valIndex;
		MemCopyNO(this->valArr.Ptr(), val->valArr.Ptr(), val->valCnt * sizeof(UIntOS));
		if (val->valCnt < this->valCnt)
		{
			MemClear(&this->valArr[val->valCnt], (this->valCnt - val->valCnt) * sizeof(UIntOS));
		}
	}
	this->neg = val->neg;
	return *this;
}

NN<Math::BigFloat> Math::BigFloat::operator +=(NN<const BigFloat> val)
{
	if (this->IsNaN() || val->IsNaN())
	{
		this->SetNaN();
		return *this;
	}
	PrepareTmpBuff(val);
	PrepareSum();
	if (this->neg == val->neg)
	{
		DoSum();
	}
	else
	{
		if (DoSubtract())
			this->neg = !this->neg;
	}
	return *this;
}

NN<Math::BigFloat> Math::BigFloat::operator -=(NN<const BigFloat> val)
{
	if (this->IsNaN() || val->IsNaN())
	{
		this->SetNaN();
		return *this;
	}
	PrepareTmpBuff(val);
	PrepareSum();
	if (this->neg != val->neg)
	{
		DoSum();
	}
	else
	{
		if (DoSubtract())
			this->neg = !this->neg;
	}
	return *this;
}

NN<Math::BigFloat> Math::BigFloat::operator *=(NN<const Math::BigFloat> val)
{
	if (this->IsNaN() || val->IsNaN())
	{
		this->SetNaN();
		return *this;
	}
	UIntOS tCnt = this->valCnt;
	UIntOS vCnt = val->valCnt;
	UIntOS tmpCnt = tCnt + vCnt;
	UnsafeArray<UIntOS> tarr = MemAllocArr(UIntOS, tmpCnt);
	Int32 tIndex = this->valIndex + val->valIndex;
	UnsafeArray<UIntOS> varr = val->valArr;
	MemCopyNO(tarr.Ptr(), this->valArr.Ptr(), tCnt * sizeof(UIntOS));
	MemClear(&tarr[tCnt], vCnt * sizeof(UIntOS));
	BigIntUtil::LSBMul(tarr, varr, tmpCnt, vCnt);
	while (tmpCnt > 0)
	{
		if (tarr[tmpCnt - 1])
			break;
		tmpCnt--;
	}
	while (tmpCnt >= tCnt)
	{
		BigIntUtil::LSBDivUOS(tarr, tmpCnt, 10);
		tIndex++;
		if (tarr[tmpCnt - 1] == 0)
			tmpCnt--;
	}
	MemCopyNO(this->valArr.Ptr(), tarr.Ptr(), this->valCnt * sizeof(UIntOS));

	MemFreeArr(tarr);
	this->valIndex = tIndex;
	if (val->neg)
	{
		this->neg = !this->neg;
	}
	this->RemZero();
	return *this;
}

NN<Math::BigFloat> Math::BigFloat::operator *=(IntOS val)
{
	if (this->IsNaN())
		return *this;
	if (val == 0)
	{
		MemClear(this->valArr.Ptr(), this->valCnt * sizeof(UIntOS));
		this->valIndex = 0;
		this->neg = false;
		return *this;
	}

	if (val < 0)
	{
		val = -val;
		this->neg = !this->neg;
	}
	UnsafeArray<UIntOS> tharr = this->valArr;
	UIntOS thCnt = this->valCnt;
	Int32 tIndex = this->valIndex;
	while (tharr[thCnt - 1] != 0)
	{
		BigIntUtil::LSBDivUOS(tharr, thCnt, 10);
		tIndex++;
	}
	BigIntUtil::LSBMulUOS(tharr, thCnt, (UIntOS)val);
	this->valIndex = tIndex;
	this->RemZero();
	return *this;
}

NN<Math::BigFloat> Math::BigFloat::operator /=(NN<const Math::BigFloat> val)
{
	if (this->IsNaN() || val->IsNaN())
	{
		this->SetNaN();
		return *this;
	}
	UIntOS i = 0;
	while (i < val->valCnt && val->valArr[i] == 0)
	{
		i++;
	}
	if (i == val->valCnt)
	{
		this->SetNaN();
		return *this;
	}

	UIntOS workCnt = (this->valCnt > val->valCnt ? this->valCnt : val->valCnt) + 1;
	UnsafeArray<UIntOS> divisor = MemAllocArr(UIntOS, workCnt);
	UnsafeArray<UIntOS> remainder = MemAllocArr(UIntOS, workCnt);
	UnsafeArray<UIntOS> quotient = MemAllocArr(UIntOS, workCnt);
	UnsafeArray<UIntOS> remainderCandidate = MemAllocArr(UIntOS, workCnt);
	UnsafeArray<UIntOS> quotientCandidate = MemAllocArr(UIntOS, workCnt);
	MemClear(divisor.Ptr(), workCnt * sizeof(UIntOS));
	MemClear(remainder.Ptr(), workCnt * sizeof(UIntOS));
	MemClear(quotient.Ptr(), workCnt * sizeof(UIntOS));
	MemCopyNO(divisor.Ptr(), val->valArr.Ptr(), val->valCnt * sizeof(UIntOS));

	UIntOS bitsPerWord = sizeof(UIntOS) * 8;
	UIntOS bitCount = this->valCnt * bitsPerWord;
	while (bitCount > 0)
	{
		UIntOS bitIndex = --bitCount;
		UIntOS carry = (this->valArr[bitIndex / bitsPerWord] >> (bitIndex % bitsPerWord)) & 1;
		i = 0;
		while (i < workCnt)
		{
			UIntOS nextCarry = remainder[i] >> (bitsPerWord - 1);
			remainder[i] = (remainder[i] << 1) | carry;
			carry = nextCarry;
			i++;
		}
		if (BigFloatCompareUInt(remainder, divisor, workCnt) >= 0)
		{
			BigFloatSubtractUInt(remainder, divisor, workCnt);
			quotient[bitIndex / bitsPerWord] |= (UIntOS)1 << (bitIndex % bitsPerWord);
		}
	}
	Int32 resultIndex = this->valIndex - val->valIndex;
	Bool resultNeg = this->neg != val->neg;
	UIntOS maxFracDigits = (this->valCnt * bitsPerWord - 1) * 30103 / 100000;
	UIntOS fracDigits = 0;
	while (fracDigits < maxFracDigits && !BigFloatIsZeroUInt(remainder, workCnt))
	{
		MemCopyNO(remainderCandidate.Ptr(), remainder.Ptr(), workCnt * sizeof(UIntOS));
		BigIntUtil::LSBMulUOS(remainderCandidate, workCnt, 10);
		UIntOS digit = 0;
		while (BigFloatCompareUInt(remainderCandidate, divisor, workCnt) >= 0)
		{
			BigFloatSubtractUInt(remainderCandidate, divisor, workCnt);
			digit++;
		}

		MemCopyNO(quotientCandidate.Ptr(), quotient.Ptr(), workCnt * sizeof(UIntOS));
		BigIntUtil::LSBMulUOS(quotientCandidate, workCnt, 10);
		BigIntUtil::LSBAddUOS(quotientCandidate, workCnt, digit);
		if (quotientCandidate[this->valCnt] != 0 || (quotientCandidate[this->valCnt - 1] & ((UIntOS)1 << (bitsPerWord - 1))) != 0)
			break;

		MemCopyNO(remainder.Ptr(), remainderCandidate.Ptr(), workCnt * sizeof(UIntOS));
		MemCopyNO(quotient.Ptr(), quotientCandidate.Ptr(), workCnt * sizeof(UIntOS));
		resultIndex--;
		fracDigits++;
	}

	MemCopyNO(this->valArr.Ptr(), quotient.Ptr(), this->valCnt * sizeof(UIntOS));
	this->valIndex = resultIndex;
	this->neg = resultNeg;
	MemFreeArr(divisor);
	MemFreeArr(remainder);
	MemFreeArr(quotient);
	MemFreeArr(remainderCandidate);
	MemFreeArr(quotientCandidate);
	this->RemZero();
	if (this->IsZero())
		this->neg = false;
	return *this;
}

NN<Math::BigFloat> Math::BigFloat::operator /=(UIntOS val)
{
	Math::BigFloat divisor(this->valCnt * sizeof(UIntOS));
	divisor.valArr[0] = val;
	MemClear(&divisor.valArr[1], (divisor.valCnt - 1) * sizeof(UIntOS));
	divisor.valIndex = 0;
	divisor.neg = false;
	return this->operator/=(NN<const BigFloat>::FromPtr(&divisor));
}

NN<Math::BigFloat> Math::BigFloat::ToNeg()
{
	if (this->IsNaN())
		return *this;
	UIntOS i = this->valCnt;
	this->neg = !this->neg;
	while (i-- > 0)
	{
		if (this->valArr[i] == 0)
			return *this;
	}
	this->neg = false;
	return *this;
}

Bool Math::BigFloat::IsZero()
{
	if (this->IsNaN())
		return false;
	UIntOS i = this->valCnt;
	while (i > 0)
	{
		i--;
		if (this->valArr[i])
			return false;
	}
	return true;
}

Bool Math::BigFloat::IsNaN() const
{
	return Math::IsNAN(this->nanVal);
}

Bool Math::BigFloat::operator >(NN<const BigFloat> val)
{
	if (this->IsNaN() || val->IsNaN())
		return false;
	if (this->neg != val->neg)
	{
		if (this->neg)
			return false;
		else
			return true;
	}
	Math::BigFloat tmp(this->valCnt * sizeof(UIntOS));
	tmp = *this;
	tmp -= val;
	if (tmp.neg)
		return false;
	else if (tmp.IsZero())
		return false;
	else
		return true;
}

Bool Math::BigFloat::operator >=(NN<const BigFloat> val)
{
	if (this->IsNaN() || val->IsNaN())
		return false;
	if (this->neg != val->neg)
	{
		if (this->neg)
			return false;
		else
			return true;
	}
	Math::BigFloat tmp(this->valCnt * sizeof(UIntOS));
	tmp = *this;
	tmp -= val;
	if (tmp.neg)
		return false;
	else if (tmp.IsZero())
		return true;
	else
		return true;
}

Bool Math::BigFloat::operator <(NN<const BigFloat> val)
{
	if (this->IsNaN() || val->IsNaN())
		return false;
	if (this->neg != val->neg)
	{
		if (this->neg)
			return true;
		else
			return false;
	}
	Math::BigFloat tmp(this->valCnt * sizeof(UIntOS));
	tmp = *this;
	tmp -= val;
	if (tmp.neg)
		return true;
	else if (tmp.IsZero())
		return false;
	else
		return false;
}

Bool Math::BigFloat::operator <=(NN<const BigFloat> val)
{
	if (this->IsNaN() || val->IsNaN())
		return false;
	if (this->neg != val->neg)
	{
		if (this->neg)
			return true;
		else
			return false;
	}
	Math::BigFloat tmp(this->valCnt * sizeof(UIntOS));
	tmp = *this;
	tmp -= val;
	if (tmp.neg)
		return true;
	else if (tmp.IsZero())
		return true;
	else
		return false;
}

Bool Math::BigFloat::operator ==(NN<const BigFloat> val)
{
	if (this->IsNaN() || val->IsNaN())
		return false;
	if (this->neg != val->neg)
	{
		return false;
	}
	Math::BigFloat tmp(this->valCnt * sizeof(UIntOS));
	tmp = *this;
	tmp -= val;
	if (tmp.IsZero())
		return true;
	else
		return false;
}

Bool Math::BigFloat::operator !=(NN<const BigFloat> val)
{
	return this->IsNaN() || val->IsNaN() || !(*this == val);
}

NN<Math::BigFloat> Math::BigFloat::Factorial(UIntOS val)
{
	if (val < 1)
	{
		*this = (IntOS)1;
		return *this;
	}
	*this = (IntOS)1;
	Math::BigFloat tmp(this->valCnt * sizeof(UIntOS));
	while (val > 1)
	{
		tmp = (IntOS)val;
		*this *= tmp;
		val--;
	}
	return *this;
}

NN<Math::BigFloat> Math::BigFloat::SetPI()
{
	Math::BigFloat tmpVal(this->valCnt * sizeof(UIntOS));
	IntOS endInd = -(IntOS)(this->valCnt * sizeof(UIntOS) * 5) >> 1;
	IntOS v = 1;
	UIntOS v2 = 3;
	*this = (IntOS)1;
	tmpVal = (IntOS)1;
	while (v < 0x10000)
	{
		tmpVal *= v;
		tmpVal /= v2;
		*this += tmpVal;
		if (tmpVal.valIndex - this->valIndex < endInd)
			break;
		v++;
		v2 += 2;
	}
	tmpVal = (IntOS)2;
	*this *= tmpVal;
	return *this;
}

NN<Math::BigFloat> Math::BigFloat::SetE(NN<Math::BigFloat> val)
{
	if (val->IsNaN())
	{
		this->SetNaN();
		return *this;
	}
	Math::BigFloat tmpVal(this->valCnt * sizeof(UIntOS));
	Math::BigFloat tmpVal2(val->valCnt * sizeof(UIntOS));
	IntOS endInd = -(IntOS)(this->valCnt * sizeof(UIntOS) * 5) >> 1;
	UIntOS i = 2;
	tmpVal2 = val;
	tmpVal = tmpVal2;
	*this = (IntOS)1;
	*this += tmpVal;

	while (true)
	{
		tmpVal *= tmpVal2;
		tmpVal /= i;
		if (i > 10 && tmpVal.valIndex - this->valIndex < endInd)
			break;
		*this += tmpVal;
		i++;
	}
	return *this;
}

NN<Math::BigFloat> Math::BigFloat::SetLn(NN<BigFloat> val)
{
	if (val->IsNaN())
	{
		this->SetNaN();
		return *this;
	}
	if (val->neg)
	{
		return *this;

/*		tmp.isNeg = true;
		if (tmp >= val)
		{
			tmp.isNeg = false;
			tmp2 = val;
			tmp2 -= &tmp;
			tmp2 /= val;
			tmp = &tmp2;
			*this = &tmp;
			while (true)
			{
				tmp *= &tmp2;
				tmp3 = &tmp;
				tmp3 /= ++i;
				*this += &tmp3;
				if (i > 10 && tmp3.valIndex - this->valIndex < this->valIndex - this->valSize)
					break;
			}
		}
		else
		{
		}*/
	}
	else
	{
		Math::BigFloat tmp(this->valCnt * sizeof(UIntOS));
		Math::BigFloat tmp2(this->valCnt * sizeof(UIntOS));
		Math::BigFloat tmp3(this->valCnt * sizeof(UIntOS));
		Math::BigFloat e0(this->valCnt * sizeof(UIntOS));
		Math::BigFloat e1(this->valCnt * sizeof(UIntOS));
		Math::BigFloat e2(this->valCnt * sizeof(UIntOS));
		UIntOS i = 1;
		Int32 j;
		tmp = (IntOS)1;
		e0.SetE(tmp);
		e2 = tmp;
		e2 /= e0;

		IntOS endInd = -(IntOS)(this->valCnt * sizeof(UIntOS) * 5) >> 1;
		if (val.Ptr()[0] > e0)
		{
			tmp3 = val;
			tmp2 = (IntOS)0;
			while (tmp3 > e0)
			{
				tmp = (IntOS)1;
				e1.SetE(tmp);
				e2 = tmp;
				e2 /= e1;

				e1 *= e1;
				j = 1;
				while (tmp3 > e1)
				{
					e1 *= e1;
					e2 *= e2;
					tmp *= 2;
					j++;
				}
				tmp3 *= e2;
				tmp2 += tmp;
			}
			*this = tmp2;

			tmp = (IntOS)1;
			tmp2 = tmp3;
			tmp2 -= tmp;
			tmp2 /= tmp3;
			tmp = tmp2;
			*this += tmp;
			while (true)
			{
				tmp *= tmp2;
				tmp3 = tmp;
				tmp3 /= ++i;
				*this += tmp3;
				if (i > 10 && tmp3.valIndex - this->valIndex < endInd)
					break;
			}
		}
		else if (val.Ptr()[0] > tmp)
		{
			tmp.neg = false;
			tmp2 = val;
			tmp2 -= tmp;
			tmp2 /= val;
			tmp = tmp2;
			*this = tmp;
			while (true)
			{
				tmp *= tmp2;
				tmp3 = tmp;
				tmp3 /= ++i;
				*this += tmp3;
				if (i > 10 && tmp3.valIndex - this->valIndex < endInd)
					break;
			}
		}
		else if (val.Ptr()[0] >= e2)
		{
			tmp2 = val;
			tmp = (IntOS)1;
			tmp2 -= tmp;
			*this = tmp2;
			tmp = tmp2;
			while (true)
			{
				i++;
				tmp *= tmp2;
				tmp3 = tmp;
				tmp3 /= i;
				if (i & 1)
				{
					*this += tmp3;
				}
				else
				{
					*this -= tmp3;
				}
				if (i > 10 && tmp3.valIndex - this->valIndex < endInd)
					break;
			}
		}
		else
		{
			e0 = e2;

			tmp3 = val;
			tmp2 = (IntOS)0;
			while (tmp3 < e0)
			{
				tmp = (IntOS)1;
				e1.SetE(tmp);
				e2 = tmp;
				e2 /= e1;

				e2 *= e2;
				j = 1;
				while (tmp3 < e2)
				{
					e1 *= e1;
					e2 *= e2;
					tmp *= 2;
					j++;
				}
				tmp3 *= e1;
				tmp2 -= tmp;
			}
			*this = tmp2;

			tmp2 = tmp3;
			tmp = (IntOS)1;
			tmp2 -= tmp;
			*this += tmp2;
			tmp = tmp2;
			while (true)
			{
				i++;
				tmp *= tmp2;
				tmp3 = tmp;
				tmp3 /= i;
				if (i & 1)
				{
					*this += tmp3;
				}
				else
				{
					*this -= tmp3;
				}
				if (i > 10 && tmp3.valIndex - this->valIndex < endInd)
					break;
			}
		}
	}
	return *this;
}

NN<Math::BigFloat> Math::BigFloat::SetSin(NN<const Math::BigFloat> val)
{
	if (val->IsNaN())
	{
		this->SetNaN();
		return *this;
	}
	Math::BigFloat tmpVal(this->valCnt * sizeof(UIntOS));
	UIntOS i = 1;
	IntOS endInd = -(IntOS)(this->valCnt * sizeof(UIntOS) * 5) >> 1;
	tmpVal = val;
	*this = tmpVal;

	while (true)
	{
		tmpVal *= val;
		tmpVal *= val;
		tmpVal /= ++i;
		tmpVal /= ++i;
		tmpVal.ToNeg();
		if (i > 10 && tmpVal.valIndex - this->valIndex < endInd)
			break;
		*this += tmpVal;
	}
	return *this;
}

NN<Math::BigFloat> Math::BigFloat::SetCos(NN<const Math::BigFloat> val)
{
	if (val->IsNaN())
	{
		this->SetNaN();
		return *this;
	}
	Math::BigFloat tmpVal(this->valCnt * sizeof(UIntOS));
	IntOS endInd = -(IntOS)(this->valCnt * sizeof(UIntOS) * 5) >> 1;
	UIntOS i = 0;
	tmpVal = (IntOS)1;
	*this = tmpVal;

	while (true)
	{
		tmpVal *= val;
		tmpVal *= val;
		tmpVal /= ++i;
		tmpVal /= ++i;
		tmpVal.ToNeg();
		if (i > 10 && tmpVal.valIndex - this->valIndex < endInd)
			break;
		*this += tmpVal;
	}
	return *this;
}

NN<Math::BigFloat> Math::BigFloat::SetTan(NN<const Math::BigFloat> val)
{
	if (val->IsNaN())
	{
		this->SetNaN();
		return *this;
	}
	Math::BigFloat tmpVal(this->valCnt * sizeof(UIntOS));
	tmpVal.SetCos(val);
	this->SetSin(val);
	return *this /= tmpVal;
}

UIntOS Math::BigFloat::GetSize()
{
	return this->valCnt * sizeof(UIntOS);
}

UnsafeArray<UTF8Char> Math::BigFloat::ToString(UnsafeArray<UTF8Char> buff)
{
	if (this->IsNaN())
	{
		*buff++ = 'N';
		*buff++ = 'a';
		*buff++ = 'N';
		*buff = 0;
		return buff;
	}
	UnsafeArray<UTF8Char> strBuff;
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UTF8Char> sptr2;
	UIntOS vCnt = valCnt;
	Int32 vindex = valIndex;
	IntOS ssize;
	MemCopyNO(tmpArr.Ptr(), valArr.Ptr(), vCnt);

	ssize = (IntOS)(vCnt * sizeof(UIntOS) * 3);
	strBuff = MemAllocArr(UTF8Char, (UIntOS)ssize);
	sptr = BigIntUtil::LSBToString(strBuff, this->valArr, this->tmpArr, this->valCnt);
	
	if (strBuff[0] == '0' && strBuff[1] == 0)
	{
		*buff++ = '0';
		*buff = 0;
		MemFreeArr(strBuff);
		return buff;
	}
	if (this->neg)
	{
		*buff++ = '-';
	}
	ssize = (sptr - strBuff);
	sptr2 = sptr;
	sptr = strBuff;
	if (vindex > 3 || (vindex < -ssize - 2))
	{
		*buff++ = *sptr++;
		if (sptr != sptr2)
		{
			*buff++ = '.';
			vindex += (Int32)(sptr2 - sptr);
			buff = Text::StrConcat(buff, sptr);
		}
		if (vindex > 0)
		{
			*buff++ = '+';
			buff = Text::StrInt32(buff, vindex);
		}
		else if (vindex < 0)
		{
			buff = Text::StrInt32(buff, vindex);
		}
	}
	else if (vindex >= 0)
	{
		buff = Text::StrConcat(buff, strBuff);
		while (vindex-- > 0)
		{
			*buff++ = '0';
		}
		*buff = 0;
	}
	else if (vindex > -ssize)
	{
		ssize = ssize + vindex;
		while (ssize-- > 0)
		{
			*buff++ = *sptr++;
		}
		*buff++ = '.';
		buff = Text::StrConcat(buff, sptr);
	}
	else
	{
		*buff++ = '0';
		*buff++ = '.';
		ssize = -vindex - ssize;
		while (ssize-- > 0)
		{
			*buff++ = '0';
		}
		buff = Text::StrConcat(buff, sptr);
	}
	MemFreeArr(strBuff);
	return buff;
}

void Math::BigFloat::ToString(NN<Text::StringBuilderUTF8> sb)
{
	if (this->IsNaN())
	{
		sb->AppendC(UTF8STRC("NaN"));
		return;
	}
	UnsafeArray<UTF8Char> strBuff;
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UTF8Char> sptr2;
	UIntOS vCnt = valCnt;
	Int32 vindex = valIndex;
	IntOS ssize;
	MemCopyNO(tmpArr.Ptr(), valArr.Ptr(), vCnt);

	ssize = (IntOS)(vCnt * sizeof(UIntOS) * 3);
	strBuff = MemAllocArr(UTF8Char, (UIntOS)ssize);
	sptr = BigIntUtil::LSBToString(strBuff, this->valArr, this->tmpArr, this->valCnt);
	
	if (strBuff[0] == '0' && strBuff[1] == 0)
	{
		sb->AppendUTF8Char('0');
		MemFreeArr(strBuff);
		return;
	}
	if (this->neg)
	{
		sb->AppendUTF8Char('-');
	}
	ssize = (sptr - strBuff);
	sptr2 = sptr;
	sptr = strBuff;
	if (vindex > 3 || (vindex < -ssize - 2))
	{
		sb->AppendUTF8Char(*sptr++);
		if (sptr != sptr2)
		{
			sb->AppendUTF8Char('.');
			vindex += (Int32)(sptr2 - sptr);
			sb->AppendP(sptr, sptr2);
		}
		if (vindex > 0)
		{
			sb->AppendUTF8Char('+');
			sb->AppendI32(vindex);
		}
		else if (vindex < 0)
		{
			sb->AppendI32(vindex);
		}
	}
	else if (vindex >= 0)
	{
		sb->AppendP(strBuff, sptr2);
		sb->AppendChar('0', (UInt32)vindex);
	}
	else if (vindex > -ssize)
	{
		ssize = ssize + vindex;
		sb->AppendC(sptr, (UIntOS)ssize);
		sptr += ssize;
		sb->AppendUTF8Char('.');
		sb->AppendP(sptr, sptr2);
	}
	else
	{
		sb->Append(CSTR("0."));
		ssize = -vindex - ssize;
		sb->AppendChar('0', (UIntOS)ssize);
		sb->AppendP(sptr, sptr2);
	}
	MemFreeArr(strBuff);
}
