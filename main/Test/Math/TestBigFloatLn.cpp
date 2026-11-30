#include "Stdafx.h"
#include "Core/Core.h"
#include "Math/BigFloat.h"
#include <string.h>

static Bool CheckLn(Text::CStringNN input, const Char *expected)
{
	UTF8Char buff[1024];
	Math::BigFloat val(64, input);
	Math::BigFloat result(64);
	result.SetLn(val);
	result.ToString(buff);
	return strncmp((const Char*)buff, expected, strlen(expected)) == 0;
}

static Bool CheckLnExponent(Text::CStringNN input, const Char *expected, const Char *exponent)
{
	UTF8Char buff[1024];
	Math::BigFloat val(64, input);
	Math::BigFloat result(64);
	result.SetLn(val);
	result.ToString(buff);
	const Char *text = (const Char*)buff;
	UIntOS len = strlen(text);
	UIntOS exponentLen = strlen(exponent);
	return strncmp(text, expected, strlen(expected)) == 0 &&
		len >= exponentLen && strcmp(text + len - exponentLen, exponent) == 0;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Math::BigFloat fraction(80, (IntOS)7);
	fraction /= (UIntOS)9;
	fraction *= fraction;
	UTF8Char product[1024];
	fraction.ToString(product);
	if (strncmp((const Char*)product, "0.604938271604938271604938271604", 32) != 0)
		return 14;
	Math::BigFloat z(80, (IntOS)7);
	z /= (UIntOS)9;
	fraction *= z;
	fraction /= (UIntOS)3;
	fraction.ToString(product);
	if (strncmp((const Char*)product, "0.156835848193872885230909922267", 32) != 0)
		return 15;
	Math::BigFloat coefficient(32, CSTR("9223372036854775806"));
	coefficient.ToString(product);
	if (strcmp((const Char*)product, "9223372036854775806") != 0)
		return 21;
	if (!CheckLn(CSTR("8"), "2.079441541679835928251696364374"))
		return 1;
	if (!CheckLn(CSTR("0.125"), "-2.079441541679835928251696364374"))
		return 2;
	if (!CheckLn(CSTR("2"), "0.693147180559945309417232121458"))
		return 3;
	if (!CheckLn(CSTR("2"), "0.6931471805599453094172321214581765680755001343602552541206800094933936219696947156058633269964186"))
		return 16;
	if (!CheckLn(CSTR("10"), "2.302585092994045684017991454684"))
		return 4;
	if (!CheckLn(CSTR("0.1"), "-2.302585092994045684017991454684"))
		return 5;
	if (!CheckLn(CSTR("1+1000"), "2302.585092994045684017991454684"))
		return 6;
	if (!CheckLn(CSTR("1-1000"), "-2302.585092994045684017991454684"))
		return 7;
	if (!CheckLnExponent(CSTR("1.000000000000000000000000000001"), "9.999999999999999999999999999995", "-31"))
		return 8;
	if (!CheckLnExponent(CSTR("0.999999999999999999999999999999"), "-1.0000000000000000000000000000005", "-30"))
		return 17;
	if (!CheckLn(CSTR("123456789"), "18.63140176616801803319393334796320420971368184102040197518508994509221746725635177765611642019030"))
		return 18;
	if (!CheckLn(CSTR("1.1"), "0.095310179804324860043952123280765092220605365308644199185239808163001014235884"))
		return 22;
	if (!CheckLn(CSTR("3.141592653589793238462643383279"), "1.144729885849400174143427351352898638635730194453229671398383409817"))
		return 23;
	if (!CheckLn(CSTR("0.333333333333333333333333333333"), "-1.098612288668109691395245236923525704647490557822749451734694833637"))
		return 24;
	if (!CheckLn(CSTR("99.9999"), "4.605169185987591367702649326035195081702202834400278094812687447966"))
		return 25;
	if (!CheckLn(CSTR("0.11"), "-2.207274913189720823974039331403599115380496123320128776848088092804"))
		return 26;
	Math::BigFloat val(64, CSTR("1"));
	Math::BigFloat result(64, (IntOS)42);
	result.SetLn(val);
	if (!result.IsZero())
		return 9;
	val = CSTR("0");
	result.SetLn(val);
	if (!result.IsNaN())
		return 10;
	val = CSTR("-2");
	result.SetLn(val);
	if (!result.IsNaN())
		return 11;
	val = CSTR("NaN");
	result.SetLn(val);
	if (!result.IsNaN())
		return 12;
	val = CSTR("8");
	val.SetLn(val);
	UTF8Char buff[1024];
	val.ToString(buff);
	if (strncmp((const Char*)buff, "2.079441541679835928251696364374", 32) != 0)
		return 13;

	Math::BigFloat largeInput(128, CSTR("1.000000000000000000000000000001"));
	Math::BigFloat smallResult(16);
	smallResult.SetLn(largeInput);
	smallResult.ToString(buff);
	if (smallResult.GetSize() != 16 || strncmp((const Char*)buff, "9.999999999999999999999999999995", 32) != 0 ||
		strcmp((const Char*)buff + strlen((const Char*)buff) - 3, "-31") != 0)
		return 19;
	largeInput.ToString(buff);
	if (strcmp((const Char*)buff, "1.000000000000000000000000000001") != 0)
		return 20;
	return 0;
}
