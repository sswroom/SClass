#include "Stdafx.h"
#include "Core/Core.h"
#include "IO/ConsoleWriter.h"
#include "Manage/HiResClock.h"
#include "Text/MyString.h"
#include "Text/StringBuilderUTF8.h"

class StrToUInt32SpeedTest
{
private:
	struct TestValue
	{
		Text::CStringZ text;
		Int64 value;
	};
	template <Bool Signed, Bool Checked> static Double MeasureNullTerminated(Text::CStringZ value, UInt32 iterations, OutParam<Int64> checksum);
	template <Bool Signed, Bool Checked> static Double MeasureLengthBounded(Text::CStringZ value, UInt32 iterations, OutParam<Int64> checksum);
	static Double Median(UnsafeArray<Double> values, UIntOS count);
	template <Bool Signed, Bool Checked> static Int32 RunValue(Text::CStringZ value, Int64 expectedValue);

public:
	static Int32 Run();
};

template <Bool Signed, Bool Checked> Double StrToUInt32SpeedTest::MeasureNullTerminated(Text::CStringZ value, UInt32 iterations, OutParam<Int64> checksum)
{
	Manage::HiResClock clock;
	Int64 sum = 0;
	clock.Start();
	if (Checked && Signed)
	{
		Int32 parsedValue;
		for (UInt32 i = 0; i < iterations; i++)
		{
			if (!Text::StrToInt32(value.v, parsedValue))
				return -1;
			sum += parsedValue;
		}
	}
	else if (Checked)
	{
		UInt32 parsedValue;
		for (UInt32 i = 0; i < iterations; i++)
		{
			if (!Text::StrToUInt32(value.v, parsedValue))
				return -1;
			sum += parsedValue;
		}
	}
	else if (Signed)
	{
		for (UInt32 i = 0; i < iterations; i++)
		{
			sum += Text::StrToInt32(value.v);
		}
	}
	else
	{
		for (UInt32 i = 0; i < iterations; i++)
		{
			sum += Text::StrToUInt32(value.v);
		}
	}
	Double elapsed = clock.GetTimeDiff();
	checksum.Set(sum);
	return elapsed * 1000000000.0 / iterations;
}

template <Bool Signed, Bool Checked> Double StrToUInt32SpeedTest::MeasureLengthBounded(Text::CStringZ value, UInt32 iterations, OutParam<Int64> checksum)
{
	Manage::HiResClock clock;
	Int64 sum = 0;
	clock.Start();
	if (Checked && Signed)
	{
		Int32 parsedValue;
		for (UInt32 i = 0; i < iterations; i++)
		{
			if (!Text::StrToInt32C(value.v, value.leng, parsedValue))
				return -1;
			sum += parsedValue;
		}
	}
	else if (Checked)
	{
		UInt32 parsedValue;
		for (UInt32 i = 0; i < iterations; i++)
		{
			if (!Text::StrToUInt32C(value.v, value.leng, parsedValue))
				return -1;
			sum += parsedValue;
		}
	}
	else if (Signed)
	{
		for (UInt32 i = 0; i < iterations; i++)
		{
			sum += Text::StrToInt32C(value.v, value.leng);
		}
	}
	else
	{
		for (UInt32 i = 0; i < iterations; i++)
		{
			sum += Text::StrToUInt32C(value.v, value.leng);
		}
	}
	Double elapsed = clock.GetTimeDiff();
	checksum.Set(sum);
	return elapsed * 1000000000.0 / iterations;
}

Double StrToUInt32SpeedTest::Median(UnsafeArray<Double> values, UIntOS count)
{
	for (UIntOS i = 1; i < count; i++)
	{
		Double value = values[i];
		UIntOS j = i;
		while (j > 0 && values[j - 1] > value)
		{
			values[j] = values[j - 1];
			j--;
		}
		values[j] = value;
	}
	return values[count / 2];
}

