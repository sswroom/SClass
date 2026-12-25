#include "Stdafx.h"
#include "Core/Core.h"
#include "IO/ConsoleWriter.h"
#include "Manage/HiResClock.h"
#include "Text/MyStringFloat.h"
#include "Text/StringBuilderUTF8.h"

class StrToDoubleSpeedTest
{
private:
	template <Bool Bounded> static Double Measure(Text::CStringZ input, UInt32 iterations, OutParam<Double> checksum);
	static Double Median(UnsafeArray<Double> samples);
	static Int32 RunValue(Text::CStringZ input, Double expectedValue);

public:
	static Int32 Run();
};

template <Bool Bounded> Double StrToDoubleSpeedTest::Measure(Text::CStringZ input, UInt32 iterations, OutParam<Double> checksum)
{
	Manage::HiResClock clock;
	Double sum = 0;
	clock.Start();
	for (UInt32 i = 0; i < iterations; i++)
	{
		Double value;
		Bool valid = Bounded ? Text::StrToDoubleC(input.v, input.leng, value) : Text::StrToDouble(input.v, value);
		if (!valid)
			return -1;
		sum += value;
	}
	Double elapsed = clock.GetTimeDiff();
	checksum.Set(sum);
	return elapsed * 1000000000.0 / iterations;
}

Double StrToDoubleSpeedTest::Median(UnsafeArray<Double> samples)
{
	for (UIntOS i = 1; i < 9; i++)
	{
		Double value = samples[i];
		UIntOS j = i;
		while (j > 0 && samples[j - 1] > value)
		{
			samples[j] = samples[j - 1];
			j--;
		}
		samples[j] = value;
	}
	return samples[4];
}

Int32 StrToDoubleSpeedTest::RunValue(Text::CStringZ input, Double expectedValue)
{
	const UInt32 iterations = 2000000;
	Double nullTimes[9];
	Double boundedTimes[9];
	IO::ConsoleWriter console;
	for (UIntOS sample = 0; sample < 9; sample++)
	{
		Double nullChecksum = 0;
		Double boundedChecksum = 0;
		if ((sample & 1) == 0)
		{
			nullTimes[sample] = Measure<false>(input, iterations, nullChecksum);
			boundedTimes[sample] = Measure<true>(input, iterations, boundedChecksum);
		}
		else
		{
			boundedTimes[sample] = Measure<true>(input, iterations, boundedChecksum);
			nullTimes[sample] = Measure<false>(input, iterations, nullChecksum);
		}
		if (nullTimes[sample] < 0 || boundedTimes[sample] < 0 ||
			nullChecksum != expectedValue * iterations || boundedChecksum != nullChecksum)
		{
			console.WriteLine(CSTR("Parser rejected input or checksum mismatch"));
			return 1;
		}
	}
	Double nullMedian = Median(nullTimes);
	Double boundedMedian = Median(boundedTimes);
	Text::StringBuilderUTF8 sb;
	sb.Append(CSTR("Input: "));
	sb.Append(input);
	sb.Append(CSTR("; iterations per sample: 2000000; samples: 9"));
	if (!console.WriteLine(sb.ToCString()))
		return 1;
	sb.ClearStr();
	sb.Append(CSTR("NUL-terminated median: "));
	sb.AppendDouble(nullMedian);
	sb.Append(CSTR(" ns/call; length-bounded median: "));
	sb.AppendDouble(boundedMedian);
	sb.Append(CSTR(" ns/call; length/NUL ratio: "));
	sb.AppendDouble(boundedMedian / nullMedian);
	if (!console.WriteLine(sb.ToCString()))
		return 1;
	return 0;
}

Int32 StrToDoubleSpeedTest::Run()
{
	if (RunValue(CSTR("42"), 42) != 0 ||
		RunValue(CSTR("12345.5"), 12345.5) != 0 ||
		RunValue(CSTR("-12345.5"), -12345.5) != 0 ||
		RunValue(CSTR("0.125"), 0.125) != 0 ||
		RunValue(CSTR("1.25e+3"), 1250) != 0 ||
		RunValue(CSTR("-1.25e-1"), -0.125) != 0)
		return 1;
	return 0;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	(void)progCtrl;
	return StrToDoubleSpeedTest::Run();
}
