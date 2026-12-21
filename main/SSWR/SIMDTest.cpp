#include "Stdafx.h"
#include "SIMD.h"
#include "MyMemory.h"
#include "Core/Core.h"
#include "IO/ConsoleWriter.h"
#include "Text/StringBuilderUTF8.h"

#include <stdio.h>

Bool failOnly = false;
Bool testFailed = false;
NN<IO::ConsoleWriter> console;

void UInt8x4Cmp(UInt8x4 u8x4, UnsafeArray<const UTF8Char> funcName, UIntOS nameLen, UInt8 val1, UInt8 val2, UInt8 val3, UInt8 val4)
{
	UInt8 buff[4];
	Text::StringBuilderUTF8 sb;
	Bool succ;
	PStoreUInt8x4(buff, u8x4);
	if (buff[0] == val1 && buff[1] == val2 && buff[2] == val3 && buff[3] == val4)
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" success"));
		succ = true;
	}
	else
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" failed"));
		succ = false;
	}
	if (!succ) testFailed = true;
	if (!failOnly || !succ)
	{
		console->WriteLine(sb.ToCString());
	}
}

void UInt8x8Cmp(UInt8x8 u8x8, UnsafeArray<const UTF8Char> funcName, UIntOS nameLen, UInt8 val1, UInt8 val2, UInt8 val3, UInt8 val4, UInt8 val5, UInt8 val6, UInt8 val7, UInt8 val8)
{
	UInt8 buff[8];
	Text::StringBuilderUTF8 sb;
	Bool succ;
	PStoreUInt8x8(buff, u8x8);
	if (buff[0] == val1 && buff[1] == val2 && buff[2] == val3 && buff[3] == val4 && buff[4] == val5 && buff[5] == val6 && buff[6] == val7 && buff[7] == val8)
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" success"));
		succ = true;
	}
	else
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" failed"));
		succ = false;
	}
	if (!succ) testFailed = true;
	if (!failOnly || !succ)
	{
		console->WriteLine(sb.ToCString());
	}
}

void UInt8x16Cmp(UInt8x16 u8x16, UnsafeArray<const UTF8Char> funcName, UIntOS nameLen, UInt8 val1, UInt8 val2, UInt8 val3, UInt8 val4, UInt8 val5, UInt8 val6, UInt8 val7, UInt8 val8,
		UInt8 val9, UInt8 val10, UInt8 val11, UInt8 val12, UInt8 val13, UInt8 val14, UInt8 val15, UInt8 val16)
{
	UInt8 buff[16];
	Text::StringBuilderUTF8 sb;
	Bool succ;
	PStoreUInt8x16(buff, u8x16);
	if (buff[0] == val1 && buff[1] == val2 && buff[2] == val3 && buff[3] == val4 && buff[4] == val5 && buff[5] == val6 && buff[6] == val7 && buff[7] == val8 &&
		buff[8] == val9 && buff[9] == val10 && buff[10] == val11 && buff[11] == val12 && buff[12] == val13 && buff[13] == val14 && buff[14] == val15 && buff[15] == val16)
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" success"));
		succ = true;
	}
	else
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" failed"));
		succ = false;
	}
	if (!succ) testFailed = true;
	if (!failOnly || !succ)
	{
		console->WriteLine(sb.ToCString());
	}
}

void Int16x4Cmp(Int16x4 i16x4, UnsafeArray<const UTF8Char> funcName, UIntOS nameLen, Int16 val1, Int16 val2, Int16 val3, Int16 val4)
{
	Int16 buff[4];
	Text::StringBuilderUTF8 sb;
	Bool succ;
	PStoreInt16x4(buff, i16x4);
	if (buff[0] == val1 && buff[1] == val2 && buff[2] == val3 && buff[3] == val4)
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" success"));
		succ = true;
	}
	else
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" failed"));
		succ = false;
	}
	if (!succ) testFailed = true;
	if (!failOnly || !succ)
	{
		console->WriteLine(sb.ToCString());
	}
}

void UInt16x4Cmp(UInt16x4 u16x4, UnsafeArray<const UTF8Char> funcName, UIntOS nameLen, UInt16 val1, UInt16 val2, UInt16 val3, UInt16 val4)
{
	UInt16 buff[4];
	Text::StringBuilderUTF8 sb;
	Bool succ;
	PStoreUInt16x4(buff, u16x4);
	if (buff[0] == val1 && buff[1] == val2 && buff[2] == val3 && buff[3] == val4)
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" success"));
		succ = true;
	}
	else
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" failed"));
		succ = false;
	}
	if (!succ) testFailed = true;
	if (!failOnly || !succ)
	{
		console->WriteLine(sb.ToCString());
	}
}

void Int16x8Cmp(Int16x8 i16x8, UnsafeArray<const UTF8Char> funcName, UIntOS nameLen, Int16 val1, Int16 val2, Int16 val3, Int16 val4, Int16 val5, Int16 val6, Int16 val7, Int16 val8)
{
	Int16 buff[8];
	Text::StringBuilderUTF8 sb;
	Bool succ;
	PStoreInt16x8(buff, i16x8);
	if (buff[0] == val1 && buff[1] == val2 && buff[2] == val3 && buff[3] == val4 && buff[4] == val5 && buff[5] == val6 && buff[6] == val7 && buff[7] == val8)
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" success"));
		succ = true;
	}
	else
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" failed"));
		succ = false;
	}
	if (!succ) testFailed = true;
	if (!failOnly || !succ)
	{
		console->WriteLine(sb.ToCString());
	}
}

void UInt16x8Cmp(UInt16x8 u16x8, UnsafeArray<const UTF8Char> funcName, UIntOS nameLen, UInt16 val1, UInt16 val2, UInt16 val3, UInt16 val4, UInt16 val5, UInt16 val6, UInt16 val7, UInt16 val8)
{
	UInt16 buff[8];
	Text::StringBuilderUTF8 sb;
	Bool succ;
	PStoreUInt16x8(buff, u16x8);
	if (buff[0] == val1 && buff[1] == val2 && buff[2] == val3 && buff[3] == val4 && buff[4] == val5 && buff[5] == val6 && buff[6] == val7 && buff[7] == val8)
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" success"));
		succ = true;
	}
	else
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" failed"));
		succ = false;
	}
	if (!succ) testFailed = true;
	if (!failOnly || !succ)
	{
		console->WriteLine(sb.ToCString());
	}
}

void Int32x4Cmp(Int32x4 i32x4, UnsafeArray<const UTF8Char> funcName, UIntOS nameLen, Int32 val1, Int32 val2, Int32 val3, Int32 val4)
{
	Int32 buff[4];
	Text::StringBuilderUTF8 sb;
	Bool succ;
	PStoreInt32x4(buff, i32x4);
	if (buff[0] == val1 && buff[1] == val2 && buff[2] == val3 && buff[3] == val4)
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" success"));
		succ = true;
	}
	else
	{
		sb.AppendC(funcName, nameLen);
		sb.AppendC(UTF8STRC(" failed"));
		succ = false;
	}
	if (!succ) testFailed = true;
	if (!failOnly || !succ)
	{
		console->WriteLine(sb.ToCString());
	}
}

