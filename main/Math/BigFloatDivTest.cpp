#include "Stdafx.h"
#include "Core/Core.h"
#include "Math/BigFloat.h"
#include "Text/MyString.h"
#include <string.h>

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	UTF8Char sbuff[2048];
	Math::BigFloat dividend(128, CSTR("5"));
	Math::BigFloat divisor(128, CSTR("2"));
	dividend /= NN<const Math::BigFloat>::FromPtr(&divisor);
	dividend.ToString(sbuff);
	if (strcmp((const Char*)sbuff, "2.5") != 0)
		return 1;

	dividend = CSTR("-7");
	dividend /= NN<const Math::BigFloat>::FromPtr(&divisor);
	dividend.ToString(sbuff);
	if (strcmp((const Char*)sbuff, "-3.5") != 0)
		return 2;

	dividend = CSTR("7");
	dividend /= (UIntOS)4;
	dividend.ToString(sbuff);
	if (strcmp((const Char*)sbuff, "1.75") != 0)
		return 3;

	dividend = CSTR("1");
	dividend /= (UIntOS)8;
	dividend.ToString(sbuff);
	if (strcmp((const Char*)sbuff, "0.125") != 0)
		return 4;

	dividend = CSTR("1.2");
	divisor = CSTR("-0.3");
	dividend /= NN<const Math::BigFloat>::FromPtr(&divisor);
	dividend.ToString(sbuff);
	if (strcmp((const Char*)sbuff, "-4") != 0)
		return 12;

	Math::BigFloat smallDividend(64, CSTR("1"));
	Math::BigFloat largeDivisor(256, CSTR("3"));
	smallDividend /= NN<const Math::BigFloat>::FromPtr(&largeDivisor);
	smallDividend.ToString(sbuff);
	if (strncmp((const Char*)sbuff, "0.333333333333333333333333333333", 32) != 0)
		return 9;

	dividend = CSTR("123.456");
	dividend /= NN<const Math::BigFloat>::FromPtr(&dividend);
	dividend.ToString(sbuff);
	if (strcmp((const Char*)sbuff, "1") != 0)
		return 5;

	dividend = CSTR("1");
	divisor = (IntOS)0;
	dividend /= NN<const Math::BigFloat>::FromPtr(&divisor);
	if (!dividend.IsNaN() || dividend.IsZero())
		return 6;
	dividend.ToString(sbuff);
	if (strcmp((const Char*)sbuff, "NaN") != 0)
		return 7;

	Math::BigFloat nanCopy(NN<const Math::BigFloat>::FromPtr(&dividend));
	if (!nanCopy.IsNaN() || !(nanCopy != NN<const Math::BigFloat>::FromPtr(&divisor)))
		return 11;
	if (nanCopy == NN<const Math::BigFloat>::FromPtr(&divisor) || nanCopy > NN<const Math::BigFloat>::FromPtr(&divisor) || nanCopy >= NN<const Math::BigFloat>::FromPtr(&divisor) || nanCopy < NN<const Math::BigFloat>::FromPtr(&divisor) || nanCopy <= NN<const Math::BigFloat>::FromPtr(&divisor))
		return 13;
	nanCopy += NN<const Math::BigFloat>::FromPtr(&divisor);
	if (!nanCopy.IsNaN())
		return 14;
	nanCopy = CSTR("nan");
	if (!nanCopy.IsNaN())
		return 15;

	dividend = CSTR("0");
	if (dividend.IsNaN())
		return 16;
	dividend /= (UIntOS)3;
	dividend.ToString(sbuff);
	if (strcmp((const Char*)sbuff, "0") != 0)
		return 8;

	dividend = CSTR("1");
	dividend /= (UIntOS)0;
	if (!dividend.IsNaN())
		return 17;

	Math::BigFloat term(256, (IntOS)1);
	term *= (IntOS)1;
	term /= (UIntOS)3;
	term *= (IntOS)2;
	term /= (UIntOS)5;
	term *= (IntOS)3;
	term /= (UIntOS)7;
	term *= (IntOS)4;
	term /= (UIntOS)9;
	term.ToString(sbuff);
	if (strncmp((const Char*)sbuff, "0.025396825396825", 17) != 0)
		return 10;

	Math::BigFloat pi(256);
	pi.SetPI();
	pi.ToString(sbuff);
	if (strncmp((const Char*)sbuff, "3.141592653589793238462643383279", 32) != 0)
		return 18;

	return 0;
}
