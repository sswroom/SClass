#include "Stdafx.h"
#include "Core/ByteTool_C.h"
#include "IO/FileAnalyse/FrameDetailHandler.h"
#include "Net/MACInfo.h"
#include "Net/NetBIOSUtil.h"
#include "Net/SocketUtil.h"
#include "Text/MyStringFloat.h"
#include "Text/String.h"
#include "Text/StringBuilderUTF8.h"

void IO::FileAnalyse::FrameDetailHandler::AddBool(UIntOS frameOfst, Text::CStringNZ name, UInt8 v)
{
	if (v == 0)
	{
		this->AddField(frameOfst, 1, name, CSTR("false"));
	}
	else if (v == 1)
	{
		this->AddField(frameOfst, 1, name, CSTR("true"));
	}
	else
	{
		UTF8Char sbuff[16];
		UnsafeArray<UTF8Char> sptr;
		sptr = Text::StrHexByte(Text::StrConcatC(sbuff, UTF8STRC("0x")), v);
		this->AddField(frameOfst, 1, name, CSTRZP(sbuff, sptr));
	}
}

void IO::FileAnalyse::FrameDetailHandler::AddInt64(UIntOS frameOfst, Text::CStringNZ name, Int64 v)
{
	UTF8Char sbuff[24];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrInt64(sbuff, v);
	this->AddField(frameOfst, 8, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddInt64V(UIntOS frameOfst, UIntOS size, Text::CStringNZ name, Int64 v)
{
	UTF8Char sbuff[24];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrInt64(sbuff, v);
	this->AddField(frameOfst, size, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddUInt64(UIntOS frameOfst, Text::CStringNZ name, UInt64 v)
{
	UTF8Char sbuff[24];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrUInt64(sbuff, v);
	this->AddField(frameOfst, 8, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddUInt64V(UIntOS frameOfst, UIntOS size, Text::CStringNZ name, UInt64 v)
{
	UTF8Char sbuff[24];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrUInt64(sbuff, v);
	this->AddField(frameOfst, size, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddInt(UIntOS frameOfst, UIntOS size, Text::CStringNZ name, IntOS v)
{
	UTF8Char sbuff[16];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrIntOS(sbuff, v);
	this->AddField(frameOfst, size, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddUInt(UIntOS frameOfst, UIntOS size, Text::CStringNZ name, UIntOS v)
{
	UTF8Char sbuff[16];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrUIntOS(sbuff, v);
	this->AddField(frameOfst, size, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddBit(UIntOS frameOfst, Text::CStringNZ name, UInt8 v, UIntOS bitNum)
{
	UTF8Char sbuff[16];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrUIntOS(sbuff, ((UIntOS)v >> bitNum) & 1);
	this->AddField(frameOfst, 1, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddUIntName(UIntOS frameOfst, UIntOS size, Text::CStringNZ name, UIntOS v, Text::CStringOptNZ vName)
{
	Text::StringBuilderUTF8 sb;
	sb.AppendUIntOS(v);
	Text::CStringNZ nns;
	if (vName.SetTo(nns))
	{
		sb.AppendC(UTF8STRC(" ("));
		sb.Append(nns);
		sb.AppendUTF8Char(')');
	}
	else
	{
		sb.AppendC(UTF8STRC(" (Unkonwn)"));
	}
	this->AddField(frameOfst, size, name, sb.ToCString());
}

void IO::FileAnalyse::FrameDetailHandler::AddUInt64Name(UIntOS frameOfst, UIntOS size, Text::CStringNZ name, UInt64 v, Text::CStringOptNZ vName)
{
	Text::StringBuilderUTF8 sb;
	sb.AppendU64(v);
	Text::CStringNZ nns;
	if (vName.SetTo(nns))
	{
		sb.AppendC(UTF8STRC(" ("));
		sb.Append(nns);
		sb.AppendUTF8Char(')');
	}
	else
	{
		sb.AppendC(UTF8STRC(" (Unkonwn)"));
	}
	this->AddField(frameOfst, size, name, sb.ToCString());
}

void IO::FileAnalyse::FrameDetailHandler::AddFloat(UIntOS frameOfst, UIntOS size, Text::CStringNZ name, Double v)
{
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrDouble(sbuff, v);
	this->AddField(frameOfst, size, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddHex8(UIntOS frameOfst, Text::CStringNZ name, UInt8 v)
{
	UTF8Char sbuff[16];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrHexByte(Text::StrConcatC(sbuff, UTF8STRC("0x")), v);
	this->AddField(frameOfst, 1, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddHex16(UIntOS frameOfst, Text::CStringNZ name, UInt16 v)
{
	UTF8Char sbuff[16];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrHexVal16(Text::StrConcatC(sbuff, UTF8STRC("0x")), v);
	this->AddField(frameOfst, 2, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddHex24(UIntOS frameOfst, Text::CStringNZ name, UInt32 v)
{
	UTF8Char sbuff[16];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrHexVal24(Text::StrConcatC(sbuff, UTF8STRC("0x")), v);
	this->AddField(frameOfst, 3, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddHex32(UIntOS frameOfst, Text::CStringNZ name, UInt32 v)
{
	UTF8Char sbuff[16];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrHexVal32(Text::StrConcatC(sbuff, UTF8STRC("0x")), v);
	this->AddField(frameOfst, 4, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddHex64(UIntOS frameOfst, Text::CStringNZ name, UInt64 v)
{
	UTF8Char sbuff[19];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrHexVal64(Text::StrConcatC(sbuff, UTF8STRC("0x")), v);
	this->AddField(frameOfst, 8, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddHex64V(UIntOS frameOfst, UIntOS size, Text::CStringNZ name, UInt64 v)
{
	UTF8Char sbuff[19];
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrHexVal64V(Text::StrConcatC(sbuff, UTF8STRC("0x")), v);
	this->AddField(frameOfst, size, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddHex8Name(UIntOS frameOfst, Text::CStringNZ name, UInt8 v, Text::CString vName)
{
	Text::StringBuilderUTF8 sb;
	sb.AppendC(UTF8STRC("0x"));
	sb.AppendHex8(v);
	Text::CStringZ nns;
	if (vName.SetTo(nns))
	{
		sb.AppendC(UTF8STRC(" ("));
		sb.Append(nns);
		sb.AppendUTF8Char(')');
	}
	else
	{
		sb.AppendC(UTF8STRC(" (Unkonwn)"));
	}
	this->AddField(frameOfst, 1, name, sb.ToCString());
}

void IO::FileAnalyse::FrameDetailHandler::AddHex16Name(UIntOS frameOfst, Text::CStringNZ name, UInt16 v, Text::CString vName)
{
	Text::StringBuilderUTF8 sb;
	sb.AppendC(UTF8STRC("0x"));
	sb.AppendHex16(v);
	Text::CStringZ nns;
	if (vName.SetTo(nns))
	{
		sb.AppendC(UTF8STRC(" ("));
		sb.Append(nns);
		sb.AppendUTF8Char(')');
	}
	else
	{
		sb.AppendC(UTF8STRC(" (Unkonwn)"));
	}
	this->AddField(frameOfst, 2, name, sb.ToCString());
}

void IO::FileAnalyse::FrameDetailHandler::AddHex32Name(UIntOS frameOfst, Text::CStringNZ name, UInt32 v, Text::CString vName)
{
	Text::StringBuilderUTF8 sb;
	sb.AppendC(UTF8STRC("0x"));
	sb.AppendHex32(v);
	Text::CStringZ nns;
	if (vName.SetTo(nns))
	{
		sb.AppendC(UTF8STRC(" ("));
		sb.Append(nns);
		sb.AppendUTF8Char(')');
	}
	else
	{
		sb.AppendC(UTF8STRC(" (Unkonwn)"));
	}
	this->AddField(frameOfst, 4, name, sb.ToCString());
}

void IO::FileAnalyse::FrameDetailHandler::AddHex64Name(UIntOS frameOfst, Text::CStringNZ name, UInt64 v, Text::CString vName)
{
	Text::StringBuilderUTF8 sb;
	sb.AppendC(UTF8STRC("0x"));
	sb.AppendHex64(v);
	Text::CStringZ nns;
	if (vName.SetTo(nns))
	{
		sb.AppendC(UTF8STRC(" ("));
		sb.Append(nns);
		sb.AppendUTF8Char(')');
	}
	else
	{
		sb.AppendC(UTF8STRC(" (Unkonwn)"));
	}
	this->AddField(frameOfst, 8, name, sb.ToCString());
}

void IO::FileAnalyse::FrameDetailHandler::AddStrC(UIntOS frameOfst, UIntOS size, Text::CStringNZ name, UnsafeArray<const UTF8Char> vBuff)
{
	NN<Text::String> s = Text::String::New(vBuff, size);
	this->AddField(frameOfst, size, name, s->ToCString());
	s->Release();
}

void IO::FileAnalyse::FrameDetailHandler::AddStrS(UIntOS frameOfst, UIntOS size, Text::CStringNZ name, UnsafeArray<const UTF8Char> vBuff)
{
	UnsafeArray<UTF8Char> sbuff = MemAllocArr(UTF8Char, size + 1);
	UnsafeArray<UTF8Char> sptr;
	sptr = Text::StrConcatS(sbuff, vBuff, size);
	this->AddField(frameOfst, size, name, CSTRZP(sbuff, sptr));
	MemFreeArr(sbuff);
}

void IO::FileAnalyse::FrameDetailHandler::AddStrZ(UIntOS frameOfst, Text::CStringNZ name, UnsafeArray<const UTF8Char> vBuff)
{
	UIntOS strlen = Text::StrCharCnt(vBuff);
	this->AddField(frameOfst, strlen + 1, name, Text::CStringZ(vBuff, strlen));
}

void IO::FileAnalyse::FrameDetailHandler::AddHexBuff(UIntOS frameOfst, UIntOS size, Text::CStringNZ name, UnsafeArray<const UInt8> vBuff, Bool multiLine)
{
	this->AddHexBuff(frameOfst, size, name, vBuff, ' ', multiLine);
}

void IO::FileAnalyse::FrameDetailHandler::AddHexBuff(UIntOS frameOfst, UIntOS size, Text::CStringNZ name, UnsafeArray<const UTF8Char> vBuff, UTF8Char seperator, Bool multiLine)
{
	Text::StringBuilderUTF8 sb;
	sb.AppendHexBuff(vBuff, size, seperator, multiLine?Text::LineBreakType::CRLF:Text::LineBreakType::None);
	this->AddField(frameOfst, size, name, sb.ToCString());
}

void IO::FileAnalyse::FrameDetailHandler::AddHexBuff(UIntOS frameOfst, Text::CStringNZ name, Data::ByteArrayR vBuff, Bool multiLine)
{
	this->AddHexBuff(frameOfst, name, vBuff, ' ', multiLine);
}

void IO::FileAnalyse::FrameDetailHandler::AddHexBuff(UIntOS frameOfst, Text::CStringNZ name, Data::ByteArrayR vBuff, UTF8Char seperator, Bool multiLine)
{
	Text::StringBuilderUTF8 sb;
	sb.AppendHexBuff(vBuff, seperator, multiLine?Text::LineBreakType::CRLF:Text::LineBreakType::None);
	this->AddField(frameOfst, vBuff.GetSize(), name, sb.ToCString());
}

void IO::FileAnalyse::FrameDetailHandler::AddIPv4(UIntOS frameOfst, Text::CStringNZ name, UnsafeArray<const UInt8> vBuff)
{
	UTF8Char sbuff[32];
	UnsafeArray<UTF8Char> sptr;
	sptr = Net::SocketUtil::GetIPv4Name(sbuff, ReadNUInt32(&vBuff[0]));
	this->AddField(frameOfst, 4, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddIPv6(UIntOS frameOfst, Text::CStringNZ name, UnsafeArray<const UInt8> vBuff)
{
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr;
	Net::SocketUtil::AddressInfo addr;
	Net::SocketUtil::SetAddrInfoV6(addr, vBuff, 0);
	sptr = Net::SocketUtil::GetAddrName(sbuff, addr).Or(sbuff);
	this->AddField(frameOfst, 16, name, CSTRZP(sbuff, sptr));
}

void IO::FileAnalyse::FrameDetailHandler::AddMACAddr(UIntOS frameOfst, Text::CStringNZ name, UnsafeArray<const UInt8> macBuff, Bool showVendor)
{
	Text::StringBuilderUTF8 sb;
	sb.AppendHexBuff(macBuff, 6, ':', Text::LineBreakType::None);
	if (showVendor)
	{
		NN<const Net::MACInfo::MACEntry> entry;
		sb.AppendC(UTF8STRC(" ("));
		entry = Net::MACInfo::GetMACInfoBuff(macBuff);
		if (entry->nameLen > 0)
		{
			sb.AppendC(entry->name, entry->nameLen);
		}
		else
		{
			sb.AppendC(UTF8STRC("Unknown"));
		}
		sb.AppendUTF8Char(')');
	}
	this->AddField(frameOfst, 6, name, sb.ToCString());
}

void IO::FileAnalyse::FrameDetailHandler::AddNetBIOSName(UIntOS frameOfst, UIntOS size, Text::CStringNZ name, Text::CStringNZ nbName)
{
	UTF8Char sbuff2[17];
	UnsafeArray<UTF8Char> sptr;
	Text::StringBuilderUTF8 sb;
	sb.Append(nbName);
	if (Net::NetBIOSUtil::GetName(sbuff2, nbName.v).SetTo(sptr))
	{
		sptr[-1] = 0;
		sb.AppendC(UTF8STRC(" ("));
		sb.AppendC(sbuff2, (UIntOS)(sptr - sbuff2 - 1));
		sb.RTrim();
		sb.AppendC(UTF8STRC(")"));
	}
	this->AddField(frameOfst, size, name, sb.ToCString());
}

void IO::FileAnalyse::FrameDetailHandler::AddTextHexBuff(UIntOS frameOfst, UIntOS size, UnsafeArray<const UInt8> vBuff, Bool multiLine)
{
	Text::StringBuilderUTF8 sb;
	sb.AppendHexBuff(vBuff, size, ' ', multiLine?Text::LineBreakType::CRLF:Text::LineBreakType::None);
	this->AddText(frameOfst, sb.ToCString());
}
