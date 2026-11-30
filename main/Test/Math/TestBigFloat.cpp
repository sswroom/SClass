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

static Int32 TestLn()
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

static Bool CheckValue(NN<Math::BigFloat> val, const Char *expected)
{
	UTF8Char buff[2048];
	val->ToString(buff);
	return strcmp((const Char*)buff, expected) == 0;
}

static Bool CheckPrefix(NN<Math::BigFloat> val, const Char *expected)
{
	UTF8Char buff[2048];
	val->ToString(buff);
	return strncmp((const Char*)buff, expected, strlen(expected)) == 0;
}

static Int32 TestPowerAndSqrt()
{
	Math::BigFloat val(64, CSTR("2"));
	Math::BigFloat exponent(64, CSTR("10"));
	val.CalcPow(exponent);
	if (!CheckValue(val, "1024"))
		return 1;
	val = CSTR("-2");
	exponent = CSTR("3");
	val.CalcPow(exponent);
	if (!CheckValue(val, "-8"))
		return 2;
	val = CSTR("-2");
	exponent = CSTR("-4");
	val.CalcPow(exponent);
	if (!CheckValue(val, "0.0625"))
		return 3;
	val = CSTR("-2");
	exponent = CSTR("0.5");
	val.CalcPow(exponent);
	if (!val.IsNaN())
		return 4;
	val = CSTR("9");
	val.CalcPow(exponent);
	if (!CheckPrefix(val, "3.000000000000000000000000000000") && !CheckValue(val, "3"))
		return 5;
	val = CSTR("2");
	exponent = CSTR("0.5");
	val.CalcPow(exponent);
	if (!CheckPrefix(val, "1.414213562373095048801688724209698078569671875376948073176679737990732478462107038850387534327641572735013846230912297024924836055850737"))
		return 6;
	val = CSTR("2");
	exponent = CSTR("-0.5");
	val.CalcPow(exponent);
	if (!CheckPrefix(val, "0.70710678118654752440084436210484903928483593768847403658833986899"))
		return 7;
	val = CSTR("0");
	exponent = CSTR("0");
	val.CalcPow(exponent);
	if (!CheckValue(val, "1"))
		return 8;
	val = CSTR("0");
	exponent = CSTR("-1");
	val.CalcPow(exponent);
	if (!val.IsNaN())
		return 9;
	val = CSTR("3");
	val.CalcPow(val);
	if (!CheckValue(val, "27"))
		return 10;
	val = CSTR("2");
	val.ToSqrt();
	if (!CheckPrefix(val, "1.414213562373095048801688724209698078569671875376948073176679737990732478462107038850387534327641572735013846230912297024924836055850737"))
		return 11;
	val = CSTR("0.0004");
	val.ToSqrt();
	if (!CheckValue(val, "0.02"))
		return 12;
	val = CSTR("1+1000");
	val.ToSqrt();
	if (!CheckValue(val, "1+500"))
		return 13;
	val = CSTR("1-1001");
	val.ToSqrt();
	if (!CheckPrefix(val, "3.16227766016837933199889354443271853371955513932521682685750485279"))
		return 14;
	UTF8Char buff[2048];
	val.ToString(buff);
	UIntOS len = strlen((const Char*)buff);
	if (len < 4 || strcmp((const Char*)buff + len - 4, "-501") != 0)
		return 35;
	val = CSTR("-1");
	val.ToSqrt();
	if (!val.IsNaN())
		return 15;
	val = CSTR("NaN");
	val.ToSqrt();
	if (!val.IsNaN())
		return 16;
	val = CSTR("0");
	val.ToSqrt();
	if (!CheckValue(val, "0"))
		return 17;
	val = CSTR("1.0001");
	exponent = CSTR("10001");
	val.CalcPow(exponent);
	if (!CheckPrefix(val, "2.718417741417907386524068441380"))
		return 18;
	exponent = CSTR("NaN");
	val.CalcPow(exponent);
	if (!val.IsNaN())
		return 19;
	Math::BigFloat small(16, CSTR("2"));
	Math::BigFloat largeExp(128, CSTR("0.5"));
	small.CalcPow(largeExp);
	if (small.GetSize() != 16 || !CheckPrefix(small, "1.4142135623730950488016887242"))
		return 20;
	val = CSTR("2");
	exponent = CSTR("1.5");
	val.CalcPow(exponent);
	if (!CheckPrefix(val, "2.828427124746190097603377448419396157139343750753896146353359475981464956924214077700775068655283145470027692461824594049849672111701474"))
		return 21;
	val = CSTR("0.1");
	exponent = CSTR("0.25");
	val.CalcPow(exponent);
	if (!CheckPrefix(val, "0.562341325190349080394951039776481231468251043098691664"))
		return 22;
	val = CSTR("-1");
	exponent = CSTR("1000000000000000000000000000000000000001");
	val.CalcPow(exponent);
	if (!CheckValue(val, "-1"))
		return 23;
	val = CSTR("2");
	exponent = CSTR("1-1000000000");
	val.CalcPow(exponent);
	if (!CheckValue(val, "1"))
		return 24;
	val = CSTR("2");
	exponent = CSTR("1+100");
	val.CalcPow(exponent);
	if (!val.IsNaN())
		return 25;
	val = CSTR("NaN");
	exponent = CSTR("0");
	val.CalcPow(exponent);
	if (!val.IsNaN())
		return 26;
	val = CSTR("9");
	val.ToSqrt();
	if (!CheckValue(val, "3"))
		return 27;
	val = CSTR("2");
	exponent = CSTR("-3.25");
	val.CalcPow(exponent);
	if (!CheckPrefix(val, "0.105112051906714317878890684529151861880004282794598063851653260746865594369237779976790500524911567021600196717939885635023609540522244"))
		return 28;
	val = CSTR("-2");
	exponent = CSTR("10001");
	val.CalcPow(exponent);
	if (!CheckPrefix(val, "-3.990126233761516769767484325367170167646993663772384909704017899705887766044389326383992336807238919579866225884641824854311298269882756"))
		return 29;
	val.ToString(buff);
	len = strlen((const Char*)buff);
	if (len < 5 || strcmp((const Char*)buff + len - 5, "+3010") != 0)
		return 30;
	val = CSTR("1+1000000");
	exponent = CSTR("0.25");
	val.CalcPow(exponent);
	if (!CheckValue(val, "1+250000"))
		return 31;
	val = CSTR("3");
	exponent = CSTR("-1");
	val.CalcPow(exponent);
	if (!CheckPrefix(val, "0.333333333333333333333333333333333333333333333333333333333333"))
		return 32;
	Math::BigFloat highPrecision(128, CSTR("2"));
	highPrecision.ToSqrt();
	if (!CheckPrefix(highPrecision, "1.414213562373095048801688724209698078569671875376948073176679737990732478462107038850387534327641572735013846230912297024924836055850737212644121497099935831413222665927505592"))
		return 33;
	small = CSTR("2");
	largeExp = CSTR("-0.5");
	small.CalcPow(largeExp);
	if (small.GetSize() != 16 || !CheckPrefix(small, "0.7071067811865475244008443621048490"))
		return 34;
	val = CSTR("0");
	exponent = CSTR("0.25");
	val.CalcPow(exponent);
	if (!CheckValue(val, "0"))
		return 36;
	return 0;
}