template <Bool Signed, Bool Checked> Int32 StrToUInt32SpeedTest::RunValue(Text::CStringZ value, Int64 expectedValue)
{
	const UInt32 iterations = 5000000;
	const UInt32 sampleCount = 9;
	IO::ConsoleWriter console;
	Text::StringBuilderUTF8 sb;
	Double nullTerminatedTimes[9];
	Double lengthBoundedTimes[9];
	Int64 nullTerminatedChecksum = 0;
	Int64 lengthBoundedChecksum = 0;

	for (UInt32 sample = 0; sample < sampleCount; sample++)
	{
		Int64 checksum = 0;
		if ((sample & 1) == 0)
		{
			nullTerminatedTimes[sample] = MeasureNullTerminated<Signed, Checked>(value, iterations, checksum);
			nullTerminatedChecksum += checksum;
			lengthBoundedTimes[sample] = MeasureLengthBounded<Signed, Checked>(value, iterations, checksum);
			lengthBoundedChecksum += checksum;
		}
		else
		{
			lengthBoundedTimes[sample] = MeasureLengthBounded<Signed, Checked>(value, iterations, checksum);
			lengthBoundedChecksum += checksum;
			nullTerminatedTimes[sample] = MeasureNullTerminated<Signed, Checked>(value, iterations, checksum);
			nullTerminatedChecksum += checksum;
		}
		if (nullTerminatedTimes[sample] < 0 || lengthBoundedTimes[sample] < 0)
		{
			console.WriteLine(CSTR("Parser rejected benchmark input"));
			return 1;
		}
	}

	Int64 expectedChecksum = expectedValue * iterations * sampleCount;
	if (nullTerminatedChecksum != expectedChecksum || lengthBoundedChecksum != expectedChecksum)
	{
		console.WriteLine(CSTR("Parser checksum mismatch"));
		return 1;
	}

	Double nullTerminatedMedian = Median(nullTerminatedTimes, sampleCount);
	Double lengthBoundedMedian = Median(lengthBoundedTimes, sampleCount);
	sb.ClearStr();
	sb.Append(Signed ? CSTR("StrToInt32 ") : CSTR("StrToUInt32 "));
	sb.Append(Checked ? CSTR("Bool input: ") : CSTR("value input: "));
	sb.Append(value);
	sb.AppendC(UTF8STRC("; iterations per sample: "));
	sb.AppendU32(iterations);
	sb.AppendC(UTF8STRC("; samples: "));
	sb.AppendU32(sampleCount);
	if (!console.WriteLine(sb.ToCString()))
		return 1;

	sb.ClearStr();
	sb.AppendC(UTF8STRC("NUL-terminated median: "));
	sb.AppendDouble(nullTerminatedMedian);
	sb.AppendC(UTF8STRC(" ns/call"));
	if (!console.WriteLine(sb.ToCString()))
		return 1;

	sb.ClearStr();
	sb.AppendC(UTF8STRC("Length-bounded median: "));
	sb.AppendDouble(lengthBoundedMedian);
	sb.AppendC(UTF8STRC(" ns/call"));
	if (!console.WriteLine(sb.ToCString()))
		return 1;

	sb.ClearStr();
	sb.AppendC(UTF8STRC("Length/NUL ratio (lower is faster): "));
	sb.AppendDouble(lengthBoundedMedian / nullTerminatedMedian);
	if (!console.WriteLine(sb.ToCString()))
		return 1;
	return 0;
}

Int32 StrToUInt32SpeedTest::Run()
{
	const TestValue values[] = {{CSTR("7"), 7}, {CSTR("42"), 42}, {CSTR("12345"), 12345}, {CSTR("123456789"), 123456789}, {CSTR("4294967295"), 4294967295LL}};
	for (UIntOS i = 0; i < sizeof(values) / sizeof(values[0]); i++)
	{
		if (RunValue<false, false>(values[i].text, values[i].value) != 0)
			return 1;
	}
	const TestValue signedValues[] = {{CSTR("0"), 0}, {CSTR("42"), 42}, {CSTR("-42"), -42}, {CSTR("12345"), 12345}, {CSTR("-12345"), -12345}, {CSTR("2147483647"), 2147483647}, {CSTR("-2147483648"), -2147483648LL}};
	for (UIntOS i = 0; i < sizeof(signedValues) / sizeof(signedValues[0]); i++)
	{
		if (RunValue<true, false>(signedValues[i].text, signedValues[i].value) != 0)
			return 1;
	}
	const TestValue hexValues[] = {{CSTR("0x7"), 7}, {CSTR("0x2A"), 42}, {CSTR("0x12345"), 74565}, {CSTR("0xffffffff"), 4294967295LL}};
	for (UIntOS i = 0; i < sizeof(hexValues) / sizeof(hexValues[0]); i++)
	{
		if (RunValue<false, true>(hexValues[i].text, hexValues[i].value) != 0)
			return 1;
	}
	const TestValue signedHexValues[] = {{CSTR("0x2A"), 42}, {CSTR("-0x2A"), -42}, {CSTR("0x12345"), 74565}, {CSTR("-0x12345"), -74565}, {CSTR("0x7fffffff"), 2147483647}, {CSTR("-0x80000000"), -2147483648LL}};
	for (UIntOS i = 0; i < sizeof(signedHexValues) / sizeof(signedHexValues[0]); i++)
	{
		if (RunValue<true, true>(signedHexValues[i].text, signedHexValues[i].value) != 0)
			return 1;
	}
	return 0;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	(void)progCtrl;
	return StrToUInt32SpeedTest::Run();
}