void CmpResult(Bool result, UnsafeArray<const UTF8Char> funcName, UIntOS nameLen)
{
	if (!result) testFailed = true;
	if (!failOnly || !result)
	{
		Text::StringBuilderUTF8 sb;
		if (result)
		{
			sb.AppendC(funcName, nameLen);
			sb.AppendC(UTF8STRC(" success"));
		}
		else
		{
			sb.AppendC(funcName, nameLen);
			sb.AppendC(UTF8STRC(" failed"));
		}
		console->WriteLine(sb.ToCString());
	}
}

void Doublex2Cmp(Doublex2 val, UnsafeArray<const UTF8Char> funcName, UIntOS nameLen, Double lo, Double hi)
{
	alignas(16) Double buff[2];
	PStoreDoublex2(buff, val);
	CmpResult(buff[0] == lo && buff[1] == hi, funcName, nameLen);
}

#if defined(ENABLE_SSE) && (defined(CPU_X86_64) || defined(CPU_X86_32))
void Singlex4Cmp(Singlex4 val, UnsafeArray<const UTF8Char> funcName, UIntOS nameLen, Single a, Single b, Single c, Single d)
{
	Single buff[4];
	_mm_storeu_ps(buff, val);
	CmpResult(buff[0] == a && buff[1] == b && buff[2] == c && buff[3] == d, funcName, nameLen);
}
#endif

void PrintValUInt8x4(UInt8x4 val)
{
	UInt8 buff[4];
	PStoreUInt8x4(buff, val);
	printf("Val[0] = %x\r\n", buff[0]);
	printf("Val[1] = %x\r\n", buff[1]);
	printf("Val[2] = %x\r\n", buff[2]);
	printf("Val[3] = %x\r\n", buff[3]);
}

void PrintValUInt8x8(UInt8x8 val)
{
	UInt8 buff[8];
	PStoreUInt8x8(buff, val);
	printf("Val[0] = %x\r\n", buff[0]);
	printf("Val[1] = %x\r\n", buff[1]);
	printf("Val[2] = %x\r\n", buff[2]);
	printf("Val[3] = %x\r\n", buff[3]);
	printf("Val[4] = %x\r\n", buff[4]);
	printf("Val[5] = %x\r\n", buff[5]);
	printf("Val[6] = %x\r\n", buff[6]);
	printf("Val[7] = %x\r\n", buff[7]);
}

void PrintValUInt8x16(UInt8x16 val)
{
	UInt8 buff[16];
	PStoreUInt8x16(buff, val);
	printf("Val[0] = %x\r\n", buff[0]);
	printf("Val[1] = %x\r\n", buff[1]);
	printf("Val[2] = %x\r\n", buff[2]);
	printf("Val[3] = %x\r\n", buff[3]);
	printf("Val[4] = %x\r\n", buff[4]);
	printf("Val[5] = %x\r\n", buff[5]);
	printf("Val[6] = %x\r\n", buff[6]);
	printf("Val[7] = %x\r\n", buff[7]);
	printf("Val[8] = %x\r\n", buff[8]);
	printf("Val[9] = %x\r\n", buff[9]);
	printf("Val[10] = %x\r\n", buff[10]);
	printf("Val[11] = %x\r\n", buff[11]);
	printf("Val[12] = %x\r\n", buff[12]);
	printf("Val[13] = %x\r\n", buff[13]);
	printf("Val[14] = %x\r\n", buff[14]);
	printf("Val[15] = %x\r\n", buff[15]);
}

void PrintValUInt16x4(UInt16x4 val)
{
	printf("Val[0] = %x\r\n", PEXTUW4(val, 0));
	printf("Val[1] = %x\r\n", PEXTUW4(val, 1));
	printf("Val[2] = %x\r\n", PEXTUW4(val, 2));
	printf("Val[3] = %x\r\n", PEXTUW4(val, 3));
}

void PrintValUInt16x8(UInt16x8 val)
{
	printf("Val[0] = %x\r\n", PEXTUW8(val, 0));
	printf("Val[1] = %x\r\n", PEXTUW8(val, 1));
	printf("Val[2] = %x\r\n", PEXTUW8(val, 2));
	printf("Val[3] = %x\r\n", PEXTUW8(val, 3));
	printf("Val[4] = %x\r\n", PEXTUW8(val, 4));
	printf("Val[5] = %x\r\n", PEXTUW8(val, 5));
	printf("Val[6] = %x\r\n", PEXTUW8(val, 6));
	printf("Val[7] = %x\r\n", PEXTUW8(val, 7));
}

void PrintValInt16x4(Int16x4 val)
{
	printf("Val[0] = %x\r\n", PEXTW4(val, 0));
	printf("Val[1] = %x\r\n", PEXTW4(val, 1));
	printf("Val[2] = %x\r\n", PEXTW4(val, 2));
	printf("Val[3] = %x\r\n", PEXTW4(val, 3));
}

void PrintValInt16x8(Int16x8 val)
{
	printf("Val[0] = %x\r\n", PEXTW8(val, 0));
	printf("Val[1] = %x\r\n", PEXTW8(val, 1));
	printf("Val[2] = %x\r\n", PEXTW8(val, 2));
	printf("Val[3] = %x\r\n", PEXTW8(val, 3));
	printf("Val[4] = %x\r\n", PEXTW8(val, 4));
	printf("Val[5] = %x\r\n", PEXTW8(val, 5));
	printf("Val[6] = %x\r\n", PEXTW8(val, 6));
	printf("Val[7] = %x\r\n", PEXTW8(val, 7));
}

void PrintValInt32x4(Int32x4 val)
{
	printf("Val[0] = %x\r\n", PEXTD4(val, 0));
	printf("Val[1] = %x\r\n", PEXTD4(val, 1));
	printf("Val[2] = %x\r\n", PEXTD4(val, 2));
	printf("Val[3] = %x\r\n", PEXTD4(val, 3));
}