static Int32 TestArithmetic()
{
	Math::BigFloat val(128, CSTR("12.5"));
	Math::BigFloat other(128, CSTR("7.25"));
	val += other;
	if (!CheckValue(val, "19.75"))
		return 1;
	val = CSTR("-12.5");
	val += other;
	if (!CheckValue(val, "-5.25"))
		return 2;
	val = CSTR("12.5");
	other = CSTR("-7.25");
	val += other;
	if (!CheckValue(val, "5.25"))
		return 3;
	val = CSTR("18446744073709551616");
	other = CSTR("1");
	val += other;
	if (!CheckValue(val, "18446744073709551617"))
		return 4;

	val = CSTR("12.5");
	other = CSTR("7.25");
	val -= other;
	if (!CheckValue(val, "5.25"))
		return 5;
	val = CSTR("7.25");
	other = CSTR("12.5");
	val -= other;
	if (!CheckValue(val, "-5.25"))
		return 6;
	val = CSTR("-7.25");
	val -= other;
	if (!CheckValue(val, "-19.75"))
		return 7;
	val = CSTR("18446744073709551617");
	other = CSTR("18446744073709551616");
	val -= other;
	if (!CheckValue(val, "1"))
		return 8;
	val -= val;
	if (!val.IsZero() || !CheckValue(val, "0"))
		return 9;

	val = CSTR("1.25");
	other = CSTR("2.4");
	val *= other;
	if (!CheckValue(val, "3"))
		return 10;
	val = CSTR("-12.5");
	other = CSTR("-2");
	val *= other;
	if (!CheckValue(val, "25"))
		return 11;
	val = CSTR("12.5");
	val *= val;
	if (!CheckValue(val, "156.25"))
		return 12;
	val *= (IntOS)-2;
	if (!CheckValue(val, "-312.5"))
		return 13;
	val *= (IntOS)0;
	if (!val.IsZero() || !CheckValue(val, "0"))
		return 14;
	return 0;
}

static Int32 TestDivisionAndPI()
{
	UTF8Char sbuff[2048];
	Math::BigFloat dividend(128, CSTR("5"));
	Math::BigFloat divisor(128, CSTR("2"));
	dividend /= NN<const Math::BigFloat>::FromPtr(&divisor);
	if (!CheckValue(dividend, "2.5"))
		return 1;

	dividend = CSTR("-7");
	dividend /= NN<const Math::BigFloat>::FromPtr(&divisor);
	if (!CheckValue(dividend, "-3.5"))
		return 2;

	dividend = CSTR("7");
	dividend /= (UIntOS)4;
	if (!CheckValue(dividend, "1.75"))
		return 3;

	dividend = CSTR("1");
	dividend /= (UIntOS)8;
	if (!CheckValue(dividend, "0.125"))
		return 4;

	dividend = CSTR("1.2");
	divisor = CSTR("-0.3");
	dividend /= NN<const Math::BigFloat>::FromPtr(&divisor);
	if (!CheckValue(dividend, "-4"))
		return 12;

	Math::BigFloat smallDividend(64, CSTR("1"));
	Math::BigFloat largeDivisor(256, CSTR("3"));
	smallDividend /= NN<const Math::BigFloat>::FromPtr(&largeDivisor);
	smallDividend.ToString(sbuff);
	if (strncmp((const Char*)sbuff, "0.333333333333333333333333333333", 32) != 0)
		return 9;

	dividend = CSTR("123.456");
	dividend /= NN<const Math::BigFloat>::FromPtr(&dividend);
	if (!CheckValue(dividend, "1"))
		return 5;

	dividend = CSTR("1");
	divisor = (IntOS)0;
	dividend /= NN<const Math::BigFloat>::FromPtr(&divisor);
	if (!dividend.IsNaN() || dividend.IsZero())
		return 6;
	if (!CheckValue(dividend, "NaN"))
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
	if (!CheckValue(dividend, "0"))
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

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	Int32 result = TestPowerAndSqrt();
	if (result != 0)
		return 90 + result;
	result = TestArithmetic();
	if (result != 0)
		return 60 + result;
	result = TestDivisionAndPI();
	if (result != 0)
		return 30 + result;
	return TestLn();
}
