#include "Stdafx.h"
#include "Core/Core.h"
#include "IO/ConsoleWriter.h"
#include "Manage/HiResClock.h"
#include "Text/MyString.h"
#include "Text/StringBuilderUTF8.h"

class StrCompareSpeedTest
{
private:
	template <Bool IgnoreCase, Bool Bounded> static Double Measure(Text::CStringZ a, Text::CStringZ b, OutParam<Int64> checksum);
	static Double Median(UnsafeArray<Double> samples);
	template <Bool IgnoreCase> static Int32 RunPair(Text::CStringZ a, Text::CStringZ b, IntOS expected);

public:
	static Int32 Run();
};

template <Bool IgnoreCase, Bool Bounded> Double StrCompareSpeedTest::Measure(Text::CStringZ a, Text::CStringZ b, OutParam<Int64> checksum)
{
	Manage::HiResClock clock;
	Int64 sum = 0;
	clock.Start();
	for (UInt32 i = 0; i < 2000000; i++)
	{
		if (Bounded)
			sum += IgnoreCase ? Text::StrCompareICaseC(a.v, a.leng, b.v, b.leng) : Text::StrCompareC(a.v, a.leng, b.v, b.leng);
		else
			sum += IgnoreCase ? Text::StrCompareICase(a.v, b.v) : Text::StrCompare(a.v, b.v);
	}
	Double elapsed = clock.GetTimeDiff();
	checksum.Set(sum);
	return elapsed * 500.0;
}

Double StrCompareSpeedTest::Median(UnsafeArray<Double> samples)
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

template <Bool IgnoreCase> Int32 StrCompareSpeedTest::RunPair(Text::CStringZ a, Text::CStringZ b, IntOS expected)
{
	Double nullTimes[9];
	Double boundedTimes[9];
	IO::ConsoleWriter console;
	for (UIntOS i = 0; i < 9; i++)
	{
		Int64 nullSum;
		Int64 boundedSum;
		if ((i & 1) == 0)
		{
			nullTimes[i] = Measure<IgnoreCase, false>(a, b, nullSum);
			boundedTimes[i] = Measure<IgnoreCase, true>(a, b, boundedSum);
		}
		else
		{
			boundedTimes[i] = Measure<IgnoreCase, true>(a, b, boundedSum);
			nullTimes[i] = Measure<IgnoreCase, false>(a, b, nullSum);
		}
		if (nullSum != (Int64)expected * 2000000 || boundedSum != nullSum)
		{
			console.WriteLine(CSTR("Comparison checksum mismatch"));
			return 1;
		}
	}
	Double nullMedian = Median(nullTimes);
	Double boundedMedian = Median(boundedTimes);
	Text::StringBuilderUTF8 sb;
	sb.Append(IgnoreCase ? CSTR("ICase: ") : CSTR("Case-sensitive: "));
	sb.Append(a);
	sb.Append(CSTR(" / "));
	sb.Append(b);
	sb.Append(CSTR("; NUL: "));
	sb.AppendDouble(nullMedian);
	sb.Append(CSTR(" ns/call; length: "));
	sb.AppendDouble(boundedMedian);
	sb.Append(CSTR(" ns/call; length/NUL: "));
	sb.AppendDouble(boundedMedian / nullMedian);
	return console.WriteLine(sb.ToCString()) ? 0 : 1;
}

Int32 StrCompareSpeedTest::Run()
{
	IO::ConsoleWriter console;
	if (!console.WriteLine(CSTR("Iterations per sample: 2000000; samples: 9")))
		return 1;
	if (RunPair<false>(CSTR("alpha"), CSTR("alpha"), 0) != 0 ||
		RunPair<false>(CSTR("alpha"), CSTR("beta"), -1) != 0 ||
		RunPair<false>(CSTR("abcdefghijklmnopqrstuvwxy1"), CSTR("abcdefghijklmnopqrstuvwxy2"), -1) != 0 ||
		RunPair<false>(CSTR("file2"), CSTR("file10"), -1) != 0 ||
		RunPair<false>(CSTR("file002x"), CSTR("file2x"), 0) != 0 ||
		RunPair<false>(CSTR("file123456789a"), CSTR("file123456789b"), -1) != 0 ||
		RunPair<true>(CSTR("AlPhA"), CSTR("alpha"), 0) != 0 ||
		RunPair<true>(CSTR("ALPHA"), CSTR("beta"), -1) != 0 ||
		RunPair<true>(CSTR("abcdefghijklmnopqrstuvwxy1"), CSTR("ABCDEFGHIJKLMNOPQRSTUVWXY2"), -1) != 0 ||
		RunPair<true>(CSTR("FILE2"), CSTR("file10"), -1) != 0 ||
		RunPair<true>(CSTR("FILE002X"), CSTR("file2x"), 0) != 0 ||
		RunPair<true>(CSTR("file123456789a"), CSTR("file123456789b"), -1) != 0)
		return 1;
	return 0;
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	(void)progCtrl;
	return StrCompareSpeedTest::Run();
}