Int32 MyMain(NN<Core::ProgControl> progCtrl)
{
	UnsafeArray<UInt8> abuff = MemAllocAArr(UInt8, 32);
	abuff[0] = 0x00;
	abuff[1] = 0x11;
	abuff[2] = 0x22;
	abuff[3] = 0x33;
	abuff[4] = 0x44;
	abuff[5] = 0x55;
	abuff[6] = 0x66;
	abuff[7] = 0x77;
	abuff[8] = 0x88;
	abuff[9] = 0x99;
	abuff[10] = 0xAA;
	abuff[11] = 0xBB;
	abuff[12] = 0xCC;
	abuff[13] = 0xDD;
	abuff[14] = 0xEE;
	abuff[15] = 0xFF;
	abuff[16] = 0xFF;
	abuff[17] = 0xEE;
	abuff[18] = 0xDD;
	abuff[19] = 0xCC;
	abuff[20] = 0xBB;
	abuff[21] = 0xAA;
	abuff[22] = 0x99;
	abuff[23] = 0x88;
	abuff[24] = 0x77;
	abuff[25] = 0x66;
	abuff[26] = 0x55;
	abuff[27] = 0x44;
	abuff[28] = 0x33;
	abuff[29] = 0x22;
	abuff[30] = 0x11;
	abuff[31] = 0x00;
	NEW_CLASSNN(console, IO::ConsoleWriter());
	UInt8x4Cmp(PUInt8x4Clear(), UTF8STRC("PUInt8x4Clear"), 0, 0, 0, 0);
	UInt8x8Cmp(PUInt8x8Clear(), UTF8STRC("PUInt8x8Clear"), 0, 0, 0, 0, 0, 0, 0, 0);
	UInt8x16Cmp(PUInt8x16Clear(), UTF8STRC("PUInt8x16Clear"), 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0);
	Int16x4Cmp(PInt16x4Clear(), UTF8STRC("PInt16x4Clear"), 0, 0, 0, 0);
	UInt16x4Cmp(PUInt16x4Clear(), UTF8STRC("PUInt16x4Clear"), 0, 0, 0, 0);
	Int16x8Cmp(PInt16x8Clear(), UTF8STRC("PInt16x8Clear"), 0, 0, 0, 0, 0, 0, 0, 0);
	UInt16x8Cmp(PUInt16x8Clear(), UTF8STRC("PUInt16x8Clear"), 0, 0, 0, 0, 0, 0, 0, 0);
	Int32x4Cmp(PInt32x4Clear(), UTF8STRC("PInt32x4Clear"), 0, 0, 0, 0);
	UInt8x4Cmp(PUInt8x4SetA(129), UTF8STRC("PUInt8x4SetA"), 129, 129, 129, 129);
	UInt8x8Cmp(PUInt8x8SetA(129), UTF8STRC("PUInt8x8SetA"), 129, 129, 129, 129, 129, 129, 129, 129);
	UInt8x16Cmp(PUInt8x16SetA(129), UTF8STRC("PUInt8x16SetA"), 129, 129, 129, 129, 129, 129, 129, 129, 129, 129, 129, 129, 129, 129, 129, 129);
	Int16x4Cmp(PInt16x4SetA(-777), UTF8STRC("PInt16x4SetA"), -777, -777, -777, -777);
	UInt16x4Cmp(PUInt16x4SetA(0x8765), UTF8STRC("PUInt16x4SetA"), 0x8765, 0x8765, 0x8765, 0x8765);
	Int16x8Cmp(PInt16x8SetA(-777), UTF8STRC("PInt16x8SetA"), -777, -777, -777, -777, -777, -777, -777, -777);
	UInt16x8Cmp(PUInt16x8SetA(0x8765), UTF8STRC("PUInt16x8SetA"), 0x8765, 0x8765, 0x8765, 0x8765, 0x8765, 0x8765, 0x8765, 0x8765);
	Int32x4Cmp(PInt32x4SetA(-12345), UTF8STRC("PInt32x4SetA"), -12345, -12345, -12345, -12345);
	UInt8x4Cmp(PLoadUInt8x4(&abuff[0]), UTF8STRC("PLoadUInt8x4"), 0x00, 0x11, 0x22, 0x33);
	UInt8x8Cmp(PLoadUInt8x8(&abuff[0]), UTF8STRC("PLoadUInt8x8"), 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77);
	UInt8x16Cmp(PLoadUInt8x16(&abuff[0]), UTF8STRC("PLoadUInt8x16"), 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF);
	Int16x4Cmp(PLoadInt16x4(&abuff[0]), UTF8STRC("PLoadInt16x4"), 0x1100, 0x3322, 0x5544, 0x7766);
	UInt16x4Cmp(PLoadUInt16x4(&abuff[0]), UTF8STRC("PLoadUInt16x4"), 0x1100, 0x3322, 0x5544, 0x7766);
	Int16x8Cmp(PLoadInt16x8(&abuff[0]), UTF8STRC("PLoadInt16x8"), 0x1100, 0x3322, 0x5544, 0x7766, (Int16)0x9988, (Int16)0xBBAA, (Int16)0xDDCC, (Int16)0xFFEE);
	Int16x8Cmp(PLoadInt16x8A(&abuff[0]), UTF8STRC("PLoadInt16x8A"), 0x1100, 0x3322, 0x5544, 0x7766, (Int16)0x9988, (Int16)0xBBAA, (Int16)0xDDCC, (Int16)0xFFEE);
	UInt16x8Cmp(PLoadUInt16x8(&abuff[0]), UTF8STRC("PLoadUInt16x8"), 0x1100, 0x3322, 0x5544, 0x7766, 0x9988, 0xBBAA, 0xDDCC, 0xFFEE);
	UInt16x8Cmp(PLoadUInt16x8A(&abuff[0]), UTF8STRC("PLoadUInt16x8A"), 0x1100, 0x3322, 0x5544, 0x7766, 0x9988, 0xBBAA, 0xDDCC, 0xFFEE);
	Int32x4Cmp(PLoadInt32x4(&abuff[0]), UTF8STRC("PLoadInt32x4"), 0x33221100, 0x77665544, (Int32)0xBBAA9988, (Int32)0xFFEEDDCC);
	Int32x4Cmp(PLoadInt32x4A(&abuff[0]), UTF8STRC("PLoadInt32x4A"), 0x33221100, 0x77665544, (Int32)0xBBAA9988, (Int32)0xFFEEDDCC);
	Int16x8Cmp(PMLoadInt16x4(&abuff[0], &abuff[16]), UTF8STRC("PMLoadInt16x4"), (Int16)0xEEFF, (Int16)0xCCDD, (Int16)0xAABB, (Int16)0x8899, 0x1100, 0x3322, 0x5544, 0x7766);
	Int16x4Cmp(PCONVU16x4_I(PLoadUInt16x4(&abuff[0])), UTF8STRC("PCONVU16x4_I"), 0x1100, 0x3322, 0x5544, 0x7766);
	UInt16x4Cmp(PCONVI16x4_U(PLoadInt16x4(&abuff[0])), UTF8STRC("PCONVI16x4_U"), 0x1100, 0x3322, 0x5544, 0x7766);
	Int16x8Cmp(PCONVU16x8_I(PLoadUInt16x8(&abuff[0])), UTF8STRC("PCONVU16x8_I"), 0x1100, 0x3322, 0x5544, 0x7766, (Int16)0x9988, (Int16)0xBBAA, (Int16)0xDDCC, (Int16)0xFFEE);
	UInt16x8Cmp(PCONVI16x8_U(PLoadInt16x8(&abuff[0])), UTF8STRC("PCONVI16x8_U"), 0x1100, 0x3322, 0x5544, 0x7766, 0x9988, 0xBBAA, 0xDDCC, 0xFFEE);
	UInt16x4 u16x4 = PLoadUInt16x4(&abuff[0]);
	Int16x4 i16x4 = PLoadInt16x4(&abuff[0]);
	UInt16x8 u16x8 = PLoadUInt16x8(&abuff[0]);
	Int16x8 i16x8 = PLoadInt16x8(&abuff[0]);
	Int32x4 i32x4 = PLoadInt32x4(&abuff[0]);
	CmpResult(PEXTUW4(u16x4, 0) == 0x1100 && PEXTUW4(u16x4, 1) == 0x3322 && PEXTUW4(u16x4, 2) == 0x5544 && PEXTUW4(u16x4, 3) == 0x7766, UTF8STRC("PEXTUW4"));
	CmpResult(PEXTW4(i16x4, 0) == 0x1100 && PEXTW4(i16x4, 1) == 0x3322 && PEXTW4(i16x4, 2) == 0x5544 && PEXTW4(i16x4, 3) == 0x7766, UTF8STRC("PEXTW4"));
	CmpResult(PEXTUW8(u16x8, 0) == 0x1100 && PEXTUW8(u16x8, 1) == 0x3322 && PEXTUW8(u16x8, 2) == 0x5544 && PEXTUW8(u16x8, 3) == 0x7766 &&
		PEXTUW8(u16x8, 4) == 0x9988 && PEXTUW8(u16x8, 5) == 0xBBAA && PEXTUW8(u16x8, 6) == 0xDDCC && PEXTUW8(u16x8, 7) == 0xFFEE, UTF8STRC("PEXTUW8"));
	CmpResult(PEXTW8(i16x8, 0) == 0x1100 && PEXTW8(i16x8, 1) == 0x3322 && PEXTW8(i16x8, 2) == 0x5544 && PEXTW8(i16x8, 3) == 0x7766 &&
		PEXTW8(i16x8, 4) == (Int16)0x9988 && PEXTW8(i16x8, 5) == (Int16)0xBBAA && PEXTW8(i16x8, 6) == (Int16)0xDDCC && PEXTW8(i16x8, 7) == (Int16)0xFFEE, UTF8STRC("PEXTW8"));
	CmpResult(PEXTD4(i32x4, 0) == 0x33221100 && PEXTD4(i32x4, 1) == 0x77665544 && PEXTD4(i32x4, 2) == (Int32)0xBBAA9988 && PEXTD4(i32x4, 3) == (Int32)0xFFEEDDCC, UTF8STRC("PEXTD4"));
	u16x4 = PINSUW4(PINSUW4(u16x4, 1, 0x1234), 3, 0x4567);
	UInt16x4Cmp(PINSUW4(PINSUW4(u16x4, 1, 0x1234), 3, 0x4567), UTF8STRC("PINSUW4"), 0x1100, 0x1234, 0x5544, 0x4567);
	UInt8x8Cmp(PUNPCKUBB4(PLoadUInt8x4(&abuff[0]), PLoadUInt8x4(&abuff[16])), UTF8STRC("PUNPCKUBB4"), 0x00, 0xFF, 0x11, 0xEE, 0x22, 0xDD, 0x33, 0xCC);
	UInt16x4Cmp(PUNPCKUBW4(PLoadUInt8x4(&abuff[0]), PLoadUInt8x4(&abuff[16])), UTF8STRC("PUNPCKUBW4"), 0xFF00, 0xEE11, 0xDD22, 0xCC33);
	UInt16x8Cmp(PUNPCKLUBW8(PLoadUInt8x16(&abuff[0]), PLoadUInt8x16(&abuff[16])), UTF8STRC("PUNPCKLUBW8"), 0xFF00, 0xEE11, 0xDD22, 0xCC33, 0xBB44, 0xAA55, 0x9966, 0x8877);
	UInt16x8Cmp(PUNPCKHUBW8(PLoadUInt8x16(&abuff[0]), PLoadUInt8x16(&abuff[16])), UTF8STRC("PUNPCKHUBW8"), 0x7788, 0x6699, 0x55AA, 0x44BB, 0x33CC, 0x22DD, 0x11EE, 0x00FF);
	Int16x8Cmp(PUNPCKWW4(PLoadInt16x4(&abuff[0]), PLoadInt16x4(&abuff[16])), UTF8STRC("PUNPCKWW4"), (Int16)0x1100, (Int16)0xEEFF, (Int16)0x3322, (Int16)0xCCDD, (Int16)0x5544, (Int16)0xAABB, (Int16)0x7766, (Int16)0x8899);
	Int16x8Cmp(PUNPCKLWW8(PLoadInt16x8(&abuff[0]), PLoadInt16x8(&abuff[16])), UTF8STRC("PUNPCKLWW8"), (Int16)0x1100, (Int16)0xEEFF, (Int16)0x3322, (Int16)0xCCDD, (Int16)0x5544, (Int16)0xAABB, (Int16)0x7766, (Int16)0x8899);
	Int16x8Cmp(PUNPCKHWW8(PLoadInt16x8(&abuff[0]), PLoadInt16x8(&abuff[16])), UTF8STRC("PUNPCKHWW8"), (Int16)0x9988, (Int16)0x6677, (Int16)0xBBAA, (Int16)0x4455, (Int16)0xDDCC, (Int16)0x2233, (Int16)0xFFEE, (Int16)0x0011);
	Int32x4Cmp(PUNPCKLWD4(PLoadInt16x8(&abuff[0]), PLoadInt16x8(&abuff[16])), UTF8STRC("PUNPCKLWD4"), (Int32)0xEEFF1100, (Int32)0xCCDD3322, (Int32)0xAABB5544, (Int32)0x88997766);
	Int32x4Cmp(PUNPCKHWD4(PLoadInt16x8(&abuff[0]), PLoadInt16x8(&abuff[16])), UTF8STRC("PUNPCKHWD4"), (Int32)0x66779988, (Int32)0x4455BBAA, (Int32)0x2233DDCC, (Int32)0x0011FFEE);
	Int32x4Cmp(PUNPCKWD4(PLoadInt16x4(&abuff[0]), PLoadInt16x4(&abuff[16])), UTF8STRC("PUNPCKWD4"), (Int32)0xEEFF1100, (Int32)0xCCDD3322, (Int32)0xAABB5544, (Int32)0x88997766);
	Int16x8Cmp(PMergeW4(PLoadInt16x4(&abuff[0]), PLoadInt16x4(&abuff[16])), UTF8STRC("PMergeW4"), (Int16)0x1100, (Int16)0x3322, (Int16)0x5544, (Int16)0x7766, (Int16)0xEEFF, (Int16)0xCCDD, (Int16)0xAABB, (Int16)0x8899);
	Int16x8Cmp(PMergeLW4(PLoadInt16x8(&abuff[0]), PLoadInt16x8(&abuff[16])), UTF8STRC("PMergeLW4"), (Int16)0x1100, (Int16)0x3322, (Int16)0x5544, (Int16)0x7766, (Int16)0xEEFF, (Int16)0xCCDD, (Int16)0xAABB, (Int16)0x8899);
	Int16x8Cmp(PMergeHW4(PLoadInt16x8(&abuff[0]), PLoadInt16x8(&abuff[16])), UTF8STRC("PMergeHW4"), (Int16)0x9988, (Int16)0xBBAA, (Int16)0xDDCC, (Int16)0xFFEE, (Int16)0x6677, (Int16)0x4455, (Int16)0x2233, (Int16)0x0011);
	Int16x8Cmp(PMergeSARDW4(PLoadInt32x4(&abuff[0]), PLoadInt32x4(&abuff[16]), 16), UTF8STRC("PMergeSARDW4 16"), (Int16)0x3322, (Int16)0x7766, (Int16)0xBBAA, (Int16)0xFFEE, (Int16)0xCCDD, (Int16)0x8899, (Int16)0x4455, (Int16)0x0011);
	Int16x8Cmp(PMergeSARDW4(PLoadInt32x4(&abuff[0]), PLoadInt32x4(&abuff[16]), 15), UTF8STRC("PMergeSARDW4 15"), (Int16)0x6644, (Int16)0x7FFF, (Int16)0x8000, (Int16)0xFFDD, (Int16)0x99BB, (Int16)0x8000, (Int16)0x7FFF, (Int16)0x0022);
	Int16x4Cmp(PSALW4(PLoadInt16x4(&abuff[16]), 1), UTF8STRC("PSALW4"), (Int16)0xDDFE, (Int16)0x99BA, (Int16)0x5576, (Int16)0x1132);
	UInt16x4Cmp(PSHRW4(PLoadUInt16x4(&abuff[16]), 1), UTF8STRC("PSHRW4"), 0x777F, 0x666E, 0x555D, 0x444C);
	UInt16x8Cmp(PSHRW8(PLoadUInt16x8(&abuff[16]), 1), UTF8STRC("PSHRW8"), 0x777F, 0x666E, 0x555D, 0x444C, 0x333B, 0x222A, 0x1119, 0x0008);
	Int16x4Cmp(PSARW4(PLoadInt16x4(&abuff[16]), 1), UTF8STRC("PSARW4"), (Int16)0xF77F, (Int16)0xE66E, (Int16)0xD55D, (Int16)0xC44C);
	Int16x8Cmp(PSARW8(PLoadInt16x8(&abuff[16]), 1), UTF8STRC("PSARW8"), (Int16)0xF77F, (Int16)0xE66E, (Int16)0xD55D, (Int16)0xC44C, (Int16)0x333B, (Int16)0x222A, (Int16)0x1119, (Int16)0x0008);
	Int32x4Cmp(PSARD4(PLoadInt32x4(&abuff[16]), 1), UTF8STRC("PSARD4"), (Int32)0xE66EF77F, (Int32)0xC44CD55D, 0x222AB33B, 0x00089119);
	Int16x4Cmp(PSARSDW4(PLoadInt32x4(&abuff[16]), 15), UTF8STRC("PSARSDW4"), (Int16)0x99BB, (Int16)0x8000, (Int16)0x7FFF, (Int16)0x0022);
	Int16x8Cmp(PSARSDW8(PLoadInt32x4(&abuff[0]), PLoadInt32x4(&abuff[16]), 15), UTF8STRC("PSARSDW8"), (Int16)0x6644, (Int16)0x7FFF, (Int16)0x8000, (Int16)0xFFDD, (Int16)0x99BB, (Int16)0x8000, (Int16)0x7FFF, (Int16)0x0022);
	UInt8x4Cmp(PSHRADDWB4(PLoadUInt16x4(&abuff[0]), PLoadUInt16x4(&abuff[16]), 7), UTF8STRC("PSHRADDWB4 7"), 0xFF, 0xFF, 0xFF, 0xFF);
	UInt8x4Cmp(PSHRADDWB4(PLoadUInt16x4(&abuff[0]), PLoadUInt16x4(&abuff[16]), 8), UTF8STRC("PSHRADDWB4 8"), 0xFF, 0xFF, 0xFF, 0xFF);
	UInt8x4Cmp(PSHRADDWB4(PLoadUInt16x4(&abuff[0]), PLoadUInt16x4(&abuff[16]), 9), UTF8STRC("PSHRADDWB4 9"), 0x7F, 0x7F, 0x7F, 0x7F);
	UInt8x4Cmp(PADDUB4(PLoadUInt8x4(&abuff[0]), PLoadUInt8x4(&abuff[0])), UTF8STRC("PADDUB4"), 0x00, 0x22, 0x44, 0x66);
	UInt8x8Cmp(PADDUB8(PLoadUInt8x8(&abuff[0]), PLoadUInt8x8(&abuff[0])), UTF8STRC("PADDUB8"), 0x00, 0x22, 0x44, 0x66, 0x88, 0xAA, 0xCC, 0xEE);
	UInt8x16Cmp(PADDUB16(PLoadUInt8x16(&abuff[0]), PLoadUInt8x16(&abuff[0])), UTF8STRC("PADDUB16"), 0x00, 0x22, 0x44, 0x66, 0x88, 0xAA, 0xCC, 0xEE, 0x10, 0x32, 0x54, 0x76, 0x98, 0xBA, 0xDC, 0xFE);
	Int16x4Cmp(PADDW4(PLoadInt16x4(&abuff[0]), PLoadInt16x4(&abuff[0])), UTF8STRC("PADDW4"), 0x2200, 0x6644, (Int16)0xAA88, (Int16)0xEECC);
	UInt16x4Cmp(PADDUW4(PLoadUInt16x4(&abuff[0]), PLoadUInt16x4(&abuff[0])), UTF8STRC("PADDUW4"), 0x2200, 0x6644, 0xAA88, 0xEECC);
	Int16x8Cmp(PADDW8(PLoadInt16x8(&abuff[0]), PLoadInt16x8(&abuff[0])), UTF8STRC("PADDW8"), 0x2200, 0x6644, (Int16)0xAA88, (Int16)0xEECC, 0x3310, 0x7754, (Int16)0xBB98, (Int16)0xFFDC);
	Int32x4Cmp(PADDD4(PLoadInt32x4(&abuff[0]), PLoadInt32x4(&abuff[0])), UTF8STRC("PADDD4"), 0x66442200, (Int32)0xEECCAA88, 0x77553310, (Int32)0xFFDDBB98);
	UInt8x4Cmp(PADDSUWB4(PLoadInt16x4(&abuff[16]), PLoadInt16x4(&abuff[16])), UTF8STRC("PADDSUWB4"), 0x00, 0x00, 0xFF, 0xFF);
	Int16x4Cmp(PSADDW4(PLoadInt16x4(&abuff[16]), PLoadInt16x4(&abuff[16])), UTF8STRC("PSADDW4"), (Int16)0xDDFE, (Int16)0x99BA, (Int16)0x8000, (Int16)0x8000);
	UInt16x4Cmp(PSADDUW4(PLoadUInt16x4(&abuff[16]), PLoadUInt16x4(&abuff[16])), UTF8STRC("PSADDUW4"), 0xFFFF, 0xFFFF, 0xFFFF, 0xFFFF);
	Int16x8Cmp(PSADDW8(PLoadInt16x8(&abuff[16]), PLoadInt16x8(&abuff[16])), UTF8STRC("PSADDW8"), (Int16)0xDDFE, (Int16)0x99BA, (Int16)0x8000, (Int16)0x8000, 0x7FFF, 0x7FFF, 0x4466, 0x0022);
	Int16x8Cmp(PHSADDW8_4(PLoadInt16x8(&abuff[16]), PLoadInt16x8(&abuff[16])), UTF8STRC("PHSADDW8_4"), 0x5576, 0x1132, (Int16)0xCCEE, (Int16)0x88AA, 0x5576, 0x1132, (Int16)0xCCEE, (Int16)0x88AA);
	Int32x4Cmp(PMADDWD(PLoadInt16x8(&abuff[0]), PLoadInt16x8(&abuff[16])), UTF8STRC("PMADDWD"), (Int32)0xF4A82B5A, (Int32)0xABE8FCA2, (Int32)0xC4BF05AA, (Int32)0xFB6E4672);
	Int16x4Cmp(PSUBW4(PLoadInt16x4(&abuff[0]), PLoadInt16x4(&abuff[16])), UTF8STRC("PSUBW4"), 0x2201, 0x6645, (Int16)0xAA89, (Int16)0xEECD);
	UInt16x4Cmp(PSUBUW4(PLoadUInt16x4(&abuff[0]), PLoadUInt16x4(&abuff[16])), UTF8STRC("PSUBUW4"), 0x2201, 0x6645, 0xAA89, 0xEECD);
	UInt16x8Cmp(PSUBUW8(PLoadUInt16x8(&abuff[0]), PLoadUInt16x8(&abuff[16])), UTF8STRC("PSUBUW8"), 0x2201, 0x6645, 0xAA89, 0xEECD, 0x3311, 0x7755, 0xBB99, 0xFFDD);
	Int32x4Cmp(PSUBD4(PLoadInt32x4(&abuff[0]), PLoadInt32x4(&abuff[16])), UTF8STRC("PSUBD4"), 0x66442201, (Int32)0xEECCAA89, 0x77553311, (Int32)0xFFDDBB99);
	Int16x4Cmp(PMULHW4(PLoadInt16x4(&abuff[0]), PLoadInt16x4(&abuff[16])), UTF8STRC("PMULHW4"), (Int16)0xFEDE, (Int16)0xF5C9, (Int16)0xE399, (Int16)0xC84F);
	Int16x8Cmp(PMULHW8(PLoadInt16x8(&abuff[0]), PLoadInt16x8(&abuff[16])), UTF8STRC("PMULHW8"), (Int16)0xFEDE, (Int16)0xF5C9, (Int16)0xE399, (Int16)0xC84F, (Int16)0xD6FC, (Int16)0xEDC2, (Int16)0xFB6E, (Int16)0xFFFF);
	UInt16x4Cmp(PMULUHW4(PLoadUInt16x4(&abuff[0]), PLoadUInt16x4(&abuff[16])), UTF8STRC("PMULUHW4"), 0x0FDE, 0x28EB, 0x38DD, 0x3FB5);
	UInt16x4Cmp(PMULULW4(PLoadUInt16x4(&abuff[0]), PLoadUInt16x4(&abuff[16])), UTF8STRC("PMULULW4"), 0xEF00, 0x3C5A, 0x70AC, 0x8BF6);
	UInt16x8Cmp(PMULUHW8(PLoadUInt16x8(&abuff[0]), PLoadUInt16x8(&abuff[16])), UTF8STRC("PMULUHW8"), 0x0FDE, 0x28EB, 0x38DD, 0x3FB5, 0x3D73, 0x3217, 0x1DA1, 0x0010);
	UInt16x8Cmp(PMULULW8(PLoadUInt16x8(&abuff[0]), PLoadUInt16x8(&abuff[16])), UTF8STRC("PMULULW8"), 0xEF00, 0x3C5A, 0x70AC, 0x8BF6, 0x8E38, 0x7772, 0x47A4, 0xFECE);
	Int16x4Cmp(PORW4(PMULM2HW4(PLoadInt16x4(&abuff[0]), PLoadInt16x4(&abuff[16])), PInt16x4SetA(1)), UTF8STRC("PMULM2HW4"), (Int16)0xFDBD, (Int16)0xEB93, (Int16)0xC733, (Int16)0x909F);
	Int16x8Cmp(PORW8(PMULM2HW8(PLoadInt16x8(&abuff[0]), PLoadInt16x8(&abuff[16])), PInt16x8SetA(1)), UTF8STRC("PMULM2HW8"), (Int16)0xFDBD, (Int16)0xEB93, (Int16)0xC733, (Int16)0x909F, (Int16)0xADF9, (Int16)0xDB85, (Int16)0xF6DD, (Int16)0xFFFF);
	Int16x8Cmp(PORW8(PLoadInt16x8(&abuff[0]), PLoadInt16x8(&abuff[16])), UTF8STRC("PORW8"), (Int16)0xFFFF, (Int16)0xFFFF, (Int16)0xFFFF, (Int16)0xFFFF, (Int16)0xFFFF, (Int16)0xFFFF, (Int16)0xFFFF, (Int16)0xFFFF);

	CmpResult(SI16ToI8(-129) == -128 && SI16ToI8(-128) == -128 && SI16ToI8(126) == 126 && SI16ToI8(128) == 127, UTF8STRC("SI16ToI8"));
	CmpResult(SI32ToI16(-32769) == -32768 && SI32ToI16(-32768) == -32768 && SI32ToI16(32766) == 32766 && SI32ToI16(32768) == 32767, UTF8STRC("SI32ToI16"));
	CmpResult(SI32ToU8(-1) == 0 && SI32ToU8(0) == 0 && SI32ToU8(254) == 254 && SI32ToU8(256) == 255, UTF8STRC("SI32ToU8"));
	CmpResult(SI16ToU8(-1) == 0 && SI16ToU8(0) == 0 && SI16ToU8(254) == 254 && SI16ToU8(256) == 255, UTF8STRC("SI16ToU8"));
	CmpResult(SU16ToU8(0) == 0 && SU16ToU8(254) == 254 && SU16ToU8(256) == 255 && SU16ToU8(65535) == 255, UTF8STRC("SU16ToU8"));
	CmpResult(SU32ToU8(0) == 0 && SU32ToU8(254) == 254 && SU32ToU8(256) == 255 && SU32ToU8(0xffffffff) == 255, UTF8STRC("SU32ToU8"));

	Int16 narrow16[16] = {-300, -128, -1, 0, 1, 127, 255, 300, 32767, -32768, 128, -129, 42, 254, 256, -2};
	Int32 narrow32[8] = {-40000, -32768, -1, 0, 127, 255, 256, 40000};
	Int16x4 n16x4 = PLoadInt16x4(narrow16);
	Int16x8 n16lo = PLoadInt16x8(narrow16);
	Int16x8 n16hi = PLoadInt16x8(&narrow16[8]);
	Int32x4 n32lo = PLoadInt32x4(narrow32);
	Int32x4 n32hi = PLoadInt32x4(&narrow32[4]);
	UInt8x4Cmp(PCONVI8x4_U(SI16ToI8x4(n16x4)), UTF8STRC("SI16ToI8x4 / PCONVI8x4_U"), 128, 128, 255, 0);
	UInt8x8Cmp(PCONVI8x8_U(SI16ToI8x8(n16lo)), UTF8STRC("SI16ToI8x8 / PCONVI8x8_U"), 128, 128, 255, 0, 1, 127, 127, 127);
	UInt8x16Cmp(PCONVI8x16_U(SI16ToI8x16(n16lo, n16hi)), UTF8STRC("SI16ToI8x16 / PCONVI8x16_U"), 128, 128, 255, 0, 1, 127, 127, 127, 127, 128, 127, 128, 42, 127, 127, 254);
	UInt8x16Cmp(SI16ToU8x16(n16lo, n16hi), UTF8STRC("SI16ToU8x16"), 0, 0, 0, 0, 1, 127, 255, 255, 255, 0, 128, 0, 42, 254, 255, 0);
	UInt8x8Cmp(SI32ToU8x8(n32lo, n32hi), UTF8STRC("SI32ToU8x8"), 0, 0, 0, 0, 127, 255, 255, 255);
	Int16x4Cmp(SI32ToI16x4(n32lo), UTF8STRC("SI32ToI16x4"), -32768, -32768, -1, 0);
	Int16x8Cmp(SI32ToI16x8(n32lo, n32hi), UTF8STRC("SI32ToI16x8"), -32768, -32768, -1, 0, 127, 255, 256, 32767);

	UInt16x8Cmp(PUNPCKUBW8(PLoadUInt8x8(&abuff[0]), PLoadUInt8x8(&abuff[16])), UTF8STRC("PUNPCKUBW8"), 0xFF00, 0xEE11, 0xDD22, 0xCC33, 0xBB44, 0xAA55, 0x9966, 0x8877);
	Int16x8Cmp(PANDW8(PLoadInt16x8(&abuff[0]), PInt16x8SetA(0x0f0f)), UTF8STRC("PANDW8"), 0x0100, 0x0302, 0x0504, 0x0706, 0x0908, 0x0b0a, 0x0d0c, 0x0f0e);
	Int16x4Cmp(PORW4(PInt16x4SetA(0x1010), PInt16x4SetA(0x0202)), UTF8STRC("PORW4"), 0x1212, 0x1212, 0x1212, 0x1212);
	UInt8x16Cmp(PXORUB16(PLoadUInt8x16(&abuff[0]), PUInt8x16SetA(0xff)), UTF8STRC("PXORUB16"), 255, 238, 221, 204, 187, 170, 153, 136, 119, 102, 85, 68, 51, 34, 17, 0);
#if !defined(ENABLE_SSE) || !(defined(CPU_X86_64) || defined(CPU_X86_32)) || defined(__SSSE3__) || defined(_MSC_VER)
	UInt8x16Cmp(BSWAP128(PLoadUInt8x16(&abuff[0])), UTF8STRC("BSWAP128"), 255, 238, 221, 204, 187, 170, 153, 136, 119, 102, 85, 68, 51, 34, 17, 0);
#endif
	UInt8x16Cmp(PSHRBytes(PLoadUInt8x16(&abuff[0]), 3), UTF8STRC("PSHRBytes"), 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff, 0, 0, 0);
	UInt8x16Cmp(PSHRDQ(PLoadUInt8x16(&abuff[0]), 4), UTF8STRC("PSHRDQ"), 0x10, 0x21, 0x32, 0x43, 0x54, 0x65, 0x76, 0x87, 0x98, 0xa9, 0xba, 0xcb, 0xdc, 0xed, 0xfe, 0x0f);
#if !defined(ENABLE_SSE) || !(defined(CPU_X86_64) || defined(CPU_X86_32)) || defined(__SSE4_1__) || defined(_MSC_VER)
	CmpResult(PEXTUB16(PLoadUInt8x16(&abuff[0]), 0) == 0 && PEXTUB16(PLoadUInt8x16(&abuff[0]), 15) == 255, UTF8STRC("PEXTUB16"));
#endif
	UInt8x16Cmp(PUInt64x2Set(0x7766554433221100ULL, 0xffeeddccbbaa9988ULL), UTF8STRC("PUInt64x2Set"), 0, 17, 34, 51, 68, 85, 102, 119, 136, 153, 170, 187, 204, 221, 238, 255);

	UnsafeArray<UInt8> out = MemAllocAArr(UInt8, 64);
	UInt32 vals32[4] = {0, 0x12345678, 0xffffffff, 0x87654321};
	UInt32 other32[4] = {0, 0xffffffff, 0, 0x87654321};
	UInt32 stored32[4];
	UInt32x4 uv = PLoadUInt32x4(vals32);
	PStoreUInt32x4(stored32, uv);
	CmpResult(stored32[0] == vals32[0] && stored32[1] == vals32[1] && stored32[2] == vals32[2] && stored32[3] == vals32[3], UTF8STRC("PLoadUInt32x4 / PStoreUInt32x4"));
	PStoreUInt32x4(stored32, PUInt32x4SetA(0x87654321));
	CmpResult(stored32[0] == 0x87654321 && stored32[1] == 0x87654321 && stored32[2] == 0x87654321 && stored32[3] == 0x87654321, UTF8STRC("PUInt32x4SetA"));
	PStoreUInt32x4(stored32, PCMPEQUD4(uv, PLoadUInt32x4(other32)));
	CmpResult(stored32[0] == 0xffffffff && stored32[1] == 0 && stored32[2] == 0 && stored32[3] == 0xffffffff, UTF8STRC("PCMPEQUD4"));
	PStoreUInt32x4(stored32, PANDUD4(uv, PLoadUInt32x4(other32)));
	CmpResult(stored32[0] == 0 && stored32[1] == 0x12345678 && stored32[2] == 0 && stored32[3] == 0x87654321, UTF8STRC("PANDUD4"));
	PStoreUInt32x4(stored32, PXORUD4(uv, PLoadUInt32x4(other32)));
	CmpResult(stored32[0] == 0 && stored32[1] == 0xedcba987 && stored32[2] == 0xffffffff && stored32[3] == 0, UTF8STRC("PXORUD4"));

	((Int16*)&out[0])[2] = 12345;
	PStoreInt16x2(&out[0], n16x4);
	CmpResult(((Int16*)&out[0])[0] == -300 && ((Int16*)&out[0])[1] == -128 && ((Int16*)&out[0])[2] == 12345, UTF8STRC("PStoreInt16x2"));
	PStoreInt16x8A(&out[0], n16lo);
	Int16x8Cmp(PLoadInt16x8(&out[0]), UTF8STRC("PStoreInt16x8A"), -300, -128, -1, 0, 1, 127, 255, 300);
	PStoreInt16x8NC(&out[0], n16hi);
#if defined(ENABLE_SSE) && (defined(CPU_X86_64) || defined(CPU_X86_32))
	_mm_sfence();
#endif
	Int16x8Cmp(PLoadInt16x8(&out[0]), UTF8STRC("PStoreInt16x8NC"), 32767, -32768, 128, -129, 42, 254, 256, -2);
	PStoreInt32x4NC(&out[0], n32lo);
#if defined(ENABLE_SSE) && (defined(CPU_X86_64) || defined(CPU_X86_32))
	_mm_sfence();
#endif
	Int32x4Cmp(PLoadInt32x4(&out[0]), UTF8STRC("PStoreInt32x4NC"), -40000, -32768, -1, 0);

#if !defined(ENABLE_NEON) || !(defined(__ARM_NEON) || defined(__ARM_NEON__) || defined(__ARM_ARCH_7) || defined(_M_ARM64) || defined(_M_ARM64EC))
	PStoreInt32x8(&out[0], PInt32x8Clear());
	CmpResult(((Int32*)&out[0])[0] == 0 && ((Int32*)&out[0])[1] == 0 && ((Int32*)&out[0])[2] == 0 && ((Int32*)&out[0])[3] == 0 && ((Int32*)&out[0])[4] == 0 && ((Int32*)&out[0])[5] == 0 && ((Int32*)&out[0])[6] == 0 && ((Int32*)&out[0])[7] == 0, UTF8STRC("PInt32x8Clear / PStoreInt32x8"));
	PStoreInt32x8NC(&out[0], PLoadInt32x8(narrow32));
#if defined(ENABLE_SSE) && (defined(CPU_X86_64) || defined(CPU_X86_32))
	_mm_sfence();
#endif
	CmpResult(((Int32*)&out[0])[0] == -40000 && ((Int32*)&out[0])[1] == -32768 && ((Int32*)&out[0])[2] == -1 && ((Int32*)&out[0])[3] == 0 && ((Int32*)&out[0])[4] == 127 && ((Int32*)&out[0])[5] == 255 && ((Int32*)&out[0])[6] == 256 && ((Int32*)&out[0])[7] == 40000, UTF8STRC("PLoadInt32x8 / PStoreInt32x8NC"));
	PResetAVX();
#endif

	Doublex2 d1 = PDoublex2Set(6.0, -8.0);
	Doublex2 d2 = PDoublex2Set(2.0, 4.0);
	Doublex2Cmp(d1, UTF8STRC("PDoublex2Set / PStoreDoublex2"), 6.0, -8.0);
	Doublex2Cmp(PDoublex2SetA(3.0), UTF8STRC("PDoublex2SetA"), 3.0, 3.0);
	Doublex2Cmp(PADDPD(d1, d2), UTF8STRC("PADDPD"), 8.0, -4.0);
	Doublex2Cmp(PSUBPD(d1, d2), UTF8STRC("PSUBPD"), 4.0, -12.0);
	Doublex2Cmp(PMULPD(d1, d2), UTF8STRC("PMULPD"), 12.0, -32.0);
	Doublex2Cmp(PDIVPD(d1, d2), UTF8STRC("PDIVPD"), 3.0, -2.0);
	Doublex2Cmp(PMINPD(d1, d2), UTF8STRC("PMINPD"), 2.0, -8.0);
	Doublex2Cmp(PMAXPD(d1, d2), UTF8STRC("PMAXPD"), 6.0, 4.0);
	Doublex2Cmp(HADDPD(d1, d2), UTF8STRC("HADDPD"), -2.0, 6.0);
	CmpResult(Doublex2GetLo(d1) == 6.0 && Doublex2GetHi(d1) == -8.0, UTF8STRC("Doublex2GetLo / Doublex2GetHi"));

#if defined(ENABLE_SSE) && (defined(CPU_X86_64) || defined(CPU_X86_32))
	UInt8x4Cmp(SI16ToU8x4(n16x4), UTF8STRC("SI16ToU8x4"), 0, 0, 0, 0);
	UInt8x8Cmp(PUNPCKBB8(PLoadUInt8x4(&abuff[0]), PLoadUInt8x4(&abuff[16])), UTF8STRC("PUNPCKBB8"), 0, 255, 17, 238, 34, 221, 51, 204);
#if defined(__SSSE3__) || defined(_MSC_VER)
	UInt8x16Cmp(PBYTESWAP(PLoadUInt8x16(&abuff[0])), UTF8STRC("PBYTESWAP"), 255, 238, 221, 204, 187, 170, 153, 136, 119, 102, 85, 68, 51, 34, 17, 0);
#endif
#if defined(__SSE4_1__) || defined(_MSC_VER)
	UInt8x16Cmp(PINSUB16(PINSUB16(PLoadUInt8x16(&abuff[0]), 0, 0xa5), 15, 0x5a), UTF8STRC("PINSUB16"), 0xa5, 17, 34, 51, 68, 85, 102, 119, 136, 153, 170, 187, 204, 221, 238, 0x5a);
#if defined(CPU_X86_64)
	CmpResult(PEXTUQ2(PUInt64x2Set(0x123456789abcdef0ULL, 0xfedcba9876543210ULL), 0) == 0x123456789abcdef0ULL && PEXTUQ2(PUInt64x2Set(0x123456789abcdef0ULL, 0xfedcba9876543210ULL), 1) == 0xfedcba9876543210ULL, UTF8STRC("PEXTUQ2"));
#endif
#endif
	PStoreUInt32x4(stored32, PUInt32x4Clear());
	CmpResult(stored32[0] == 0 && stored32[1] == 0 && stored32[2] == 0 && stored32[3] == 0, UTF8STRC("PUInt32x4Clear"));
	PStoreInt32x4A(&out[0], n32hi);
	Int32x4Cmp(PLoadInt32x4(&out[0]), UTF8STRC("PStoreInt32x4A"), 127, 255, 256, 40000);
	Double dvals[2] = {1.5, -2.5};
	Doublex2Cmp(PLoadDoublex2(dvals), UTF8STRC("PLoadDoublex2"), 1.5, -2.5);
	Singlex4 s1 = PSinglex4Set(6.0f, -8.0f, 4.0f, 12.0f);
	Singlex4 s2 = PSinglex4Set(2.0f, 4.0f, -2.0f, 3.0f);
	Singlex4Cmp(s1, UTF8STRC("PSinglex4Set"), 6, -8, 4, 12);
	Singlex4Cmp(PSinglex4SetA(3.0f), UTF8STRC("PSinglex4SetA"), 3, 3, 3, 3);
	Singlex4Cmp(PADDPS(s1, s2), UTF8STRC("PADDPS"), 8, -4, 2, 15);
	Singlex4Cmp(PSUBPS(s1, s2), UTF8STRC("PSUBPS"), 4, -12, 6, 9);
	Singlex4Cmp(PMULPS(s1, s2), UTF8STRC("PMULPS"), 12, -32, -8, 36);
	Singlex4Cmp(PDIVPS(s1, s2), UTF8STRC("PDIVPS"), 3, -2, -2, 4);
	Singlex4Cmp(PMINPS(s1, s2), UTF8STRC("PMINPS"), 2, -8, -2, 3);
	Singlex4Cmp(PMAXPS(s1, s2), UTF8STRC("PMAXPS"), 6, 4, 4, 12);
	Singlex4Cmp(MOVLHPS(s1, s2), UTF8STRC("MOVLHPS"), 6, -8, 2, 4);
	Singlex4Cmp(MOVHLPS(s1, s2), UTF8STRC("MOVHLPS"), -2, 3, 4, 12);
#elif defined(SIMD_SIMULATE)
	UInt8x16Cmp(PUNPCKUBB8(PLoadUInt8x8(&abuff[0]), PLoadUInt8x8(&abuff[16])), UTF8STRC("PUNPCKUBB8"), 0, 255, 17, 238, 34, 221, 51, 204, 68, 187, 85, 170, 102, 153, 119, 136);
	Int16x4Cmp(PUNPCKBSW4(PLoadUInt8x4(&abuff[0]), PLoadUInt8x4(&abuff[16])), UTF8STRC("PUNPCKBSW4"), (Int16)0xff00, (Int16)0xee11, (Int16)0xdd22, (Int16)0xcc33);
	UInt16x8Cmp(PMergeW4(PLoadUInt16x4(&abuff[0]), PLoadUInt16x4(&abuff[16])), UTF8STRC("PMergeW4 unsigned"), 0x1100, 0x3322, 0x5544, 0x7766, 0xeeff, 0xccdd, 0xaabb, 0x8899);
	UInt8x4Cmp(PSRADDWB4(PUInt16x4SetA(100), PUInt16x4SetA(300), 1), UTF8STRC("PSRADDWB4"), 200, 200, 200, 200);
#else
	UInt8x8Cmp(PUNPCKBB8(PLoadUInt8x4(&abuff[0]), PLoadUInt8x4(&abuff[16])), UTF8STRC("PUNPCKBB8"), 0, 255, 17, 238, 34, 221, 51, 204);
	PStoreUInt16x8A(&out[0], PLoadUInt16x8(&abuff[0]));
	UInt16x8Cmp(PLoadUInt16x8(&out[0]), UTF8STRC("PStoreUInt16x8A"), 0x1100, 0x3322, 0x5544, 0x7766, 0x9988, 0xbbaa, 0xddcc, 0xffee);
	PStoreUInt16x8NC(&out[0], PLoadUInt16x8(&abuff[0]));
	UInt16x8Cmp(PLoadUInt16x8(&out[0]), UTF8STRC("PStoreUInt16x8NC"), 0x1100, 0x3322, 0x5544, 0x7766, 0x9988, 0xbbaa, 0xddcc, 0xffee);
	CmpResult(PEXTUQ2(PUInt64x2Set(0x123456789abcdef0ULL, 0xfedcba9876543210ULL), 0) == 0x123456789abcdef0ULL && PEXTUQ2(PUInt64x2Set(0x123456789abcdef0ULL, 0xfedcba9876543210ULL), 1) == 0xfedcba9876543210ULL, UTF8STRC("PEXTUQ2"));
#endif
	MemFreeAArr(out);
	console.Delete();
	MemFreeAArr(abuff);
	return testFailed ? 1 : 0;
}