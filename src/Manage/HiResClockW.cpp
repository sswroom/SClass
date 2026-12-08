#include "Stdafx.h"
#include "Manage/HiResClock.h"
#include <windows.h>

Manage::HiResClock::HiResClock()
{
	LARGE_INTEGER liSt;
	QueryPerformanceCounter(&liSt);
	this->stTime = liSt.QuadPart;
}

Manage::HiResClock::~HiResClock()
{
}

void Manage::HiResClock::Start()
{
	LARGE_INTEGER liSt;
	QueryPerformanceCounter(&liSt);
	this->stTime = liSt.QuadPart;
}

Double Manage::HiResClock::GetTimeDiff()
{
	LARGE_INTEGER liEd;
	LARGE_INTEGER liFreq;
	QueryPerformanceCounter(&liEd);
	QueryPerformanceFrequency(&liFreq);
	return (Double)(liEd.QuadPart - stTime) / (Double)liFreq.QuadPart;
}

Int64 Manage::HiResClock::GetTimeDiffus()
{
	LARGE_INTEGER liEd;
	LARGE_INTEGER liFreq;
	QueryPerformanceCounter(&liEd);
	QueryPerformanceFrequency(&liFreq);
	return (Int64)((Double)(liEd.QuadPart - stTime) / (Double)liFreq.QuadPart * 1000000.0);
}

Double Manage::HiResClock::GetAndRestart()
{
	LARGE_INTEGER liEd;
	LARGE_INTEGER liFreq;
	Double t;
	QueryPerformanceCounter(&liEd);
	QueryPerformanceFrequency(&liFreq);
	t = (Double)(liEd.QuadPart - this->stTime) / (Double)liFreq.QuadPart;
	this->stTime = liEd.QuadPart;
	return t;
}

Bool Manage::HiResClock::GetMonotonicTimeNS(OutParam<Int64> timeNS)
{
	LARGE_INTEGER counter;
	LARGE_INTEGER frequency;
	if (!QueryPerformanceCounter(&counter) || !QueryPerformanceFrequency(&frequency) || frequency.QuadPart <= 0)
		return false;
	timeNS.Set((counter.QuadPart / frequency.QuadPart) * 1000000000 +
		(Int64)((Double)(counter.QuadPart % frequency.QuadPart) / (Double)frequency.QuadPart * 1000000000.0));
	return true;
}
