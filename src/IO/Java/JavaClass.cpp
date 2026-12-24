#include "Stdafx.h"
#include "MyMemory.h"
#include "Core/ByteTool_C.h"
#include "Data/ByteBuffer.h"
#include "IO/FileStream.h"
#include "IO/Java/JavaAnnotation.h"
#include "IO/Java/JavaClass.h"
#include "IO/Java/JavaUtil.h"
#include "Text/JSText.h"
#include "Text/MyStringFloat.h"
#include "Text/MyStringW.h"
#include "Text/StringBuilderUTF8.h"

#include <stdio.h>
//#define VERBOSE

Text::CStringNN IO::Java::JavaClass::CondType2String(CondType ct)
{
	switch (ct)
	{
	case CondType::EQ:
		return CSTR("==");
	case CondType::NE:
		return CSTR("!=");
	case CondType::LE:
		return CSTR("<=");
	case CondType::GE:
		return CSTR(">=");
	case CondType::LT:
		return CSTR("<");
	case CondType::GT:
		return CSTR(">");
	default:
		return CSTR("?");
	}
}

Text::CStringNN IO::Java::JavaClass::CondType2IString(CondType ct)
{
	switch (ct)
	{
	case CondType::EQ:
		return CSTR("!=");
	case CondType::NE:
		return CSTR("==");
	case CondType::LE:
		return CSTR(">");
	case CondType::GE:
		return CSTR("<");
	case CondType::LT:
		return CSTR(">=");
	case CondType::GT:
		return CSTR("<=");
	default:
		return CSTR("?");
	}
}

void IO::Java::JavaClass::AppendCond(NN<Text::StringBuilderUTF8> sb, NN<DecompileEnv> env, UIntOS index, CondType ct, Bool inv)
{
	NN<Text::String> s;
	if (!env->stackTypes->GetItem(index).SetTo(s))
		return;
	if (s->Equals(UTF8STRC("boolean")))
	{
		NN<Text::String> s = Text::String::OrEmpty(env->stacks->GetItem(index));
		if ((ct == CondType::NE && !inv && Text::String::OrEmpty(env->stacks->GetItem(index + 1))->Equals(UTF8STRC("0"))) ||
			(ct == CondType::EQ && inv && Text::String::OrEmpty(env->stacks->GetItem(index + 1))->Equals(UTF8STRC("0"))))
		{
			sb->Append(s);
			return;	
		}
		else if ((ct == CondType::EQ && !inv && Text::String::OrEmpty(env->stacks->GetItem(index + 1))->Equals(UTF8STRC("0"))) ||
				(ct == CondType::NE && inv && Text::String::OrEmpty(env->stacks->GetItem(index + 1))->Equals(UTF8STRC("0"))))
		{
			sb->AppendUTF8Char('!');
			if (s->IndexOf(UTF8STRC(" instanceof ")) != INVALID_INDEX)
			{
				sb->AppendUTF8Char('(');
				sb->Append(s);
				sb->AppendUTF8Char(')');
			}
			else
			{
				sb->Append(s);
			}
			return;	
		}
		else if ((ct == CondType::EQ && inv && Text::String::OrEmpty(env->stacks->GetItem(index + 1))->Equals(UTF8STRC("1"))) ||
				(ct == CondType::NE && !inv && Text::String::OrEmpty(env->stacks->GetItem(index + 1))->Equals(UTF8STRC("1"))))
		{
			if (s->IndexOf(UTF8STRC(" instanceof ")) != INVALID_INDEX || s->ContainChars((const UTF8Char*)"><=|&^"))
			{
				sb->AppendUTF8Char('(');
				sb->Append(s);
				sb->AppendUTF8Char(')');
			}
			else
			{
				sb->Append(s);
			}
			sb->AppendOpt(env->stacks->GetItem(index));
			sb->AppendC(UTF8STRC(" != true"));
			return;	
		}
		else if ((ct == CondType::EQ && !inv && Text::String::OrEmpty(env->stacks->GetItem(index + 1))->Equals(UTF8STRC("1"))) ||
				(ct == CondType::NE && inv && Text::String::OrEmpty(env->stacks->GetItem(index + 1))->Equals(UTF8STRC("1"))))
		{
			if (s->IndexOf(UTF8STRC(" instanceof ")) != INVALID_INDEX || s->ContainChars((const UTF8Char*)"><=|&^"))
			{
				sb->AppendUTF8Char('(');
				sb->Append(s);
				sb->AppendUTF8Char(')');
			}
			else
			{
				sb->Append(s);
			}
			sb->AppendC(UTF8STRC(" == true"));
			return;	
		}
	}
	sb->AppendOpt(env->stacks->GetItem(index));
	sb->AppendUTF8Char(' ');
	if (inv)
	{
		sb->Append(CondType2IString(ct));
	}
	else
	{
		sb->Append(CondType2String(ct));
	}
	sb->AppendUTF8Char(' ');
	sb->AppendOpt(env->stacks->GetItem(index + 1));
}

UInt32 IO::Java::JavaClass::GetParamId(UInt32 paramIndex, Optional<const MethodInfo> method)
{
	NN<const MethodInfo> nnmethod;
	if (!method.SetTo(nnmethod))
	{
		return paramIndex;
	}
	UInt32 i = 0;
	UIntOS j = nnmethod->lvList.GetCount();
	while (i < j)
	{
		NN<LocalVariableInfo> lv = nnmethod->lvList.GetItemNoCheck(i);
		if (lv->startPC == 0 && lv->index == paramIndex)
		{
			return i;
		}
		i++;
	}
	return paramIndex;
}

void IO::Java::JavaClass::AppendIndent(NN<Text::StringBuilderUTF8> sb, UIntOS lev)
{
	sb->AppendChar('\t', lev);
}

void IO::Java::JavaClass::AppendLineNum(NN<Text::StringBuilderUTF8> sb, NN<DecompileEnv> env, UnsafeArray<const UInt8> codePtr)
{
	UInt16 codePC = (UInt16)(codePtr - env->codeStart);
	if (env->method->lineNumList.GetCount() == 0)
	{
		return;
	}
	NN<LineNumberInfo> lineNum;
	UIntOS i = 0;
	UIntOS j = env->method->lineNumList.GetCount();
	UIntOS k = INVALID_INDEX;
	while (i < j)
	{
		lineNum = env->method->lineNumList.GetItemNoCheck(i);
		if (lineNum->startPC > codePC)
		{
			break;
		}
		k = i;
		i++;;
	}
	if (k != INVALID_INDEX)
	{
		lineNum = env->method->lineNumList.GetItemNoCheck(k);
		sb->AppendC(UTF8STRC(" // LineNum "));
		sb->AppendU16(lineNum->lineNumber);
	}
}

UnsafeArray<const UInt8> IO::Java::JavaClass::DetailAttribute(UnsafeArray<const UInt8> attr, UIntOS lev, NN<Text::StringBuilderUTF8> sb) const
{
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	UInt32 len = ReadMUInt32(&attr[2]);
	UInt16 nameIndex = ReadMUInt16(&attr[0]);
	AppendIndent(sb, lev);
	sb->AppendC(UTF8STRC("Attr Name Index = "));
	sb->AppendU16(nameIndex);
	sbuff[0] = 0;
	if (this->GetConstUTF8(sbuff, nameIndex).SetTo(sptr))
	{
		sb->AppendC(UTF8STRC(" ("));
		sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
		sb->AppendUTF8Char(')');
	}
	else
	{
		sptr = sbuff;
	}
	sb->AppendC(UTF8STRC("\r\n"));
	AppendIndent(sb, lev);
	sb->AppendC(UTF8STRC("Attr Length = "));
	sb->AppendU32(len);
	sb->AppendC(UTF8STRC("\r\n"));
	if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("ConstantValue")))
	{
		UInt16 i = ReadMUInt16(&attr[6]);
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr ConstantValue index = "));
		sb->AppendU16(i);
		this->DetailConstVal(i, sb, true);
		sb->AppendC(UTF8STRC("\r\n"));
	}
	else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("Code")))
	{
		UnsafeArray<const UInt8> ptr;
		UInt32 codeLen = ReadMUInt32(&attr[10]);
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr Max Stack = "));
		sb->AppendU16(ReadMUInt16(&attr[6]));
		sb->AppendC(UTF8STRC("\r\n"));
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr Max Locals = "));
		sb->AppendU16(ReadMUInt16(&attr[8]));
		sb->AppendC(UTF8STRC("\r\n"));
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr Code Length = "));
		sb->AppendU32(codeLen);
		sb->AppendC(UTF8STRC("\r\n"));
		this->DetailCode(&attr[14], codeLen, lev + 1, sb);
		ptr = &attr[14 + codeLen];
		UInt16 exceptLen = ReadMUInt16(&ptr[0]);
		UInt16 i;
		ptr += 2;
		i = 0;
		while (i < exceptLen)
		{
			UInt16 type;
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Attr Ex "));
			sb->AppendU16(i);
			sb->AppendC(UTF8STRC(" start_pc = "));
			sb->AppendU16(ReadMUInt16(&ptr[0]));
			sb->AppendC(UTF8STRC("\r\n"));
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Attr Ex "));
			sb->AppendU16(i);
			sb->AppendC(UTF8STRC(" end_pc = "));
			sb->AppendU16(ReadMUInt16(&ptr[2]));
			sb->AppendC(UTF8STRC("\r\n"));
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Attr Ex "));
			sb->AppendU16(i);
			sb->AppendC(UTF8STRC(" handler_pc = "));
			sb->AppendU16(ReadMUInt16(&ptr[4]));
			sb->AppendC(UTF8STRC("\r\n"));
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Attr Ex "));
			sb->AppendU16(i);
			sb->AppendC(UTF8STRC(" catch_type = "));
			type = ReadMUInt16(&ptr[6]);
			sb->AppendU16(type);
			if (type != 0)
			{
				this->DetailClassName(type, sb);
			}
			sb->AppendC(UTF8STRC("\r\n"));
			i++;
			ptr += 8;
		}
		UInt16 attrCount = ReadMUInt16(&ptr[0]);
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr attributes_count = "));
		sb->AppendU16(attrCount);
		sb->AppendC(UTF8STRC("\r\n"));
		ptr += 2;
		i = 0;
		while (i < attrCount)
		{
			ptr = this->DetailAttribute(ptr, lev + 1, sb);
			i++;
		}
	}
	else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("Exceptions")))
	{
		UInt16 number_of_exceptions = ReadMUInt16(&attr[6]);
		UInt16 i = 0;
		const UInt8 *ptr = &attr[8];
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr number_of_exceptions = "));
		sb->AppendU16(number_of_exceptions);
		sb->AppendC(UTF8STRC("\r\n"));
		while (i < number_of_exceptions)
		{
			UInt16 clsIndex = ReadMUInt16(&ptr[0]);
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Attr exception index = "));
			sb->AppendU16(clsIndex);
			this->DetailClassName(clsIndex, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			i++;
			ptr += 2;
		}
	}
	else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("InnerClasses")))
	{
		UInt16 number_of_classes = ReadMUInt16(&attr[6]);
		UInt16 i = 0;
		const UInt8 *ptr = &attr[8];
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr number_of_classes = "));
		sb->AppendU16(number_of_classes);
		sb->AppendC(UTF8STRC("\r\n"));
		while (i < number_of_classes)
		{
			UInt16 clsIndex;
			clsIndex = ReadMUInt16(&ptr[0]);
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Attr inner class info index = "));
			sb->AppendU16(clsIndex);
			this->DetailClassName(clsIndex, sb);
			sb->AppendC(UTF8STRC("\r\n"));

			clsIndex = ReadMUInt16(&ptr[2]);
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Attr outer class info index = "));
			sb->AppendU16(clsIndex);
			this->DetailClassName(clsIndex, sb);
			sb->AppendC(UTF8STRC("\r\n"));

			clsIndex = ReadMUInt16(&ptr[4]);
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Attr inner name index = "));
			sb->AppendU16(clsIndex);
			if (this->GetConstUTF8(sbuff, clsIndex).SetTo(sptr))
			{
				sb->AppendC(UTF8STRC(" ("));
				sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
				sb->AppendUTF8Char(')');
			}
			sb->AppendC(UTF8STRC("\r\n"));

			clsIndex = ReadMUInt16(&ptr[6]);
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Attr inner class access flags = "));
			JavaUtil::AccessFlags(sb, clsIndex);
			sb->AppendC(UTF8STRC("\r\n"));

			i++;
			ptr += 8;
		}
	}
	else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("EnclosingMethod")))
	{
		UInt16 clsIndex;
		const UInt8 *ptr = &attr[6];
		clsIndex = ReadMUInt16(&ptr[0]);
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr class index = "));
		sb->AppendU16(clsIndex);
		this->DetailClassName(clsIndex, sb);
		sb->AppendC(UTF8STRC("\r\n"));

		clsIndex = ReadMUInt16(&ptr[2]);
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr method index = "));
		sb->AppendU16(clsIndex);
		if (clsIndex != 0)
		{
			this->DetailNameAndType(clsIndex, ReadMUInt16(&ptr[0]), sb);
		}
		sb->AppendC(UTF8STRC("\r\n"));
	}
	else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("LineNumberTable")))
	{
		UInt16 line_number_table_length = ReadMUInt16(&attr[6]);
		UInt16 i = 0;
		const UInt8 *ptr = &attr[8];
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr line_number_table_length = "));
		sb->AppendU16(line_number_table_length);
		sb->AppendC(UTF8STRC("\r\n"));
		while (i < line_number_table_length)
		{
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Attr start_pc = "));
			sb->AppendU16(ReadMUInt16(&ptr[0]));
			sb->AppendC(UTF8STRC(", line_number = "));
			sb->AppendU16(ReadMUInt16(&ptr[2]));
			sb->AppendC(UTF8STRC("\r\n"));
			i++;
			ptr += 4;
		}
	}
	else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("LocalVariableTable")))
	{
		UInt16 local_variable_table_length = ReadMUInt16(&attr[6]);
		UInt16 i = 0;
		const UInt8 *ptr = &attr[8];
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr local_variable_table_length = "));
		sb->AppendU16(local_variable_table_length);
		sb->AppendC(UTF8STRC("\r\n"));
		while (i < local_variable_table_length)
		{
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Attr start_pc = "));
			sb->AppendU16(ReadMUInt16(&ptr[0]));
			sb->AppendC(UTF8STRC(", length = "));
			sb->AppendU16(ReadMUInt16(&ptr[2]));
			sb->AppendC(UTF8STRC(", name_index = "));
			sb->AppendU16(ReadMUInt16(&ptr[4]));
			sb->AppendC(UTF8STRC(", descriptor_index = "));
			sb->AppendU16(ReadMUInt16(&ptr[6]));
			sb->AppendC(UTF8STRC(", index = "));
			sb->AppendU16(ReadMUInt16(&ptr[8]));

			if (this->GetConstUTF8(sbuff, ReadMUInt16(&ptr[4])).SetTo(sptr))
			{
				sb->AppendC(UTF8STRC(" ("));
				sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
				sb->AppendC(UTF8STRC(")"));
			}
			sb->AppendC(UTF8STRC("\r\n"));
			i++;
			ptr += 10;
		}
	}
	else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("LocalVariableTypeTable")))
	{
		UInt16 local_variable_type_table_length = ReadMUInt16(&attr[6]);
		UInt16 i = 0;
		const UInt8 *ptr = &attr[8];
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr local_variable_type_table_length = "));
		sb->AppendU16(local_variable_type_table_length);
		sb->AppendC(UTF8STRC("\r\n"));
		while (i < local_variable_type_table_length)
		{
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Attr start_pc = "));
			sb->AppendU16(ReadMUInt16(&ptr[0]));
			sb->AppendC(UTF8STRC(", length = "));
			sb->AppendU16(ReadMUInt16(&ptr[2]));
			sb->AppendC(UTF8STRC(", name_index = "));
			sb->AppendU16(ReadMUInt16(&ptr[4]));
			sb->AppendC(UTF8STRC(", signature_index = "));
			sb->AppendU16(ReadMUInt16(&ptr[6]));
			sb->AppendC(UTF8STRC(", index = "));
			sb->AppendU16(ReadMUInt16(&ptr[8]));

			if (this->GetConstUTF8(sbuff, ReadMUInt16(&ptr[4])).SetTo(sptr))
			{
				sb->AppendC(UTF8STRC(" ("));
				sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
				sb->AppendC(UTF8STRC(")"));
			}
			sb->AppendC(UTF8STRC("\r\n"));
			i++;
			ptr += 10;
		}
	}
	else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("Signature")))
	{
		UInt16 snameIndex = ReadMUInt16(&attr[6]);
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr Signature Index = "));
		sb->AppendU16(snameIndex);
		this->DetailName(snameIndex, sb, true);
		sb->AppendC(UTF8STRC("\r\n"));
	}
	else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("SourceFile")))
	{
		UInt16 snameIndex = ReadMUInt16(&attr[6]);
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr SourceFile Index = "));
		sb->AppendU16(snameIndex);
		this->DetailName(snameIndex, sb, true);
		sb->AppendC(UTF8STRC("\r\n"));
	}
	else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("RuntimeVisibleAnnotations")))
	{
		UInt16 num_annotations = ReadMUInt16(&attr[6]);
		UInt16 i = 0;
		UnsafeArray<const UInt8> ptr = &attr[8];
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr RuntimeVisibleAnnotations num_annotations = "));
		sb->AppendU16(num_annotations);
		sb->AppendC(UTF8STRC("\r\n"));
//		sb->AppendHexBuff(&attr[6], len, ' ', Text::LineBreakType::CRLF);
//		sb->AppendC(UTF8STRC("\r\n"));

		while (i < num_annotations)
		{
			AppendIndent(sb, lev + 1);
			ptr = this->DetailAnnotation(ptr, &attr[6 + len], sb, nullptr, nullptr);
			sb->AppendC(UTF8STRC("\r\n"));

			i++;
		}
	}
	else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("StackMapTable")))
	{
		UInt16 number_of_entries = ReadMUInt16(&attr[6]);
		UInt16 i = 0;
		UnsafeArray<const UInt8> ptr = &attr[8];
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr StackMapTable number_of_entries = "));
		sb->AppendU16(number_of_entries);
		sb->AppendC(UTF8STRC("\r\n"));

		while (i < number_of_entries)
		{
			ptr = this->DetailStackMapFrame(ptr, &attr[6 + len], lev + 1, sb);

			i++;
		}
	}
	else
	{
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Attr "));
		sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
		sb->AppendC(UTF8STRC(" (not supported)\r\n"));
		sb->AppendHexBuff(&attr[6], len, ' ', Text::LineBreakType::CRLF);
		sb->AppendC(UTF8STRC("\r\n"));
	}

	attr += 6 + len;
	return attr;
}

void IO::Java::JavaClass::DetailConstVal(UInt16 index, NN<Text::StringBuilderUTF8> sb, Bool brankets) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> ptr;
	if (index == 0 || index >= this->constPoolCnt || !this->constPool.SetTo(constPool) || !constPool[index].SetTo(ptr))
	{
		return;
	}
	JavaUtil::ConstVal(sb, ptr, brankets, constPool);
}

void IO::Java::JavaClass::DetailName(UInt16 index, NN<Text::StringBuilderUTF8> sb, Bool brankets) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> ptr;
	if (index == 0 || index >= this->constPoolCnt || !this->constPool.SetTo(constPool) || !constPool[index].SetTo(ptr))
	{
		return;
	}
	if (ptr[0] != 1)
	{
		return;
	}
	UInt16 strLen = ReadMUInt16(&ptr[1]);
	if (brankets)
	{
		sb->AppendUTF8Char(' ');
		sb->AppendUTF8Char('(');
	}
	sb->AppendC(ptr + 3, strLen);
	if (brankets)
	{
		sb->AppendUTF8Char(')');
	}
}

void IO::Java::JavaClass::DetailClassName(UInt16 index, NN<Text::StringBuilderUTF8> sb) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> constPoolVal;
	if (index == 0 || index >= this->constPoolCnt || !this->constPool.SetTo(constPool) || !constPool[index].SetTo(constPoolVal))
	{
		return;
	}
	if (constPoolVal[0] != 7)
	{
		return;
	}
	UInt16 nameIndex = ReadMUInt16(&constPoolVal[1]);
	this->DetailClassNameStr(nameIndex, sb);
}

void IO::Java::JavaClass::DetailClassNameStr(UInt16 index, NN<Text::StringBuilderUTF8> sb) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> constPoolVal;
	if (index == 0 || index >= this->constPoolCnt || !this->constPool.SetTo(constPool) || !constPool[index].SetTo(constPoolVal))
	{
		return;
	}
	if (constPoolVal[0] != 1)
	{
		return;
	}
	UnsafeArray<UInt8> ptr = constPoolVal;
	if (ptr[0] != 1)
	{
		return;
	}
	UInt16 strLen = ReadMUInt16(&ptr[1]);
	UnsafeArray<UInt8> strStart;
	UnsafeArray<UInt8> strEnd;
	UInt8 c;
	ptr += 3;
	sb->AppendUTF8Char(' ');
	sb->AppendUTF8Char('(');
	if (ptr[0] == '[')
	{
		JavaUtil::TypeString(sb, ptr, nullptr, nullptr);
	}
	else
	{
		strEnd = ptr + strLen;
		strStart = ptr;
		while (ptr < strEnd)
		{
			c = *ptr++;
			if (c == '/')
			{
				sb->AppendC(strStart, (UIntOS)(ptr - strStart - 1));
				sb->AppendUTF8Char('.');
				strStart = ptr;
			}
		}
		sb->AppendC(strStart, (UIntOS)(strEnd - strStart));
	}
	sb->AppendUTF8Char(')');
}

void IO::Java::JavaClass::DetailFieldRef(UInt16 index, NN<Text::StringBuilderUTF8> sb) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> constPoolVal;
	if (index == 0 || index >= this->constPoolCnt || !this->constPool.SetTo(constPool) || !constPool[index].SetTo(constPoolVal))
	{
		return;
	}
	if (constPoolVal[0] != 9)
	{
		return;
	}
	UInt16 classIndex = ReadMUInt16(&constPoolVal[1]);
	UInt16 nameIndex = ReadMUInt16(&constPoolVal[3]);
	UnsafeArray<UInt8> ptr;
	if (classIndex == 0 || classIndex >= this->constPoolCnt || nameIndex == 0 || nameIndex >= this->constPoolCnt)
	{
		return;
	}
	if (!constPool[nameIndex].SetTo(ptr) || ptr[0] != 12)
	{
		return;
	}
	if (!constPool[classIndex].SetTo(ptr) || ptr[0] != 7)
	{
		return;
	}
	UInt16 i = ReadMUInt16(&ptr[1]);
	if (i == 0 || i >= this->constPoolCnt)
	{
		return;
	}
	if (!constPool[i].SetTo(ptr) || ptr[0] != 1)
	{
		return;
	}
	UInt16 strLen = ReadMUInt16(&ptr[1]);
	UnsafeArray<UInt8> strStart;
	UnsafeArray<UInt8> strEnd;
	UInt8 c;
	ptr += 3;
	strEnd = ptr + strLen;
	strStart = ptr;
	sb->AppendUTF8Char(' ');
	while (ptr < strEnd)
	{
		c = *ptr++;
		if (c == '/')
		{
			sb->AppendC(strStart, (UIntOS)(ptr - strStart - 1));
			sb->AppendUTF8Char('.');
			strStart = ptr;
		}
	}
	sb->AppendC(strStart, (UIntOS)(strEnd - strStart));
	sb->AppendUTF8Char(',');
	this->DetailNameAndType(nameIndex, this->thisClass, sb);
}

void IO::Java::JavaClass::DetailMethodRef(UInt16 index, NN<Text::StringBuilderUTF8> sb) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> constPoolVal;
	if (index == 0 || index >= this->constPoolCnt || !this->constPool.SetTo(constPool) || !constPool[index].SetTo(constPoolVal))
	{
		return;
	}
	if (constPoolVal[0] != 10 && constPoolVal[0] != 11)
	{
		return;
	}
	UInt16 classIndex = ReadMUInt16(&constPoolVal[1]);
	UInt16 nameIndex = ReadMUInt16(&constPoolVal[3]);
	if (classIndex == 0 || classIndex >= this->constPoolCnt || nameIndex == 0 || nameIndex >= this->constPoolCnt)
	{
		return;
	}
	UnsafeArray<UInt8> ptr;
	if (!constPool[nameIndex].SetTo(ptr) || ptr[0] != 12)
	{
		return;
	}
	if (!constPool[classIndex].SetTo(ptr) || ptr[0] != 7)
	{
		return;
	}
	UInt16 i = ReadMUInt16(&ptr[1]);
	if (i == 0 || i >= this->constPoolCnt)
	{
		return;
	}
	if (!constPool[i].SetTo(ptr) || ptr[0] != 1)
	{
		return;
	}
	UInt16 strLen = ReadMUInt16(&ptr[1]);
	UnsafeArray<UInt8> strStart;
	UnsafeArray<UInt8> strEnd;
	UInt8 c;
	ptr += 3;
	strEnd = ptr + strLen;
	strStart = ptr;
	sb->AppendUTF8Char(' ');
	while (ptr < strEnd)
	{
		c = *ptr++;
		if (c == '/' || c == '$')
		{
			sb->AppendC(strStart, (UIntOS)(ptr - strStart - 1));
			sb->AppendUTF8Char('.');
			strStart = ptr;
		}
	}
	sb->AppendC(strStart, (UIntOS)(strEnd - strStart));
	sb->AppendUTF8Char(',');
	this->DetailNameAndType(nameIndex, classIndex, sb);
}

Bool IO::Java::JavaClass::MethodGetReturnType(UInt16 index, NN<Text::StringBuilderUTF8> sb) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> constPoolVal;
	if (index == 0 || index >= this->constPoolCnt || !this->constPool.SetTo(constPool) || !constPool[index].SetTo(constPoolVal))
	{
		return false;
	}
	if (constPoolVal[0] != 1)
	{
		return false;
	}

	UnsafeArray<const UInt8> ptr = constPoolVal;
	UInt16 strLen = ReadMUInt16(&ptr[1]);
	UnsafeArray<const UInt8> strEnd;
	Text::StringBuilderUTF8 sbTmp;
	ptr += 3;
	strEnd = ptr + strLen;
	if (ptr[0] == '(')
	{
		ptr++;
		while (ptr < strEnd && ptr[0] != ')')
		{
			sbTmp.ClearStr();
			ptr = JavaUtil::TypeString(sbTmp, ptr, nullptr, nullptr);
		}
		ptr++;
	}
	else
	{
		return false;
	}
	JavaUtil::TypeString(sb, ptr, nullptr, nullptr);
	return true;
}

void IO::Java::JavaClass::DetailNameAndType(UInt16 index, UInt16 classIndex, NN<Text::StringBuilderUTF8> sb) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> constPoolVal;
	if (index == 0 || index >= this->constPoolCnt || !this->constPool.SetTo(constPool) || !constPool[index].SetTo(constPoolVal))
	{
		return;
	}
	if (constPoolVal[0] != 12)
	{
		return;
	}
	UInt16 nameIndex = ReadMUInt16(&constPoolVal[1]);
	UInt16 typeIndex = ReadMUInt16(&constPoolVal[3]);
	this->DetailNameType(nameIndex, typeIndex, classIndex, U8STR(" "), sb, nullptr, nullptr, nullptr, nullptr);
}

void IO::Java::JavaClass::DetailNameType(UInt16 nameIndex, UInt16 typeIndex, UInt16 classIndex, UnsafeArrayOpt<const UTF8Char> prefix, NN<Text::StringBuilderUTF8> sb, UnsafeArrayOpt<UTF8Char> typeBuff, Optional<MethodInfo> method, Optional<Data::ArrayListStringNN> importList, UnsafeArrayOpt<const UTF8Char> packageName) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> constPoolVal;
	if (nameIndex == 0 || nameIndex >= this->constPoolCnt || typeIndex == 0 || typeIndex >= this->constPoolCnt || !this->constPool.SetTo(constPool))
	{
		return;
	}
	if (!constPool[nameIndex].SetTo(constPoolVal) || constPoolVal[0] != 1)
	{
		return;
	}
	if (!constPool[typeIndex].SetTo(constPoolVal) || constPoolVal[0] != 1)
	{
		return;
	}
	UnsafeArray<const UInt8> ptr = constPoolVal;
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	Data::ArrayListObj<Optional<Text::String>> typeNames;
	Text::StringBuilderUTF8 sbParam;
	Text::StringBuilderUTF8 sbTmp;
	UInt16 strLen = ReadMUInt16(&ptr[1]);
	UnsafeArray<const UInt8> strEnd;
	UInt32 paramIndex;
	UInt32 paramId;
	UIntOS i;
	UIntOS j;
	NN<Text::String> paramName;
	NN<MethodInfo> nnmethod;
	if (method.SetTo(nnmethod))
	{
		i = 0;
		j = nnmethod->lvList.GetCount();
		while (i < j)
		{
			if (this->GetConstUTF8(sbuff, nnmethod->lvList.GetItemNoCheck(i)->nameIndex).SetTo(sptr))
			{
				typeNames.Add(Text::String::New(sbuff, (UIntOS)(sptr - sbuff)));
			}
			else
			{
				typeNames.Add(nullptr);
			}
			i++;
		}
	}

	if (method.SetTo(nnmethod) && (nnmethod->accessFlags & 8) != 0)
	{
		paramIndex = 0;
	}
	else
	{
		paramIndex = 1;
	}
	ptr += 3;
	strEnd = ptr + strLen;
	UnsafeArray<UTF8Char> nntypeBuff;
	if (typeBuff.SetTo(nntypeBuff))
	{
		Text::StrConcatC(nntypeBuff, ptr, strLen);
	}
	if (ptr[0] == '(')
	{
		ptr++;
		sbParam.AppendUTF8Char('(');
		while (ptr < strEnd && ptr[0] != ')')
		{
			if (sbParam.GetLength() > 1)
			{
				sbParam.AppendUTF8Char(',');
				sbParam.AppendUTF8Char(' ');
			}
			sbTmp.ClearStr();
			ptr = JavaUtil::TypeString(sbTmp, ptr, nullptr, nullptr);
			this->AppendCodeClassName(sbParam, sbTmp.ToString(), importList, packageName);
			sbParam.AppendUTF8Char(' ');
			paramId = GetParamId(paramIndex, method);
			if (typeNames.GetItem(paramId).SetTo(paramName))
			{
				sbParam.Append(paramName);
			}
			else
			{
				sbParam.AppendUTF8Char('v');
				sbParam.AppendU32(paramId);
			}
			paramIndex++;
		}
		sbParam.AppendUTF8Char(')');
		ptr++;
	}
	i = typeNames.GetCount();
	while (i-- > 0)
	{
		Optional<Text::String> s = typeNames.GetItem(i);
		OPTSTR_DEL(s);
	}
	if (ptr >= strEnd)
	{
		return;
	}
	UnsafeArray<const UTF8Char> nnprefix;
	if (prefix.SetTo(nnprefix))
	{
		sb->AppendSlow(nnprefix);
	}
	UnsafeArray<const UInt8> ptr2;
	if (UnsafeArrayOpt<const UInt8>(constPool[nameIndex]).SetTo(ptr2))
	{
		strLen = ReadMUInt16(&ptr2[1]);
		if (strLen == 6 && Text::StrStartsWith(&ptr2[3], (const UTF8Char*)"<init>"))
		{
			if (UnsafeArrayOpt<const UInt8>(constPool[classIndex]).SetTo(ptr) && UnsafeArrayOpt<const UInt8>(constPool[ReadMUInt16(&ptr[1])]).SetTo(ptr))
			{
				strLen = ReadMUInt16(&ptr[1]);
				ptr += 3;
				UnsafeArray<const UInt8> endPtr = ptr + strLen;
				UnsafeArray<const UInt8> startPtr = ptr;
				while (ptr < endPtr)
				{
					if (*ptr++ == '/')
					{
						startPtr = ptr;
					}
				}
				sb->AppendC(startPtr, (UIntOS)(endPtr - startPtr));
			}
		}
		else
		{
			JavaUtil::TypeString(sb, ptr, importList, packageName);
			sb->AppendUTF8Char(' ');
			sb->AppendC(&ptr2[3], strLen);
		}
	}
	sb->AppendC(sbParam.ToString(), sbParam.GetLength());
}

void IO::Java::JavaClass::DetailType(UInt16 typeIndex, NN<Text::StringBuilderUTF8> sb, Optional<Data::ArrayListStringNN> importList, UnsafeArrayOpt<const UTF8Char> packageName) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> constPoolVal;
	if (typeIndex == 0 || typeIndex >= this->constPoolCnt || !this->constPool.SetTo(constPool) || !constPool[typeIndex].SetTo(constPoolVal))
	{
		return;
	}
	if (constPoolVal[0] != 1)
	{
		return;
	}	
	UnsafeArray<const UInt8> ptr = constPoolVal;
	ptr += 3;
	JavaUtil::TypeString(sb, ptr, importList, packageName);
}

void IO::Java::JavaClass::DetailCode(UnsafeArray<const UInt8> codePtr, UIntOS codeLen, UIntOS lev, NN<Text::StringBuilderUTF8> sb) const
{
	UInt16 val;
	UIntOS codeOfst = 0;
	while (codeLen > 0)
	{
		switch (codePtr[codeOfst + 0])
		{
		case 0x00:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("nop\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x01:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("aconst_null\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x02:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iconst_m1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x03:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iconst_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x04:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iconst_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x05:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iconst_2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x06:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iconst_3\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x07:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iconst_4\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x08:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iconst_5\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x09:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lconst_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x0A:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lconst_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x0B:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fconst_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x0C:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fconst_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x0D:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fconst_2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x0E:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dconst_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x0F:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dconst_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x10:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			sb->AppendC(UTF8STRC("bipush "));
			val = codePtr[codeOfst + 1];
			sb->AppendU16(val);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0x11:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("sipush "));
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendU16(val);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0x12:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			sb->AppendC(UTF8STRC("ldc "));
			val = codePtr[codeOfst + 1];
			sb->AppendU16(val);
			this->DetailConstVal(val, sb, true);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0x13:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("ldc_w "));
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendU16(val);
			this->DetailConstVal(val, sb, true);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0x14:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("ldc2_w "));
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendU16(val);
			this->DetailConstVal(val, sb, true);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0x15:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			sb->AppendC(UTF8STRC("iload "));
			sb->AppendU16(codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0x16:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			sb->AppendC(UTF8STRC("lload "));
			sb->AppendU16(codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0x17:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			sb->AppendC(UTF8STRC("fload "));
			sb->AppendU16(codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0x18:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			sb->AppendC(UTF8STRC("dload "));
			sb->AppendU16(codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0x19:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			sb->AppendC(UTF8STRC("aload "));
			sb->AppendU16(codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0x1A:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iload_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x1B:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iload_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x1C:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iload_2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x1D:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iload_3\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x1E:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lload_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x1F:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lload_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x20:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lload_2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x21:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lload_3\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x22:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fload_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x23:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fload_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x24:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fload_2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x25:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fload_3\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x26:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dload_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x27:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dload_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x28:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dload_2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x29:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dload_3\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x2A:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("aload_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x2B:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("aload_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x2C:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("aload_2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x2D:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("aload_3\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x2E:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iaload\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x2F:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("laload\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x30:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("faload\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x31:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("daload\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x32:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("aaload\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x33:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("baload\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x34:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("caload\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x35:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("saload\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x36:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			sb->AppendC(UTF8STRC("istore "));
			sb->AppendU16(codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0x37:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			sb->AppendC(UTF8STRC("lstore "));
			sb->AppendU16(codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0x38:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			sb->AppendC(UTF8STRC("fstore "));
			sb->AppendU16(codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0x39:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			sb->AppendC(UTF8STRC("dstore "));
			sb->AppendU16(codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0x3A:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			sb->AppendC(UTF8STRC("astore "));
			sb->AppendU16(codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0x3B:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("istore_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x3C:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("istore_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x3D:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("istore_2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x3E:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("istore_3\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x3F:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lstore_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x40:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lstore_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x41:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lstore_2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x42:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lstore_3\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x43:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fstore_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x44:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fstore_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x45:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fstore_2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x46:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fstore_3\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x47:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dstore_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x48:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dstore_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x49:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dstore_2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x4A:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dstore_3\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x4B:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("astore_0\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x4C:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("astore_1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x4D:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("astore_2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x4E:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("astore_3\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x4F:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iastore\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x50:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lastore\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x51:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fastore\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x52:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dastore\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x53:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("aastore\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x54:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("bastore\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x55:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("castore\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x56:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("sastore\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x57:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("pop\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x58:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("pop2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x59:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dup\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x5A:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dup_x1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x5B:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dup_x2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x5C:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dup2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x5D:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dup2_x1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x5E:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dup2_x2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x5F:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("swap\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x60:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iadd\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x61:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("ladd\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x62:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fadd\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x63:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dadd\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x64:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("isub\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x65:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lsub\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x66:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fsub\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x67:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dsub\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x68:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("imul\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x69:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lmul\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x6A:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fmul\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x6B:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dmul\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x6C:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("idiv\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x6D:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("ldiv\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x6E:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fdiv\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x6F:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("ddiv\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x70:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("irem\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x71:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lrem\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x72:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("frem\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x73:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("drem\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x74:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("ineg\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x75:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lneg\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x76:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fneg\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x77:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dneg\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x78:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("ishl\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x79:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lshl\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x7A:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("ishr\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x7B:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lshr\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x7C:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iushr\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x7D:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lushr\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x7E:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("iand\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x7F:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("land\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x80:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("ior\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x81:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lor\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x82:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("ixor\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x83:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lxor\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x84:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("iinc "));
			sb->AppendU16(codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC(", "));
			sb->AppendI16((Int8)codePtr[codeOfst + 2]);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0x85:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("i2l\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x86:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("i2f\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x87:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("i2d\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x88:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("l2i\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x89:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("l2f\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x8A:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("l2d\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x8B:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("f2i\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x8C:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("f2l\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x8D:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("f2d\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x8E:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("d2i\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x8F:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("d2l\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x90:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("d2f\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x91:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("i2b\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x92:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("i2c\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x93:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("i2s\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x94:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lcmp\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x95:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fcmpl\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x96:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("fcmpg\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x97:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dcmpl\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x98:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dcmpg\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0x99:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("ifeq "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0x9A:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("ifne "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0x9B:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("iflt "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0x9C:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("ifge "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0x9D:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("ifgt "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0x9E:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("ifle "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0x9F:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("if_icmpeq "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xA0:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("if_icmpne "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xA1:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("if_icmplt "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xA2:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("if_icmpge "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xA3:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("if_icmpgt "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xA4:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("if_icmple "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xA5:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("if_acmpeq "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xA6:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("if_acmpne "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xA7:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("goto "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xA8:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("jsr "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xA9:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			sb->AppendC(UTF8STRC("ret "));
			sb->AppendU16(codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0xAA:
			{
				AppendIndent(sb, lev);
				sb->AppendUIntOS(codeOfst);
				sb->AppendUTF8Char('\t');
				UIntOS currOfst = codeOfst + 1;
				while (currOfst & 3)
				{
					currOfst += 1;
				}
				Int32 defaultPC = ReadMInt32(&codePtr[currOfst]);
				UInt32 npairs = ReadMUInt32(&codePtr[currOfst + 4]);
				sb->AppendHexBuff(&codePtr[codeOfst], (currOfst + 8 - codeOfst), ' ', Text::LineBreakType::None);
				sb->AppendUTF8Char(' ');
				sb->AppendC(UTF8STRC("tableswitch default = "));
				sb->AppendI32(defaultPC);
				sb->AppendC(UTF8STRC(", npairs = "));
				sb->AppendU32(npairs);
				sb->AppendC(UTF8STRC("\r\n"));
				codeLen -= (currOfst + 8 - codeOfst);
				codeOfst = currOfst + 8;
				UInt32 currIndex = 0;
				while (currIndex < npairs && codeLen >= 8)
				{
					AppendIndent(sb, lev);
					sb->AppendUIntOS(codeOfst);
					sb->AppendUTF8Char('\t');
					sb->AppendHexBuff(&codePtr[codeOfst], 8, ' ', Text::LineBreakType::None);
					sb->AppendUTF8Char(' ');
					sb->AppendI32(ReadMInt32(&codePtr[codeOfst]));
					sb->AppendC(UTF8STRC(": "));
					sb->AppendI32(ReadMInt32(&codePtr[codeOfst + 4]));
					sb->AppendC(UTF8STRC("\r\n"));
					currIndex++;
					codeOfst += 8;
					codeLen -= 8;
				}
				sb->AppendC(UTF8STRC("\r\n"));
			}
			break;
		case 0xAB:
			{
				AppendIndent(sb, lev);
				sb->AppendUIntOS(codeOfst);
				sb->AppendUTF8Char('\t');
				UIntOS currOfst = codeOfst + 1;
				while (currOfst & 3)
				{
					currOfst += 1;
				}
				Int32 defaultPC = ReadMInt32(&codePtr[currOfst]);
				UInt32 npairs = ReadMUInt32(&codePtr[currOfst + 4]);
				sb->AppendHexBuff(&codePtr[codeOfst], (currOfst + 8 - codeOfst), ' ', Text::LineBreakType::None);
				sb->AppendUTF8Char(' ');
				sb->AppendC(UTF8STRC("lookupswitch default = "));
				sb->AppendI32(defaultPC);
				sb->AppendC(UTF8STRC(", npairs = "));
				sb->AppendU32(npairs);
				sb->AppendC(UTF8STRC("\r\n"));
				codeLen -= (currOfst + 8 - codeOfst);
				codeOfst = currOfst + 8;
				UInt32 currIndex = 0;
				while (currIndex < npairs && codeLen >= 8)
				{
					AppendIndent(sb, lev);
					sb->AppendUIntOS(codeOfst);
					sb->AppendUTF8Char('\t');
					sb->AppendHexBuff(&codePtr[codeOfst], 8, ' ', Text::LineBreakType::None);
					sb->AppendUTF8Char(' ');
					sb->AppendI32(ReadMInt32(&codePtr[codeOfst]));
					sb->AppendC(UTF8STRC(": "));
					sb->AppendI32(ReadMInt32(&codePtr[codeOfst + 4]));
					sb->AppendC(UTF8STRC("\r\n"));
					currIndex++;
					codeOfst += 8;
					codeLen -= 8;
				}
				sb->AppendC(UTF8STRC("\r\n"));
			}
			break;
		case 0xAC:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("ireturn\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0xAD:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("lreturn\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0xAE:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("freturn\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0xAF:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("dreturn\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0xB0:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("areturn\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0xB1:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("return\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0xB2:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("getstatic "));
			sb->AppendU16(val);
			this->DetailFieldRef(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xB3:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("putstatic "));
			sb->AppendU16(val);
			this->DetailFieldRef(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xB4:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("getfield "));
			sb->AppendU16(val);
			this->DetailFieldRef(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xB5:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("putfield "));
			sb->AppendU16(val);
			this->DetailFieldRef(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xB6:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("invokevirtual "));
			sb->AppendU16(val);
			this->DetailMethodRef(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xB7:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("invokespecial "));
			sb->AppendU16(val);
			this->DetailMethodRef(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xB8:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("invokestatic "));
			sb->AppendU16(val);
			this->DetailMethodRef(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xB9:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 5, ' ', Text::LineBreakType::None);
			sb->AppendUTF8Char(' ');
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("invokeinterface "));
			sb->AppendU16(val);
			sb->AppendUTF8Char(',');
			sb->AppendUTF8Char(' ');
			sb->AppendU16(codePtr[codeOfst + 3]);
			this->DetailMethodRef(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 5;
			codeLen -= 5;
			break;
		case 0xBA:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 5, ' ', Text::LineBreakType::None);
			sb->AppendUTF8Char(' ');
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("invokedynamic "));
			sb->AppendU16(val);
			this->DetailMethodRef(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 5;
			codeLen -= 5;
			break;
		case 0xBB:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("new "));
			sb->AppendU16(val);
			this->DetailClassName(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xBC:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 2, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 10);
			val = codePtr[codeOfst + 1];
			sb->AppendC(UTF8STRC("newarray "));
			sb->AppendU16(val);
			switch (val)
			{
			case 4: //T_BOOLEAN
				sb->AppendC(UTF8STRC(" (T_BOOLEAN)"));
				break;
			case 5: //T_CHAR
				sb->AppendC(UTF8STRC(" (T_CHAR)"));
				break;
			case 6: //T_FLOAT
				sb->AppendC(UTF8STRC(" (T_FLOAT)"));
				break;
			case 7: //T_DOUBLE
				sb->AppendC(UTF8STRC(" (T_DOUBLE)"));
				break;
			case 8: //T_BYTE
				sb->AppendC(UTF8STRC(" (T_BYTE)"));
				break;
			case 9: //T_SHORT
				sb->AppendC(UTF8STRC(" (T_SHORT)"));
				break;
			case 10: //T_INT
				sb->AppendC(UTF8STRC(" (T_INT)"));
				break;
			case 11: //T_LONG
				sb->AppendC(UTF8STRC(" (T_LONG)"));
				break;
			}
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 2;
			codeLen -= 2;
			break;
		case 0xBD:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("anewarray "));
			sb->AppendU16(val);
			this->DetailClassName(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xBE:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("arraylength\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0xBF:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("athrow\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0xC0:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("checkcast "));
			sb->AppendU16(val);
			this->DetailClassName(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xC1:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("instanceof "));
			sb->AppendU16(val);
			this->DetailClassName(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xC2:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("monitorenter\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0xC3:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("monitorexit\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0xC4:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			//////////////////////////////////////////
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("wide\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0xC5:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 4, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 4);
			val = ReadMUInt16(&codePtr[codeOfst + 1]);
			sb->AppendC(UTF8STRC("multianewarray "));
			sb->AppendU16(val);
			sb->AppendUTF8Char(',');
			sb->AppendUTF8Char(' ');
			sb->AppendU16(codePtr[codeOfst + 3]);
			this->DetailClassName(val, sb);
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 4;
			codeLen -= 4;
			break;
		case 0xC6:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("ifnull "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xC7:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 3, ' ', Text::LineBreakType::None);
			sb->AppendChar(' ', 7);
			sb->AppendC(UTF8STRC("ifnonnull "));
			sb->AppendI16(ReadMInt16(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 3;
			codeLen -= 3;
			break;
		case 0xC8:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 5, ' ', Text::LineBreakType::None);
			sb->AppendUTF8Char(' ');
			sb->AppendC(UTF8STRC("goto_w "));
			sb->AppendI32(ReadMInt32(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 5;
			codeLen -= 5;
			break;
		case 0xC9:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHexBuff(&codePtr[codeOfst], 5, ' ', Text::LineBreakType::None);
			sb->AppendUTF8Char(' ');
			sb->AppendC(UTF8STRC("jsr_w "));
			sb->AppendI32(ReadMInt32(&codePtr[codeOfst + 1]));
			sb->AppendC(UTF8STRC("\r\n"));
			codeOfst += 5;
			codeLen -= 5;
			break;
		case 0xCA:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("breakpoint\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0xFE:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("impdep1\r\n"));
			codeOfst++;
			codeLen--;
			break;
		case 0xFF:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("impdep2\r\n"));
			codeOfst++;
			codeLen--;
			break;
		default:
			AppendIndent(sb, lev);
			sb->AppendUIntOS(codeOfst);
			sb->AppendUTF8Char('\t');
			sb->AppendHex8(codePtr[codeOfst + 0]);
			sb->AppendChar(' ', 13);
			sb->AppendC(UTF8STRC("Unknown opcode\r\n"));
			codeOfst++;
			codeLen--;
			break;
		}
	}
}

UnsafeArray<const UInt8> IO::Java::JavaClass::DetailAnnotation(UnsafeArray<const UInt8> annoPtr, UnsafeArray<const UInt8> annoEnd, NN<Text::StringBuilderUTF8> sb, Optional<Data::ArrayListStringNN> importList, UnsafeArrayOpt<const UTF8Char> packageName) const
{
	sb->AppendUTF8Char('@');
	if (annoEnd - annoPtr < 4)
	{
		return annoPtr;
	}
	UInt16 type_index = ReadMUInt16(&annoPtr[0]);
	UInt16 num_element_value_pairs = ReadMUInt16(&annoPtr[2]);
	UIntOS i;
	annoPtr += 4;
	this->DetailType(type_index, sb, importList, packageName);
	if (num_element_value_pairs > 0)
	{
		sb->AppendUTF8Char('(');
		i = 0;
		while (i < num_element_value_pairs)
		{
			if (annoEnd - annoPtr < 4)
			{
				break;
			}
			if (i > 0)
			{
				sb->AppendUTF8Char(',');
			}
			UInt16 element_name_index = ReadMUInt16(&annoPtr[0]);
			this->DetailName(element_name_index, sb, false);
			sb->AppendUTF8Char('=');
			annoPtr = this->DetailElementValue(&annoPtr[2], annoEnd, sb, importList, packageName);
			i++;
		}
		sb->AppendUTF8Char(')');
	}
	return annoPtr;
}

/*
element_value {
    u1 tag; = '['
    union {
        u2 const_value_index;

        {   u2 type_name_index;
            u2 const_name_index;
        } enum_const_value;

        u2 class_info_index;

        annotation annotation_value;

        {   u2            num_values;
            element_value values[num_values];
        } array_value;
    } value;
}
*/
UnsafeArray<const UInt8> IO::Java::JavaClass::DetailElementValue(UnsafeArray<const UInt8> annoPtr, UnsafeArray<const UInt8> annoEnd, NN<Text::StringBuilderUTF8> sb, Optional<Data::ArrayListStringNN> importList, UnsafeArrayOpt<const UTF8Char> packageName) const
{
	UTF8Char sbuff[128];
	UnsafeArray<UTF8Char> sptr;
	if (annoEnd - annoPtr < 3)
	{
		return annoPtr;
	}

	if (annoPtr[0] == '[')
	{
		UInt16 num_values = ReadMUInt16(&annoPtr[1]);
		UIntOS i;
		sb->AppendUTF8Char('{');
		annoPtr += 3;
		i = 0;
		while (i < num_values)
		{
			if (i > 0)
			{
				sb->AppendUTF8Char(',');
			}
			annoPtr = this->DetailElementValue(annoPtr, annoEnd, sb, importList, packageName);
			i++;
		}
		sb->AppendUTF8Char('}');
		return annoPtr;
	}
	else if (annoPtr[0] == 's' || annoPtr[0] == 'B' || annoPtr[0] == 'C' || annoPtr[0] == 'D' || annoPtr[0] == 'F' || annoPtr[0] == 'I' || annoPtr[0] == 'J' || annoPtr[0] == 'S' || annoPtr[0] == 'Z' || annoPtr[0] == 'c')
	{
		this->DetailConstVal(ReadMUInt16(&annoPtr[1]), sb, false);
		annoPtr += 3;
		return annoPtr;
	}
	else if (annoPtr[0] == 'e')
	{
		UInt16 type_name_index = ReadMUInt16(&annoPtr[1]);
		UInt16 const_name_index = ReadMUInt16(&annoPtr[3]);
		this->DetailType(type_name_index, sb, importList, packageName);
		sb->AppendUTF8Char('.');
		sptr = this->GetConstUTF8(sbuff, const_name_index).Or(sbuff);
		sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
		annoPtr += 5;
		return annoPtr;
	}
	else if (annoPtr[0] == '@') //Annotation
	{
		sb->AppendUTF8Char('@');
		UInt16 type_index = ReadMUInt16(&annoPtr[1]);
		this->DetailType(type_index, sb, importList, packageName);
		UInt16 num_element_value_pairs = ReadMUInt16(&annoPtr[3]);
		annoPtr += 5;
		if (num_element_value_pairs > 0)
		{
			sb->AppendUTF8Char('(');
			UIntOS i = 0;
			while (i < num_element_value_pairs)
			{
				if (annoEnd - annoPtr < 4)
				{
					break;
				}
				if (i > 0)
				{
					sb->AppendUTF8Char(',');
				}
				UInt16 element_name_index = ReadMUInt16(&annoPtr[0]);
				this->DetailName(element_name_index, sb, false);
				sb->AppendUTF8Char('=');
				annoPtr = this->DetailElementValue(&annoPtr[2], annoEnd, sb, importList, packageName);
				i++;
			}
			sb->AppendUTF8Char(')');
		}
		return annoPtr;
	}
	else
	{
		printf("JavaClass.DetailElementValue: Unknown element_value tag: %c\r\n", annoPtr[0]);
		sb->AppendUTF8Char('?');
		return annoPtr + 1;
	}
}

UnsafeArray<const UInt8> IO::Java::JavaClass::DetailStackMapFrame(UnsafeArray<const UInt8> currPtr, UnsafeArray<const UInt8> ptrEnd, UIntOS lev, NN<Text::StringBuilderUTF8> sb) const
{
	if (currPtr >= ptrEnd)
	{
		return currPtr;
	}
	if (currPtr[0] >= 0 && currPtr[0] < 64)
	{
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Frame Type = SAME ("));
		sb->AppendU16(currPtr[0]);
		sb->AppendC(UTF8STRC(")\r\n"));
		return currPtr + 1;
	}
	else if (currPtr[0] >= 64 && currPtr[0] < 128)
	{
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Frame Type = SAME_LOCALS_1_STACK_ITEM ("));
		sb->AppendU16(currPtr[0]);
		sb->AppendC(UTF8STRC(")\r\n"));
		return this->DetailVerificationTypeInfo(currPtr + 1, ptrEnd, lev + 1, sb);
	}
	else if (currPtr[0] == 247)
	{
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Frame Type = SAME_LOCALS_1_STACK_ITEM_EXTENDED\r\n"));
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Frame offset_delta = "));
		sb->AppendU16(ReadMUInt16(&currPtr[1]));
		sb->AppendC(UTF8STRC("\r\n"));
		return this->DetailVerificationTypeInfo(currPtr + 3, ptrEnd, lev + 1, sb);
	}
	else if (currPtr[0] >= 248 && currPtr[0] <= 250)
	{
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Frame Type = CHOP ("));
		sb->AppendU16(currPtr[0]);
		sb->AppendC(UTF8STRC(")\r\n"));
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Frame offset_delta = "));
		sb->AppendU16(ReadMUInt16(&currPtr[1]));
		sb->AppendC(UTF8STRC("\r\n"));
		return currPtr + 3;
	}
	else if (currPtr[0] == 251)
	{
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Frame Type = SAME_FRAME_EXTENDED\r\n"));
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Frame offset_delta = "));
		sb->AppendU16(ReadMUInt16(&currPtr[1]));
		sb->AppendC(UTF8STRC("\r\n"));
		return currPtr + 3;
	}
	else if (currPtr[0] >= 252 && currPtr[0] <= 254)
	{
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Frame Type = APPEND ("));
		sb->AppendU16(currPtr[0]);
		sb->AppendC(UTF8STRC(")\r\n"));
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Frame offset_delta = "));
		sb->AppendU16(ReadMUInt16(&currPtr[1]));
		sb->AppendC(UTF8STRC("\r\n"));
		UIntOS i = (UIntOS)currPtr[0];
		i -= 251;
		currPtr += 3;
		while (i-- > 0)
		{
			currPtr = this->DetailVerificationTypeInfo(currPtr, ptrEnd, lev + 1, sb);
		}
		return currPtr;
	}
	else if (currPtr[0] == 255)
	{
		UIntOS i;
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Frame Type = FULL_FRAME\r\n"));
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Frame offset_delta = "));
		sb->AppendU16(ReadMUInt16(&currPtr[1]));
		sb->AppendC(UTF8STRC("\r\n"));
		currPtr += 3;
		if (currPtr + 2 <= ptrEnd)
		{
			i = ReadMUInt16(currPtr);
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Frame number_of_locals = "));
			sb->AppendUIntOS(i);
			sb->AppendC(UTF8STRC("\r\n"));
			while (i-- > 0)
			{
				currPtr = this->DetailVerificationTypeInfo(currPtr, ptrEnd, lev + 1, sb);
			}
		}
		if (currPtr + 2 <= ptrEnd)
		{
			i = ReadMUInt16(currPtr);
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Frame number_of_stack_items = "));
			sb->AppendUIntOS(i);
			sb->AppendC(UTF8STRC("\r\n"));
			while (i-- > 0)
			{
				currPtr = this->DetailVerificationTypeInfo(currPtr, ptrEnd, lev + 1, sb);
			}
		}
		return currPtr;
	}
	else
	{
		sb->AppendC(UTF8STRC("Frame Type = UNKNOWN ("));
		sb->AppendU16(currPtr[0]);
		sb->AppendUTF8Char(')');
		return currPtr + 1;
	}
}

UnsafeArray<const UInt8> IO::Java::JavaClass::DetailVerificationTypeInfo(UnsafeArray<const UInt8> currPtr, UnsafeArray<const UInt8> ptrEnd, UIntOS lev, NN<Text::StringBuilderUTF8> sb) const
{
	if (currPtr >= ptrEnd)
	{
		return currPtr;
	}
	UInt16 sindex;
	AppendIndent(sb, lev);
	sb->AppendC(UTF8STRC("VerificationType = "));
	switch (currPtr[0])
	{
	case 0:
		sb->AppendC(UTF8STRC("Top\r\n"));
		return currPtr + 1;
	case 1:
		sb->AppendC(UTF8STRC("Integer\r\n"));
		return currPtr + 1;
	case 2:
		sb->AppendC(UTF8STRC("Float\r\n"));
		return currPtr + 1;
	case 3:
		sb->AppendC(UTF8STRC("Double\r\n"));
		return currPtr + 1;
	case 4:
		sb->AppendC(UTF8STRC("Long\r\n"));
		return currPtr + 1;
	case 5:
		sb->AppendC(UTF8STRC("Null\r\n"));
		return currPtr + 1;
	case 6:
		sb->AppendC(UTF8STRC("UninitializedThis\r\n"));
		return currPtr + 1;
	case 7:
		{
			sb->AppendC(UTF8STRC("Object\r\n"));
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("Verification cinfo_index = "));
			sindex = ReadMUInt16(&currPtr[1]);
			sb->AppendU16(sindex);
	/*		UInt16 strLen;
			UInt8 *ptr;
			ptr = this->constPool[sindex];
			if (ptr[0] == 1)
			{
				strLen = ReadMUInt16(&ptr[1]);
				Text::StringBuilderUTF8 sbTmp;
				sbTmp.AppendC(ptr + 3, strLen);
				sbTmp.Replace('/', '.');
				sb->AppendC(UTF8STRC(" ("));
				sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
				sb->AppendC(UTF8STRC(")"));
			}*/
			sb->AppendC(UTF8STRC("\r\n"));
			return currPtr + 3;
		}
	case 8:
		sb->AppendC(UTF8STRC("Uninitialized\r\n"));
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("Verification offset = "));
		sindex = ReadMUInt16(&currPtr[1]);
		sb->AppendU16(sindex);
		sb->AppendC(UTF8STRC("\r\n"));
		return currPtr + 3;
	default:
		sb->AppendC(UTF8STRC("Unknown ("));
		sb->AppendU16(currPtr[0]);
		sb->AppendC(UTF8STRC("\r\n"));
		return currPtr + 1;
	}
}

Bool IO::Java::JavaClass::ClassNameString(UInt16 index, NN<Text::StringBuilderUTF8> sb) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> constPoolVal;
	if (index == 0 || index >= this->constPoolCnt || !this->constPool.SetTo(constPool) || !constPool[index].SetTo(constPoolVal))
	{
		return false;
	}
	if (constPoolVal[0] != 7)
	{
		return false;
	}
	UInt16 nameIndex = ReadMUInt16(&constPoolVal[1]);
	UnsafeArray<UInt8> ptr;
	if (!constPool[nameIndex].SetTo(ptr) || ptr[0] != 1)
	{
		return false;
	}
	UInt16 strLen = ReadMUInt16(&ptr[1]);
	UnsafeArray<UInt8> strStart;
	UnsafeArray<UInt8> strEnd;
	UInt8 c;
	ptr += 3;
	if (ptr[0] == '[')
	{
		JavaUtil::TypeString(sb, ptr, nullptr, nullptr);
	}
	else
	{
		strEnd = ptr + strLen;
		strStart = ptr;
		while (ptr < strEnd)
		{
			c = *ptr++;
			if (c == '/')
			{
				sb->AppendC(strStart, (UIntOS)(ptr - strStart - 1));
				sb->AppendUTF8Char('.');
				strStart = ptr;
			}
			else if (c == '$')
			{
				sb->AppendC(strStart, (UIntOS)(ptr - strStart - 1));
				sb->AppendUTF8Char('.');
				strStart = ptr;
			}
		}
		sb->AppendC(strStart, (UIntOS)(strEnd - strStart));
	}
	return true;
}

UnsafeArray<UTF8Char> IO::Java::JavaClass::GetLVName(UnsafeArray<UTF8Char> sbuff, UInt16 index, NN<const MethodInfo> method, UIntOS codeOfst) const
{
	if (true) //method)
	{
		UIntOS i = 0;
		UIntOS j = method->lvList.GetCount();
		while (i < j)
		{
			NN<LocalVariableInfo> lv = method->lvList.GetItemNoCheck(i);
			if (lv->index == index && lv->startPC <= codeOfst && lv->startPC + (UIntOS)lv->length > codeOfst)
			{
				UnsafeArray<UTF8Char> ret;
				if (this->GetConstUTF8(sbuff, lv->nameIndex).SetTo(ret))
				{
					return ret;
				}
			}
			i++;
		}
	}
	*sbuff++ = 'v';
	return Text::StrUInt16(sbuff, index);
}

UnsafeArray<UTF8Char> IO::Java::JavaClass::GetLVType(UnsafeArray<UTF8Char> sbuff, UInt16 index, NN<const MethodInfo> method, UIntOS codeOfst, Optional<Data::ArrayListStringNN> importList, UnsafeArrayOpt<const UTF8Char> packageName) const
{
	if (true) //method)
	{
		UIntOS i;
		UIntOS j;
		i = 0;
		j = method->lvtList.GetCount();
		while (i < j)
		{
			NN<LocalVariableTypeInfo> lvt = method->lvtList.GetItemNoCheck(i);
			if (lvt->index == index && lvt->startPC <= codeOfst && lvt->startPC + (UIntOS)lvt->length > codeOfst)
			{
				Text::StringBuilderUTF8 sbTmp;
				this->DetailType(lvt->signatureIndex, sbTmp, importList, packageName);
				return Text::StrConcatC(sbuff, sbTmp.ToString(), sbTmp.GetLength());
			}
			i++;
		}

		i = 0;
		j = method->lvList.GetCount();
		while (i < j)
		{
			NN<LocalVariableInfo> lv = method->lvList.GetItemNoCheck(i);
			if (lv->index == index && lv->startPC <= codeOfst && lv->startPC + (UIntOS)lv->length > codeOfst)
			{
				Text::StringBuilderUTF8 sbTmp;
				this->DetailType(lv->descriptorIndex, sbTmp, importList, packageName);
				return Text::StrConcatC(sbuff, sbTmp.ToString(), sbTmp.GetLength());
			}
			i++;
		}
	}
	return Text::StrConcatC(sbuff, UTF8STRC("java.lang.Object"));
}

Bool IO::Java::JavaClass::MethodParse(NN<MethodInfo> method, UnsafeArray<const UInt8> methodBuff) const
{
	method->accessFlags = ReadMUInt16(&methodBuff[0]);
	method->nameIndex = ReadMUInt16(&methodBuff[2]);
	method->descriptorIndex = ReadMUInt16(&methodBuff[4]);
	method->code = nullptr;
	method->maxStacks = 0;
	method->maxLocals = 0;
	method->signatureIndex = 0;
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	UInt16 attrCnt = ReadMUInt16(&methodBuff[6]);
	UInt16 i;
	const UInt8 *ptr = &methodBuff[8];
	i = 0;
	while (i < attrCnt)
	{
		UInt32 len = ReadMUInt32(&ptr[2]);
		UInt16 nameIndex = ReadMUInt16(&ptr[0]);
		UInt16 j;
		sbuff[0] = 0;
		if (this->GetConstUTF8(sbuff, nameIndex).SetTo(sptr))
		{
			if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("Code")))
			{
				UnsafeArray<UInt8> code;
				UInt32 codeLen = ReadMUInt32(&ptr[10]);
				const UInt8 *ptr2;
				method->maxStacks = ReadMUInt16(&ptr[6]);
				method->maxLocals = ReadMUInt16(&ptr[8]);
				method->code = code = MemAllocArr(UInt8, codeLen);
				method->codeLen = codeLen;
				MemCopyNO(&code[0], &ptr[14], codeLen);
				ptr2 = &ptr[14 + codeLen];
				UInt16 exceptLen = ReadMUInt16(&ptr2[0]);
				ptr2 += 2;
				while (exceptLen-- > 0)
				{
					NN<ExceptionHdlrInfo> exHdlr = MemAllocNN(ExceptionHdlrInfo);
					exHdlr->startPC = ReadMUInt16(&ptr2[0]);
					exHdlr->endPC = ReadMUInt16(&ptr2[2]);
					exHdlr->handlerPC = ReadMUInt16(&ptr2[4]);
					exHdlr->catchType = ReadMUInt16(&ptr2[6]);
					method->exHdlrList.Add(exHdlr);
					ptr2 += 8;
				}
				UInt16 attrCount = ReadMUInt16(&ptr2[0]);
				ptr2 += 2;
				j = 0;
				while (j < attrCount)
				{
					UInt32 len = ReadMUInt32(&ptr2[2]);
					UInt16 nameIndex = ReadMUInt16(&ptr2[0]);
					sbuff[0] = 0;
					if (this->GetConstUTF8(sbuff, nameIndex).SetTo(sptr))
					{
						if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("LocalVariableTable")))
						{
							const UInt8 *lvTable = &ptr2[6];
							UIntOS local_variable_table_length = ReadMUInt16(lvTable);
							UIntOS k;
							NN<LocalVariableInfo> lv;
							if (local_variable_table_length * 10 + 2 <= len)
							{
								k = 0;
								while (k < local_variable_table_length)
								{
									lv = MemAllocNN(LocalVariableInfo);
									lv->startPC = ReadMUInt16(&lvTable[2 + k * 10 + 0]);
									lv->length = ReadMUInt16(&lvTable[2 + k * 10 + 2]);
									lv->nameIndex = ReadMUInt16(&lvTable[2 + k * 10 + 4]);
									lv->descriptorIndex = ReadMUInt16(&lvTable[2 + k * 10 + 6]);
									lv->index = ReadMUInt16(&lvTable[2 + k * 10 + 8]);
									method->lvList.Add(lv);
									k++;
								}
							}
						}
						else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("LocalVariableTypeTable")))
						{
							const UInt8 *lvtTable = &ptr2[6];
							UIntOS local_variable_type_table_length = ReadMUInt16(lvtTable);
							UIntOS k;
							NN<LocalVariableTypeInfo> lvt;
							if (local_variable_type_table_length * 10 + 2 <= len)
							{
								k = 0;
								while (k < local_variable_type_table_length)
								{
									lvt = MemAllocNN(LocalVariableTypeInfo);
									lvt->startPC = ReadMUInt16(&lvtTable[2 + k * 10 + 0]);
									lvt->length = ReadMUInt16(&lvtTable[2 + k * 10 + 2]);
									lvt->nameIndex = ReadMUInt16(&lvtTable[2 + k * 10 + 4]);
									lvt->signatureIndex = ReadMUInt16(&lvtTable[2 + k * 10 + 6]);
									lvt->index = ReadMUInt16(&lvtTable[2 + k * 10 + 8]);
									method->lvtList.Add(lvt);
									k++;
								}
							}
						}
						else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("LineNumberTable")))
						{
							UInt16 line_number_table_length = ReadMUInt16(&ptr2[6]);
							UInt16 k = 0;
							const UInt8 *ptr3 = &ptr2[8];
							while (k < line_number_table_length)
							{
								NN<LineNumberInfo> lineNumber = MemAllocNN(LineNumberInfo);
								lineNumber->startPC = ReadMUInt16(&ptr3[0]);
								lineNumber->lineNumber = ReadMUInt16(&ptr3[2]);
								method->lineNumList.Add(lineNumber);
								k++;
								ptr3 += 4;
							}
						}
					}
					ptr2 += 6 + len;
					j++;
				}
			}
			else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("Exceptions")))
			{
				UInt16 exCnt = ReadMUInt16(&ptr[6]);
				UInt16 j = 0;
				while (j < exCnt)
				{
					method->exList.Add(ReadMUInt16(&ptr[8 + j * 2]));
					j++;
				}
			}
			else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("Signature")))
			{
				if (len == 2)
				{
					method->signatureIndex = ReadMUInt16(&ptr[6]);
				}
			}
		}
		ptr += len + 6;

		i++;
	}
	return true;
}

void IO::Java::JavaClass::MethodFree(NN<MethodInfo> method) const
{
	UnsafeArray<UInt8> code;
	if (method->code.SetTo(code))
	{
		MemFreeArr(code);
		method->code = nullptr;
	}
	method->exHdlrList.MemFreeAll();
	method->lvList.MemFreeAll();
	method->lvtList.MemFreeAll();
	method->lineNumList.MemFreeAll();
}

void IO::Java::JavaClass::AppendCodeClassName(NN<Text::StringBuilderUTF8> sb, UnsafeArray<const UTF8Char> className, Optional<Data::ArrayListStringNN> importList, UnsafeArrayOpt<const UTF8Char> packageName) const
{
	UIntOS classNameLen = Text::StrCharCnt(className);
	UIntOS i = Text::StrLastIndexOfCharC(className, classNameLen, '.');
	if (i == INVALID_INDEX)
	{
		sb->AppendC(className, classNameLen);
		return;
	}
	UnsafeArray<const UTF8Char> nnpackageName;
	if (packageName.SetTo(nnpackageName) && Text::StrStartsWith(className, nnpackageName) && i == Text::StrCharCnt(nnpackageName))
	{
		sb->AppendC(className + i + 1, classNameLen - i - 1);
		return;
	}
	if (Text::StrStartsWithC(className, classNameLen, UTF8STRC("java.lang.")) && i == 9)
	{
		sb->AppendC(className + i + 1, classNameLen - i - 1);
		return;
	}
	NN<Data::ArrayListStringNN> nnimportList;
	if (!importList.SetTo(nnimportList))
	{
		sb->AppendC(className, classNameLen);
		return;
	}
	if (Text::StrEndsWithC(className, classNameLen, UTF8STRC("[]")))
	{
		Text::StringBuilderUTF8 sbCls;
		sbCls.AppendC(className, classNameLen - 2);
		if (nnimportList->SortedIndexOfC(sbCls.ToCString()) >= 0)
		{
			sb->AppendC(className + i + 1, classNameLen - i - 1);
			return;
		}
		nnimportList->SortedInsert(Text::String::New(sbCls.ToString(), sbCls.GetLength()));
		sb->AppendC(className + i + 1, classNameLen - i - 1);
	}
	else
	{
		if (nnimportList->SortedIndexOfC(Text::CStringNN(className, classNameLen)) >= 0)
		{
			sb->AppendC(className + i + 1, classNameLen - i - 1);
			return;
		}
		nnimportList->SortedInsert(Text::String::New(className, classNameLen));
		sb->AppendC(className + i + 1, classNameLen - i - 1);
	}
}

void IO::Java::JavaClass::AppendCodeClassContent(NN<Text::StringBuilderUTF8> sb, UIntOS lev, UnsafeArray<const UTF8Char> className, NN<Data::ArrayListStringNN> importList, UnsafeArrayOpt<const UTF8Char> packageName)
{
	UnsafeArray<UInt8> annotations;
	UInt32 annoLen;
	if (this->GetAnnotations(annoLen).SetTo(annotations))
	{
		Data::ArrayListNN<JavaAnnotation> annoList;
		if (JavaElementValue::ParseAnnotations(annoList, *this, annotations, annotations + annoLen))
		{
			UIntOS i = 0;
			UIntOS j = annoList.GetCount();
			while (i < j)
			{
				AppendIndent(sb, lev);
				annoList.GetItemNoCheck(i)->ToString(sb, importList, packageName);
				sb->AppendC(UTF8STRC("\r\n"));
				i++;
			}
			annoList.DeleteAll();
		}
	}
	AppendIndent(sb, lev);
	if (this->accessFlags & 1) //ACC_PUBLIC
	{
		sb->AppendC(UTF8STRC("public "));
	}
	else if (accessFlags & 2) //ACC_PRIVATE
	{
		sb->AppendC(UTF8STRC("private "));
	}
	else if (accessFlags & 4) //ACC_PROTECTED
	{
		sb->AppendC(UTF8STRC("protected "));
	}

	if (accessFlags & 8) //ACC_STATIC
	{
		sb->AppendC(UTF8STRC("static "));
	}
	if (accessFlags & 0x10) //ACC_FINAL
	{
		sb->AppendC(UTF8STRC("final "));
	}
	if (accessFlags & 0x40) //ACC_VOLATILE
	{
		sb->AppendC(UTF8STRC("volatile "));
	}
	if (accessFlags & 0x80) //ACC_TRANSIENT
	{
		sb->AppendC(UTF8STRC("transient "));
	}
	if (accessFlags & 0x0100) //ACC_NATIVE
	{
		sb->AppendC(UTF8STRC("native "));
	}

	if (accessFlags & 0x0200) //ACC_INTERFACE
	{
		sb->AppendC(UTF8STRC("interface "));
	}
	else if (accessFlags & 0x0400) //ACC_ABSTRACT
	{
		sb->AppendC(UTF8STRC("abstract class "));
	}
	else if (accessFlags & 0x0800) //ACC_STRICT
	{
		sb->AppendC(UTF8STRC("strict class"));
	}
	else if (accessFlags & 0x1000) //ACC_SYNTHETIC
	{
		sb->AppendC(UTF8STRC("synthetic class"));
	}
	else if (accessFlags & 0x2000) //ACC_ANNOTATION
	{
		sb->AppendC(UTF8STRC("annotation class"));
	}
	else if (accessFlags & 0x4000) //ACC_ENUM
	{
		sb->AppendC(UTF8STRC("enum "));
	}
	else
	{
		sb->AppendC(UTF8STRC("class "));
	}
	sb->AppendSlow(className);
	Text::StringBuilderUTF8 sbTmp;
	UTF8Char sbuff[256];
	UIntOS i;
	UIntOS j;
	if (this->signatureIndex != 0 && this->GetConstUTF8(sbuff, this->signatureIndex).NotNull())
	{
		UnsafeArray<const UTF8Char> ptr = sbuff;
		UTF8Char c;
		Bool isType = false;
		Bool isComma = false;
		if (ptr[0] == '<')
		{
			sb->AppendUTF8Char('<');
			ptr++;
			while (true)
			{
				c = *ptr++;
				if (c == 0)
				{
					ptr--;
					break;
				}
				else if (c == '>')
				{
					sb->AppendUTF8Char(c);
					break;
				}
				else if (c == ':')
				{
					isType = true;
				}
				else if (c == ';')
				{
					isType = false;
					isComma = true;
				}
				else if (!isType)
				{
					if (isComma)
					{
						sb->AppendC(UTF8STRC(", "));
						isComma = false;
					}
					sb->AppendUTF8Char(c);
				}
			}
		}
		sbTmp.ClearStr();
		ptr = JavaUtil::TypeString(sbTmp, ptr, importList, packageName);
		if (!sbTmp.Equals(UTF8STRC("Object")))
		{
			sb->AppendC(UTF8STRC(" extends "));
			sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
		}
		if (this->interfaces && this->interfaceCnt > 0)
		{
			i = 0;
			while (i < this->interfaceCnt)
			{
				if (i == 0)
				{
					sb->AppendC(UTF8STRC(" implements "));
				}
				else
				{
					sb->AppendC(UTF8STRC(", "));
				}
				ptr = JavaUtil::TypeString(sb, ptr, importList, packageName);
				i++;
			}
		}
	}
	else
	{
		sbTmp.ClearStr();
		if (this->GetSuperClass(sbTmp))
		{
			if (!sbTmp.Equals(UTF8STRC("java.lang.Object")))
			{
				sb->AppendC(UTF8STRC(" extends "));
				this->AppendCodeClassName(sb, sbTmp.ToString(), importList, packageName);
			}
		}
		if (this->interfaces && this->interfaceCnt > 0)
		{
			i = 0;
			while (i < this->interfaceCnt)
			{
				if (i == 0)
				{
					sb->AppendC(UTF8STRC(" implements "));
				}
				else
				{
					sb->AppendC(UTF8STRC(", "));
				}
				sbTmp.ClearStr();
				this->ClassNameString(ReadMUInt16(&this->interfaces[i * 2]), sbTmp);
				this->AppendCodeClassName(sb, sbTmp.ToString(), importList, packageName);
				i++;
			}
		}
	}
	sb->AppendC(UTF8STRC(" {\r\n"));

	Data::FastStringMapNN<Text::String> fieldInitMap;
	UnsafeArray<UnsafeArray<UInt8>> methods;
	UIntOS clinitIndex = INVALID_INDEX;
	if (this->methods.SetTo(methods))
	{
		UTF8Char typeBuff[256];
		MethodInfo method;
		i = 0;
		j = this->MethodsGetCount();
		while (i < j)
		{
			if (this->MethodParse(method, methods[i]))
			{
				sbTmp.ClearStr();
				if (method.signatureIndex != 0)
				{
					this->DetailNameType(method.nameIndex, method.signatureIndex, this->thisClass, nullptr, sbTmp, typeBuff, &method, importList, packageName);
				}
				else
				{
					this->DetailNameType(method.nameIndex, method.descriptorIndex, this->thisClass, nullptr, sbTmp, typeBuff, &method, importList, packageName);
				}
				MethodFree(method);
				if (sbTmp.Equals(CSTR("void <clinit>()")))
				{
					clinitIndex = i;
					sbTmp.ClearStr();
					this->AppendCodeMethod(sbTmp, i, 0, false, true, importList, packageName);
					Text::PString sarr[2];
					Bool started = false;
					sarr[1] = sbTmp;
					while (true)
					{
						i = Text::StrSplitLineP(sarr, 2, sarr[1]);
						if (sarr[0].Equals(CSTR("{")))
						{
							started = true;
						}
						else if (sarr[0].Equals(CSTR("}")))
						{
							if (started)
							{
								break;
							}
						}
						else if (started)
						{
							j = sarr[0].IndexOf(CSTR(" = "));
							if (j != INVALID_INDEX)
							{
								UIntOS k = Text::CStringNN(sarr[0].v, j).LastIndexOf('.') + 1;
								fieldInitMap.PutC(Text::CStringNN(sarr[0].v + k, j - k), Text::String::New(sarr[0].Substring(j).ToCString()));
							}
						}
						if (i != 2)
							break;
					}
					break;
				}

			}
			i++;
		}
	}

	i = 0;
	j = this->FieldsGetCount();
	while (i < j)
	{
		AppendIndent(sb, lev + 1);
		this->AppendCodeField(sb, i, importList, packageName, fieldInitMap);
		sb->AppendC(UTF8STRC(";\r\n"));
		i++;
	}
	i = fieldInitMap.GetCount();
	while (i-- > 0)
	{
		fieldInitMap.GetItemNoCheck(i)->Release();
	}
	fieldInitMap.Clear();

	i = 0;
	j = this->MethodsGetCount();
	while (i < j)
	{
		if (i != clinitIndex)
		{
			sb->AppendC(UTF8STRC("\r\n"));
			this->AppendCodeMethod(sb, i, lev + 1, false, true, importList, packageName);
		}
		i++;
	}
	AppendIndent(sb, lev);
	sb->AppendC(UTF8STRC("}\r\n"));
}

void IO::Java::JavaClass::AppendCodeField(NN<Text::StringBuilderUTF8> sb, UIntOS index, Optional<Data::ArrayListStringNN> importList, UnsafeArrayOpt<const UTF8Char> packageName, Optional<Data::FastStringMapNN<Text::String>> fieldInitMap) const
{
	UnsafeArray<UnsafeArray<UInt8>> fields;
	if (!this->fields.SetTo(fields) || index >= this->fieldsCnt)
	{
		return;
	}
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	Text::StringBuilderUTF8 sbValue;
	UnsafeArray<UInt8> ptr =fields[index];
	UInt16 accessFlags = ReadMUInt16(ptr);
	UInt16 nameIndex = ReadMUInt16(&ptr[2]);
	UInt16 descriptorIndex = ReadMUInt16(&ptr[4]);
	UInt16 signatureIndex = 0;
	UInt16 attrCnt = ReadMUInt16(&ptr[6]);
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> constPoolVal;
	this->GetConstUTF8(sbuff, descriptorIndex);
	Text::StringBuilderUTF8 sbTypeName;
	JavaUtil::TypeString(sbTypeName, sbuff, nullptr, nullptr);
	UInt16 i = 0;
	ptr += 8;
	while (i < attrCnt)
	{
		UInt32 len = ReadMUInt32(&ptr[2]);
		UInt16 nameIndex = ReadMUInt16(&ptr[0]);
		sbuff[0] = 0;
		if (this->GetConstUTF8(sbuff, nameIndex).SetTo(sptr))
		{
			if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("ConstantValue")))
			{
				nameIndex = ReadMUInt16(&ptr[6]);
				if (nameIndex > 0 && nameIndex < this->constPoolCnt && this->constPool.SetTo(constPool) && constPool[nameIndex].SetTo(constPoolVal))
				{
					if (constPoolVal[0] == 3)
					{
						sbValue.AppendC(UTF8STRC(" = "));
						if (sbTypeName.Equals(UTF8STRC("boolean")))
						{
							if (ReadMInt32(&constPoolVal[1]) != 0)
							{
								sbValue.AppendC(UTF8STRC("true"));
							}
							else
							{
								sbValue.AppendC(UTF8STRC("false"));
							}
						}
						else
						{
							sbValue.AppendI32(ReadMInt32(&constPoolVal[1]));
						}
					}
					else if (constPoolVal[0] == 4)
					{
						sbValue.AppendC(UTF8STRC(" = "));
						Text::SBAppendF32(sbValue, ReadMFloat(&constPoolVal[1]));
						sbValue.AppendUTF8Char('f');
					}
					else if (constPoolVal[0] == 5)
					{
						sbValue.AppendC(UTF8STRC(" = "));
						sbValue.AppendI64(ReadMInt64(&constPoolVal[1]));
						sbValue.AppendUTF8Char('L');
					}
					else if (constPoolVal[0] == 6)
					{
						sbValue.AppendC(UTF8STRC(" = "));
						Text::SBAppendF64(sbValue, ReadMDouble(&constPoolVal[1]));
					}
					else if (constPoolVal[0] == 8)
					{
						UInt16 sindex = ReadMUInt16(&constPoolVal[1]);
						UInt16 strLen;
						if (constPool[sindex].SetTo(constPoolVal) && constPoolVal[0] == 1)
						{
							sbValue.AppendC(UTF8STRC(" = "));
							strLen = ReadMUInt16(&constPoolVal[1]);
							UnsafeArray<const UTF8Char> s = Text::StrCopyNewC(UnsafeArray<const UInt8>(constPoolVal) + 3, strLen);
							Text::JSText::ToJSTextDQuote(sbValue, s);
							Text::StrDelNew(s);
						}
					}
					else
					{
						printf("AppendCodeField: Unsupported type %d\r\n", constPoolVal[0]);
					}
				}
			}
			else if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("Signature")))
			{
				if (len == 2)
				{
					signatureIndex = ReadMUInt16(&ptr[6]);
				}
			}
		}
		ptr += len + 6;

		i++;
	}

	if (accessFlags & 1)
	{
		sb->AppendC(UTF8STRC("public "));
	}
	if (accessFlags & 2)
	{
		sb->AppendC(UTF8STRC("private "));
	}
	if (accessFlags & 4)
	{
		sb->AppendC(UTF8STRC("protected "));
	}
	if (accessFlags & 8)
	{
		sb->AppendC(UTF8STRC("static "));
	}
	if (accessFlags & 0x10)
	{
		sb->AppendC(UTF8STRC("final "));
	}
	if (accessFlags & 0x40)
	{
		sb->AppendC(UTF8STRC("volatile "));
	}
	if (signatureIndex != 0)
	{
		this->GetConstUTF8(sbuff, signatureIndex);
		JavaUtil::TypeString(sb, sbuff, importList, packageName);
	}
	else if (importList.IsNull() && packageName.IsNull() == 0)
	{
		sb->AppendC(sbTypeName.ToString(), sbTypeName.GetLength());
	}
	else
	{
		this->AppendCodeClassName(sb, sbTypeName.ToString(), importList, packageName);
	}
	sb->AppendUTF8Char(' ');
	sptr = this->GetConstUTF8(sbuff, nameIndex).Or(sbuff);
	sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
	NN<Data::FastStringMapNN<Text::String>> nnfieldInitMap;
	NN<Text::String> s;
	if (fieldInitMap.SetTo(nnfieldInitMap) && nnfieldInitMap->GetC(CSTRZP(sbuff, sptr)).SetTo(s))
	{
		sb->Append(s);
	}
	else
	{
		sb->AppendC(sbValue.ToString(), sbValue.GetLength());
	}
}

void IO::Java::JavaClass::AppendCodeMethod(NN<Text::StringBuilderUTF8> sb, UIntOS index, UIntOS lev, Bool disasm, Bool decompile, Optional<Data::ArrayListStringNN> importList, UnsafeArrayOpt<const UTF8Char> packageName) const
{
	UnsafeArray<UnsafeArray<UInt8>> methods;
	if (!this->methods.SetTo(methods) || index >= this->methodCnt)
	{
		return;
	}
	Text::StringBuilderUTF8 sbTmp;
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UInt8> ptr = methods[index];
	UInt16 i;
	UIntOS j;
	UTF8Char typeBuff[256];
	MethodInfo method;
	MethodParse(method, ptr);
	UInt16 attrCnt = ReadMUInt16(&methods[index][6]);

	ptr = &methods[index][8];
	i = 0;
	while (i < attrCnt)
	{
		UInt32 len = ReadMUInt32(&ptr[2]);
		UInt16 nameIndex = ReadMUInt16(&ptr[0]);
		UInt16 j;
		sbuff[0] = 0;
		if (this->GetConstUTF8(sbuff, nameIndex).SetTo(sptr))
		{
			if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("RuntimeVisibleAnnotations")))
			{
				UInt16 num_annotations = ReadMUInt16(&ptr[6]);
				UnsafeArray<const UInt8> annptr = &ptr[8];
				j = 0;

				while (j < num_annotations)
				{
					AppendIndent(sb, lev);
					annptr = this->DetailAnnotation(annptr, &ptr[6 + len], sb, importList, packageName);
					sb->AppendC(UTF8STRC("\r\n"));

					j++;
				}
			}
		}
		ptr += len + 6;

		i++;
	}

	ptr = methods[index];
	AppendIndent(sb, lev);
	if (method.accessFlags & 1)
	{
		sb->AppendC(UTF8STRC("public "));
	}
	if (method.accessFlags & 2)
	{
		sb->AppendC(UTF8STRC("private "));
	}
	if (method.accessFlags & 4)
	{
		sb->AppendC(UTF8STRC("protected "));
	}
	if (method.accessFlags & 8)
	{
		sb->AppendC(UTF8STRC("static "));
	}
	if (method.accessFlags & 0x10)
	{
		sb->AppendC(UTF8STRC("final "));
	}
	if (method.accessFlags & 0x20)
	{
		sb->AppendC(UTF8STRC("synchronized "));
	}
	if (method.accessFlags & 0x100)
	{
		sb->AppendC(UTF8STRC("native "));
	}
	if (method.accessFlags & 0x400)
	{
		sb->AppendC(UTF8STRC("abstract "));
	}
	if (method.signatureIndex != 0)
	{
		this->DetailNameType(method.nameIndex, method.signatureIndex, this->thisClass, nullptr, sb, typeBuff, &method, importList, packageName);
	}
	else
	{
		this->DetailNameType(method.nameIndex, method.descriptorIndex, this->thisClass, nullptr, sb, typeBuff, &method, importList, packageName);
	}
	ptr = &methods[index][8];
	i = 0;
	j = method.exList.GetCount();
	while (i < j)
	{
		if (i == 0)
		{
			sb->AppendC(UTF8STRC(" throws "));
		}
		else
		{
			sb->AppendC(UTF8STRC(", "));
		}
		sbTmp.ClearStr();
		this->ClassNameString(method.exList.GetItem(i), sbTmp);
		this->AppendCodeClassName(sb, sbTmp.ToString(), importList, packageName);
		i++;
	}

	sb->AppendC(UTF8STRC("\r\n"));
	AppendIndent(sb, lev);
	sb->AppendC(UTF8STRC("{\r\n"));
	if (disasm)
	{
		AppendIndent(sb, (lev + 1));
		sb->AppendC(UTF8STRC("/*\r\n"));

		ptr = &methods[index][8];
		i = 0;
		while (i < attrCnt)
		{
			UInt32 len = ReadMUInt32(&ptr[2]);
			UInt16 nameIndex = ReadMUInt16(&ptr[0]);
			sbuff[0] = 0;
			if (this->GetConstUTF8(sbuff, nameIndex).SetTo(sptr))
			{
				if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("Code")))
				{
					UInt32 codeLen = ReadMUInt32(&ptr[10]);
					this->DetailCode(&ptr[14], codeLen, (lev + 1), sb);
				}
			}
			ptr += len + 6;

			i++;
		}
		i = 0;
		j = method.exHdlrList.GetCount();
		if (j > 0)
		{
			NN<ExceptionHdlrInfo> exHdlr;
			AppendIndent(sb, (lev + 1));
			sb->AppendC(UTF8STRC("*\r\n"));

			while (i < j)
			{
				exHdlr = method.exHdlrList.GetItemNoCheck(i);
				AppendIndent(sb, (lev + 1));
				sb->AppendC(UTF8STRC("* "));
				sb->AppendC(UTF8STRC("Exception: startPC = "));
				sb->AppendU16(exHdlr->startPC);
				sb->AppendC(UTF8STRC(", endPC = "));
				sb->AppendU16(exHdlr->endPC);
				sb->AppendC(UTF8STRC(", handlerPC = "));
				sb->AppendU16(exHdlr->handlerPC);
				sb->AppendC(UTF8STRC(", catchType = "));
				sb->AppendU16(exHdlr->catchType);
				sb->AppendUTF8Char(' ');
				this->DetailClassName(exHdlr->catchType, sb);
				sb->AppendC(UTF8STRC("\r\n"));
				i++;
			}
		}

		AppendIndent(sb, (lev + 1));
		sb->AppendC(UTF8STRC("*/\r\n"));
	}
	if (decompile)
	{
		ptr = &methods[index][8];
		i = 0;
		while (i < attrCnt)
		{
			UInt32 len = ReadMUInt32(&ptr[2]);
			UInt16 nameIndex = ReadMUInt16(&ptr[0]);
			sbuff[0] = 0;
			if (this->GetConstUTF8(sbuff, nameIndex).SetTo(sptr))
			{
				if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("Code")))
				{
					this->AppendCodeMethodCodes(sb, lev + 1, importList, packageName, ptr, typeBuff, method);
				}
			}
			ptr += len + 6;

			i++;
		}
	}
	AppendIndent(sb, lev);
	sb->AppendC(UTF8STRC("}\r\n"));
	MethodFree(method);
}

void IO::Java::JavaClass::AppendCodeMethodCodes(NN<Text::StringBuilderUTF8> sb, UIntOS lev, Optional<Data::ArrayListStringNN> importList, UnsafeArrayOpt<const UTF8Char> packageName, UnsafeArray<const UInt8> codeAttr, UnsafeArray<const UTF8Char> typeBuff, NN<const MethodInfo> method) const
{
	IO::Java::JavaClass::DecompileEnv env;
	UInt16 maxLocal = ReadMUInt16(&codeAttr[8]);
	UInt32 codeLen = ReadMUInt32(&codeAttr[10]);
	Data::ArrayListStringNN stackVal;
	Data::ArrayListStringNN stackTypes;
	UTF8Char sbuff[256];
	UIntOS i;
	Text::StringBuilderUTF8 sbTmp;
	env.localTypes = MemAllocArr(Optional<Text::String>, maxLocal);
	env.method = method;
	env.stacks = stackVal;
	env.stackTypes = stackTypes;
	env.activeExHdlrRanges.Clear();
	env.decompiledExHdlrBlocks.Clear();
	env.importList = importList;
	env.packageName = packageName;
	env.returnType = nullptr;
	sbTmp.ClearStr();
	if (this->MethodGetReturnType(method->descriptorIndex, sbTmp))
	{
		env.returnType = Text::String::New(sbTmp.ToString(), sbTmp.GetLength());
	}

	if (maxLocal > 0)
	{
		i = maxLocal;
		while (i-- > 0)
		{
			env.localTypes[i] = nullptr;
			sbuff[0] = 'v';
			Text::StrUIntOS(&sbuff[1], i);
		}
	}

	if ((method->accessFlags & 8) != 0)
	{
		i = 0;
	}
	else
	{
		sbTmp.ClearStr();
		this->ClassNameString(this->thisClass, sbTmp);
		env.localTypes[0] = Text::String::New(sbTmp.ToString(), sbTmp.GetLength()).Ptr();
		i = 1;
	}
	UInt8 c;
	if (typeBuff[0] == '(')
	{
		typeBuff++;
	}
	while (true)
	{
		c = *typeBuff;
		if (c == ')' || c == 0)
		{
			break;
		}
		sbTmp.ClearStr();
		typeBuff = JavaUtil::TypeString(sbTmp, typeBuff, nullptr, nullptr);
		env.localTypes[i] = Text::String::New(sbTmp.ToString(), sbTmp.GetLength()).Ptr();
		i++;
	}

	UnsafeArray<const UInt8> codePtr = &codeAttr[14];
	env.codeStart = codePtr;
	this->DecompileCode(codePtr, codePtr + codeLen, env, lev, sb);
	if (stackVal.GetCount() != stackTypes.GetCount())
	{
		i = stackVal.GetCount();
		while (i-- > 0)
		{
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("// Unprocessed stack: "));
			sb->AppendOpt(stackVal.GetItem(i));
			sb->AppendC(UTF8STRC("\r\n"));
			OPTSTR_DEL(stackVal.GetItem(i));
		}
		i = stackTypes.GetCount();
		while (i-- > 0)
		{
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("// Unprocessed stack type: "));
			sb->AppendOpt(stackTypes.GetItem(i));
			sb->AppendC(UTF8STRC("\r\n"));
			OPTSTR_DEL(stackTypes.GetItem(i));
		}
	}
	else
	{
		i = stackVal.GetCount();
		while (i-- > 0)
		{
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("// Unprocessed stack: "));
			sb->AppendOpt(stackTypes.GetItem(i));
			sb->AppendC(UTF8STRC(" "));
			sb->AppendOpt(stackVal.GetItem(i));
			sb->AppendC(UTF8STRC("\r\n"));
			OPTSTR_DEL(stackTypes.GetItem(i));
			OPTSTR_DEL(stackVal.GetItem(i));
		}
	}

	NN<Text::String> s;
	i = maxLocal;
	while (i-- > 0)
	{
		if (env.localTypes[i].SetTo(s))
		{
			s->Release();
		}
	}
	MemFreeArr(env.localTypes);
	OPTSTR_DEL(env.returnType);
}

void IO::Java::JavaClass::Init(Data::ByteArrayR buff)
{
	this->fileBuff = nullptr;
	this->fileBuffSize = 0;
	this->constPoolCnt = 0;
	this->constPool = nullptr;
	this->accessFlags = 0;
	this->thisClass = 0;
	this->superClass = 0;
	this->interfaceCnt = 0;
	this->interfaces = 0;
	this->fieldsCnt = 0;
	this->fields = nullptr;
	this->methodCnt = 0;
	this->methods = nullptr;
	this->attrCnt = 0;
	this->attrs = nullptr;
	this->signatureIndex = 0;
	if (buff.GetSize() < 26)
	{
		return;
	}
	if (ReadMUInt32(&buff[0]) != 0xCAFEBABE)
	{
		return;
	}
	this->fileBuffSize = buff.GetSize();
	UnsafeArray<UInt8> fileBuff;
	this->fileBuff = fileBuff = MemAllocArr(UInt8, buff.GetSize());
	MemCopyNO(&fileBuff[0], buff.Arr().Ptr(), buff.GetSize());

	UIntOS ofst;
	UInt16 constant_pool_count = ReadMUInt16(&fileBuff[8]);
	UInt16 i;
	UInt16 j;
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	Bool valid = true;
	this->constPoolCnt = constant_pool_count;
	this->constPool = constPool = MemAllocArr(UnsafeArrayOpt<UInt8>, this->constPoolCnt);
	constPool[0] = nullptr;
	i = 1;
	ofst = 10;
	while (i < constant_pool_count && ofst < this->fileBuffSize)
	{
		UInt16 strLen;
		constPool[i] = &fileBuff[ofst];
		switch (fileBuff[ofst])
		{
		case 1: //CONSTANT_Utf8
			if (ofst + 3 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			strLen = ReadMUInt16(&fileBuff[ofst + 1]);
			if (ofst + 3 + strLen > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 3 + (UIntOS)strLen;
			break;
		case 3: //CONSTANT_Integer
			if (ofst + 5 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 5;
			break;
		case 4: //CONSTANT_Float
			if (ofst + 5 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 5;
			break;
		case 5: //CONSTANT_Long
			if (ofst + 9 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 9;
			i++;
			constPool[i] = nullptr;
			break;
		case 6: //CONSTANT_Double
			if (ofst + 9 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 9;
			i++;
			constPool[i] = nullptr;
			break;
		case 7: //CONSTANT_Class
			if (ofst + 3 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 3;
			break;
		case 8: //CONSTANT_String
			if (ofst + 3 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 3;
			break;
		case 9: //CONSTANT_Fieldref
			if (ofst + 5 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 5;
			break;
		case 10: //CONSTANT_Methodref
			if (ofst + 5 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 5;
			break;
		case 11: //CONSTANT_InterfaceMethodref
			if (ofst + 5 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 5;
			break;
		case 12: //CONSTANT_NameAndType
			if (ofst + 5 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 5;
			break;
		case 15: //CONSTANT_MethodHandle
			if (ofst + 4 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 4;
			break;
		case 16: //CONSTANT_MethodType
			if (ofst + 3 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 3;
			break;
		case 18: //CONSTANT_InvokeDynamic
			if (ofst + 5 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 5;
			break;
		case 19: //CONSTANT_Module
			if (ofst + 3 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 3;
			break;
		case 20: //CONSTANT_Package
			if (ofst + 3 > this->fileBuffSize)
			{
				this->constPoolCnt = i;
				valid = false;
				break;
			}
			ofst += 3;
			break;
		default:
			printf("Constant Pool %d/%d, unknown tag %d\r\n", i, constant_pool_count, fileBuff[ofst]);
			this->constPoolCnt = i;
			valid = false;
			break;
		}
		if (!valid)
		{
			break;
		}
		
		i++;
	}
	if (!valid || ofst + 12 > this->fileBuffSize)
	{
		return;
	}

	this->accessFlags = ReadMUInt16(&fileBuff[ofst]);
	this->thisClass = ReadMUInt16(&fileBuff[ofst + 2]);
	this->superClass = ReadMUInt16(&fileBuff[ofst + 4]);
	this->interfaceCnt = ReadMUInt16(&fileBuff[ofst + 6]);
	ofst += 8;
	if (ofst + this->interfaceCnt * 2 > this->fileBuffSize)
	{
		return ;
	}
	this->interfaces = &fileBuff[ofst];
	ofst += this->interfaceCnt * 2;
	if (ofst + 2 > this->fileBuffSize)
	{
		return;
	}
	UInt16 fields_count = ReadMUInt16(&fileBuff[ofst]);
	ofst += 2;
	this->fieldsCnt = fields_count;
	if (this->fieldsCnt > 0)
	{
		UnsafeArray<UnsafeArray<UInt8>> fields;
		this->fields = fields = MemAllocArr(UnsafeArray<UInt8>, this->fieldsCnt);
		i = 0;
		while (i < fields_count)
		{
			fields[i] = &fileBuff[ofst];
			if (ofst + 8 > this->fileBuffSize)
			{
				this->fieldsCnt = i;
				return;
			}
			UInt16 attributes_count = ReadMUInt16(&fileBuff[ofst + 6]);
			ofst += 8;
			j = 0;
			while (j < attributes_count)
			{
				if (ofst + 6 > this->fileBuffSize)
				{
					this->fieldsCnt = i;
					return;
				}
				ofst += 6 + ReadMUInt32(&fileBuff[ofst + 2]);
				j++;
			}
			i++;
		}
	}

	if (ofst + 2 > this->fileBuffSize)
	{
		return ;
	}
	UInt16 methods_count = ReadMUInt16(&fileBuff[ofst]);
	ofst += 2;
	this->methodCnt = methods_count;
	if (this->methodCnt > 0)
	{
		UnsafeArray<UnsafeArray<UInt8>> methods;
		this->methods = methods = MemAllocArr(UnsafeArray<UInt8>, this->methodCnt);
		i = 0;
		while (i < methods_count)
		{
			methods[i] = &fileBuff[ofst];
			if (ofst + 8 > this->fileBuffSize)
			{
				this->methodCnt = i;
				return;
			}
			UInt16 attributes_count = ReadMUInt16(&fileBuff[ofst + 6]);

			ofst += 8;
			j = 0;
			while (j < attributes_count)
			{
				if (ofst + 6 > this->fileBuffSize)
				{
					this->methodCnt = i;
					return;
				}
				ofst += 6 + ReadMUInt32(&fileBuff[ofst + 2]);
				j++;
			}
			i++;
		}
	}
	if (ofst + 2 > this->fileBuffSize)
	{
		return ;
	}
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	UInt16 attributes_count = ReadMUInt16(&fileBuff[ofst]);
	ofst += 2;
	this->attrCnt = attributes_count;
	if (this->attrCnt > 0)
	{
		UnsafeArray<UnsafeArray<UInt8>> attrs;
		this->attrs = attrs = MemAllocArr(UnsafeArray<UInt8>, this->attrCnt);
		j = 0;
		while (j < attributes_count)
		{
			attrs[j] = &fileBuff[ofst];
			if (ofst + 6 > this->fileBuffSize)
			{
				this->attrCnt = j;
				return;
			}
			UInt32 len = ReadMUInt32(&fileBuff[ofst + 2]);
			UInt16 nameIndex = ReadMUInt16(&fileBuff[ofst + 0]);
			if (this->GetConstUTF8(sbuff, nameIndex).SetTo(sptr))
			{
				if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("Signature")) && len == 2)
				{
					this->signatureIndex = ReadMUInt16(&fileBuff[ofst + 6]);
				}
			}
			ofst += 6 + len;
			j++;
		}
	}
}

IO::Java::JavaClass::JavaClass(NN<Text::String> sourceName, Data::ByteArrayR buff) : IO::ParsedObject(sourceName)
{
	this->Init(buff);
}

IO::Java::JavaClass::JavaClass(Text::CStringNN sourceName, Data::ByteArrayR buff) : IO::ParsedObject(sourceName)
{
	this->Init(buff);
}

IO::Java::JavaClass::~JavaClass()
{
	UnsafeArray<UInt8> fileBuff;
	if (this->fileBuff.SetTo(fileBuff))
	{
		MemFreeArr(fileBuff);
		this->fileBuff = nullptr;
	}
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	if (this->constPool.SetTo(constPool))
	{
		MemFreeArr(constPool);
		this->constPool = nullptr;
	}
	UnsafeArray<UnsafeArray<UInt8>> arr;
	if (this->fields.SetTo(arr))
	{
		MemFreeArr(arr);
		this->fields = nullptr;
	}
	if (this->methods.SetTo(arr))
	{
		MemFreeArr(arr);
		this->methods = nullptr;
	}
	if (this->attrs.SetTo(arr))
	{
		MemFreeArr(arr);
		this->attrs = nullptr;
	}
}

IO::ParserType IO::Java::JavaClass::GetParserType() const
{
	return IO::ParserType::JavaClass;
}

UInt16 IO::Java::JavaClass::GetAccessFlags() const
{
	return this->accessFlags;
}

UnsafeArrayOpt<UInt8> IO::Java::JavaClass::GetConst(UInt16 index) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	if (index == 0 || index >= this->constPoolCnt || !this->constPool.SetTo(constPool))
	{
		return nullptr;
	}
	return constPool[index];
}

UnsafeArrayOpt<UInt8> IO::Java::JavaClass::GetConstUTF8(UInt16 index, OutParam<UIntOS> len) const
{
	UnsafeArray<UInt8> ptr;
	if (!this->GetConst(index).SetTo(ptr) || ptr[0] != 1)
	{
		return nullptr;
	}
	len.Set(ReadMUInt16(&ptr[1]));
	return &ptr[3];
}

UnsafeArrayOpt<UTF8Char> IO::Java::JavaClass::GetConstUTF8(UnsafeArray<UTF8Char> sbuff, UInt16 index) const
{
	UnsafeArray<UInt8> ptr;
	if (!this->GetConst(index).SetTo(ptr) || ptr[0] != 1)
	{
		return nullptr;
	}
	UInt16 strLen = ReadMUInt16(&ptr[1]);
	return Text::StrConcatC(sbuff, &ptr[3], strLen);
}

UnsafeArrayOpt<UTF8Char> IO::Java::JavaClass::GetSignature(UnsafeArray<UTF8Char> sbuff) const
{
	UnsafeArray<UTF8Char> sptr;
	if (this->signatureIndex == 0 || !this->GetConstUTF8(sbuff, this->signatureIndex).SetTo(sptr))
	{
		return nullptr;
	}
	return sptr;
}

UnsafeArrayOpt<UInt8> IO::Java::JavaClass::GetAnnotations(OutParam<UInt32> len) const
{
	UnsafeArray<UnsafeArray<UInt8>> attrs;
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	if (this->attrs.SetTo(attrs))
	{
		UIntOS i = 0;
		while (i < this->attrCnt)
		{
			UnsafeArray<UInt8> attr = attrs[i];
			UInt32 l = ReadMUInt32(&attr[2]);
			UInt16 nameIndex = ReadMUInt16(&attr[0]);
			if (this->GetConstUTF8(sbuff, nameIndex).SetTo(sptr))
			{
				if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("RuntimeVisibleAnnotations")))
				{
					len.Set(l);
					return &attr[6];
				}
			}
			i++;
		}
	}
	return nullptr;
}

UIntOS IO::Java::JavaClass::GetMethodCount() const
{
	return this->methodCnt;
}

UnsafeArrayOpt<UInt8> IO::Java::JavaClass::GetMethod(UIntOS index) const
{
	UnsafeArray<UnsafeArray<UInt8>> methods;
	if (index >= this->methodCnt || !this->methods.SetTo(methods))
	{
		return nullptr;
	}
	return methods[index];
}

Bool IO::Java::JavaClass::GetClassNameFull(NN<Text::StringBuilderUTF8> sb) const
{
	return ClassNameString(this->thisClass, sb);
}

Bool IO::Java::JavaClass::GetSuperClass(NN<Text::StringBuilderUTF8> sb) const
{
	return ClassNameString(this->superClass, sb);
}

Bool IO::Java::JavaClass::FileStructDetail(NN<Text::StringBuilderUTF8> sb) const
{
	UnsafeArray<UInt8> fileBuff;
	if (this->fileBuff.SetTo(fileBuff))
	{
		sb->AppendC(UTF8STRC("Version = "));
		sb->AppendU16(ReadMUInt16(&fileBuff[6]));
		sb->AppendUTF8Char('.');
		sb->AppendU16(ReadMUInt16(&fileBuff[4]));
		sb->AppendC(UTF8STRC("\r\n"));
	}
	sb->AppendC(UTF8STRC("constant_pool_count = "));
	sb->AppendUIntOS(this->constPoolCnt);
	sb->AppendC(UTF8STRC("\r\n"));
	UIntOS i;
	UInt16 j;
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> constPoolVal;
	if (this->constPool.SetTo(constPool))
	{
		i = 1;
		while (i < this->constPoolCnt)
		{
			UInt16 strLen;
			sb->AppendC(UTF8STRC("Const "));
			sb->AppendUIntOS(i);
			sb->AppendC(UTF8STRC(": "));
			if (!constPool[i].SetTo(constPoolVal))
			{
				sb->AppendC(UTF8STRC("unusable"));
			}
			else
			{
				switch (constPoolVal[0])
				{
				case 1: //CONSTANT_Utf8
					strLen = ReadMUInt16(&constPoolVal[1]);
					sb->AppendC(UTF8STRC("UTF8 = "));
					sb->AppendC(&constPoolVal[3], strLen);
					break;
				case 3: //CONSTANT_Integer
					sb->AppendC(UTF8STRC("Integer, value = "));
					sb->AppendI32(ReadMInt32(&constPoolVal[1]));
					break;
				case 4: //CONSTANT_Float
					sb->AppendC(UTF8STRC("Float, value = "));
					Text::SBAppendF32(sb, ReadMFloat(&constPoolVal[1]));
					break;
				case 5: //CONSTANT_Long
					sb->AppendC(UTF8STRC("Long, value = "));
					sb->AppendI64(ReadMInt64(&constPoolVal[1]));
					break;
				case 6: //CONSTANT_Float
					sb->AppendC(UTF8STRC("Double, value = "));
					Text::SBAppendF64(sb, ReadMDouble(&constPoolVal[1]));
					break;
				case 7: //CONSTANT_Class
					sb->AppendC(UTF8STRC("Class, Name index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[1]));
					break;
				case 8: //CONSTANT_String
					sb->AppendC(UTF8STRC("String, String index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[1]));
					break;
				case 9: //CONSTANT_Fieldref
					sb->AppendC(UTF8STRC("Fieldref, Class index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[1]));
					sb->AppendC(UTF8STRC(", Name and type index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[3]));
					break;
				case 10: //CONSTANT_Methodref
					sb->AppendC(UTF8STRC("Methodref, Class index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[1]));
					sb->AppendC(UTF8STRC(", Name and type index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[3]));
					break;
				case 11: //CONSTANT_InterfaceMethodref
					sb->AppendC(UTF8STRC("InterfaceMethodref, Class index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[1]));
					sb->AppendC(UTF8STRC(", Name and type index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[3]));
					break;
				case 12: //CONSTANT_NameAndType
					sb->AppendC(UTF8STRC("NameAndType, Name index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[1]));
					sb->AppendC(UTF8STRC(", Descriptor index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[3]));
					break;
				case 15: //CONSTANT_MethodHandle
					sb->AppendC(UTF8STRC("MethodHandle, Ref Kind = "));
					sb->AppendU16(constPoolVal[1]);
					sb->AppendC(UTF8STRC(", Ref index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[2]));
					break;
				case 16: //CONSTANT_MethodType
					sb->AppendC(UTF8STRC("MethodType, Descriptor index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[1]));
					break;
				case 18: //CONSTANT_InvokeDynamic
					sb->AppendC(UTF8STRC("InvokeDynamic, bootstrap method attr index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[1]));
					sb->AppendC(UTF8STRC(", Name and Type index = "));
					sb->AppendU16(ReadMUInt16(&constPoolVal[3]));
					break;
				}
			}
			sb->AppendC(UTF8STRC("\r\n"));
			i++;
		}
	}

	sb->AppendC(UTF8STRC("Access Flags = "));
	JavaUtil::AccessFlags(sb, this->accessFlags);
	sb->AppendC(UTF8STRC("\r\n"));
	sb->AppendC(UTF8STRC("this_class = "));
	sb->AppendU16(this->thisClass);
	this->DetailClassName(this->thisClass, sb);
	sb->AppendC(UTF8STRC("\r\n"));
	sb->AppendC(UTF8STRC("super_class = "));
	sb->AppendU16(this->superClass);
	this->DetailClassName(this->superClass, sb);
	sb->AppendC(UTF8STRC("\r\n"));
	sb->AppendC(UTF8STRC("interfaces_count = "));
	sb->AppendUIntOS(this->interfaceCnt);
	sb->AppendC(UTF8STRC("\r\n"));
	i = 0;
	while (i < this->interfaceCnt)
	{
		sb->AppendC(UTF8STRC("interfaces["));
		sb->AppendUIntOS(i);
		sb->AppendC(UTF8STRC("] = "));
		sb->AppendU16(ReadMUInt16(&this->interfaces[i * 2]));
		sb->AppendC(UTF8STRC("\r\n"));
		i++;
	}
	sb->AppendC(UTF8STRC("fields_count = "));
	sb->AppendUIntOS(this->fieldsCnt);
	sb->AppendC(UTF8STRC("\r\n"));
	UnsafeArray<UnsafeArray<UInt8>> fields;
	if (this->fields.SetTo(fields))
	{
		i = 0;
		while (i < this->fieldsCnt)
		{
			sb->AppendC(UTF8STRC("Field "));
			sb->AppendUIntOS(i);
			sb->AppendC(UTF8STRC(" Access Flags = "));
			JavaUtil::AccessFlags(sb, ReadMUInt16(&fields[i][0]));
			sb->AppendC(UTF8STRC("\r\n"));
			sb->AppendC(UTF8STRC("Field "));
			sb->AppendUIntOS(i);
			sb->AppendC(UTF8STRC(" name index = "));
			sb->AppendU16(ReadMUInt16(&fields[i][2]));
			sb->AppendC(UTF8STRC("\r\n"));
			sb->AppendC(UTF8STRC("Field "));
			sb->AppendUIntOS(i);
			sb->AppendC(UTF8STRC(" descriptor index = "));
			sb->AppendU16(ReadMUInt16(&fields[i][4]));
			sb->AppendC(UTF8STRC("\r\n"));
			UInt16 attributes_count = ReadMUInt16(&fields[i][6]);
			sb->AppendC(UTF8STRC("Field "));
			sb->AppendUIntOS(i);
			sb->AppendC(UTF8STRC(" attributes count = "));
			sb->AppendU16(attributes_count);
			sb->AppendC(UTF8STRC("\r\n"));
			UnsafeArray<const UInt8> attr = &fields[i][8];
			j = 0;
			while (j < attributes_count)
			{
				attr = this->DetailAttribute(attr, 1, sb);
				j++;
			}
			i++;
		}
	}
	sb->AppendC(UTF8STRC("methods_count = "));
	sb->AppendUIntOS(this->methodCnt);
	sb->AppendC(UTF8STRC("\r\n"));
	UnsafeArray<UnsafeArray<UInt8>> methods;
	if (this->methods.SetTo(methods))
	{
		i = 0;
		while (i < this->methodCnt)
		{
			MethodInfo method;
			this->MethodParse(method, methods[i]);
			sb->AppendC(UTF8STRC("Method "));
			sb->AppendUIntOS(i);
			sb->AppendC(UTF8STRC(" Access Flags = "));
			JavaUtil::AccessFlags(sb, accessFlags);
			sb->AppendC(UTF8STRC("\r\n"));
			sb->AppendC(UTF8STRC("Method "));
			sb->AppendUIntOS(i);
			sb->AppendC(UTF8STRC(" name index = "));
			sb->AppendU16(ReadMUInt16(&methods[i][2]));
			sb->AppendC(UTF8STRC("\r\n"));
			sb->AppendC(UTF8STRC("Method "));
			sb->AppendUIntOS(i);
			sb->AppendC(UTF8STRC(" descriptor index = "));
			sb->AppendU16(ReadMUInt16(&methods[i][4]));
			this->DetailNameType(ReadMUInt16(&methods[i][2]), ReadMUInt16(&methods[i][4]), this->thisClass, (const UTF8Char*)" ", sb, nullptr, &method, nullptr, nullptr);
			sb->AppendC(UTF8STRC("\r\n"));
			UInt16 attributes_count = ReadMUInt16(&methods[i][6]);
			sb->AppendC(UTF8STRC("Method "));
			sb->AppendUIntOS(i);
			sb->AppendC(UTF8STRC(" attributes count = "));
			sb->AppendU16(attributes_count);
			sb->AppendC(UTF8STRC("\r\n"));
			UnsafeArray<const UInt8> attr = &methods[i][8];
			j = 0;
			while (j < attributes_count)
			{
				attr = this->DetailAttribute(attr, 1, sb);
				j++;
			}
			this->MethodFree(method);
			i++;
		}
	}

	sb->AppendC(UTF8STRC("attributes_count = "));
	sb->AppendUIntOS(this->attrCnt);
	sb->AppendC(UTF8STRC("\r\n"));
	UnsafeArray<UnsafeArray<UInt8>> attrs;
	if (this->attrs.SetTo(attrs))
	{
		i = 0;
		while (i < this->attrCnt)
		{
			this->DetailAttribute(attrs[i], 1, sb);
			i++;
		}
	}
	return true;
}

UIntOS IO::Java::JavaClass::FieldsGetCount() const
{
	return this->fieldsCnt;
}

Bool IO::Java::JavaClass::FieldsGetDecl(UIntOS index, NN<Text::StringBuilderUTF8> sb) const
{
	if (index >= this->fieldsCnt)
	{
		return false;
	}
	this->AppendCodeField(sb, index, nullptr, nullptr, nullptr);
	return true;
}

UIntOS IO::Java::JavaClass::MethodsGetCount() const
{
	return this->methodCnt;
}

Bool IO::Java::JavaClass::MethodsGetDecl(UIntOS index, NN<Text::StringBuilderUTF8> sb) const
{
	UnsafeArray<UnsafeArray<UInt8>> methods;
	if (index >= this->methodCnt || !this->methods.SetTo(methods))
	{
		return false;
	}

	MethodInfo method;
	this->MethodParse(method, methods[index]);
	if (method.accessFlags & 1)
	{
		sb->AppendC(UTF8STRC("public "));
	}
	if (method.accessFlags & 2)
	{
		sb->AppendC(UTF8STRC("private "));
	}
	if (method.accessFlags & 4)
	{
		sb->AppendC(UTF8STRC("protected "));
	}
	if (method.accessFlags & 8)
	{
		sb->AppendC(UTF8STRC("static "));
	}
	if (method.accessFlags & 0x10)
	{
		sb->AppendC(UTF8STRC("final "));
	}
	if (method.accessFlags & 0x20)
	{
		sb->AppendC(UTF8STRC("synchronized "));
	}
	if (method.accessFlags & 0x100)
	{
		sb->AppendC(UTF8STRC("native "));
	}
	if (method.accessFlags & 0x400)
	{
		sb->AppendC(UTF8STRC("abstract "));
	}
	if (method.signatureIndex != 0)
	{
		this->DetailNameType(method.nameIndex, method.signatureIndex, thisClass, nullptr, sb, nullptr, &method, nullptr, nullptr);
	}
	else
	{
		this->DetailNameType(method.nameIndex, method.descriptorIndex, thisClass, nullptr, sb, nullptr, &method, nullptr, nullptr);
	}
	this->MethodFree(method);
	return true;
}

Bool IO::Java::JavaClass::MethodsGetDetail(UIntOS index, UIntOS lev, Bool disasm, NN<Text::StringBuilderUTF8> sb) const
{
	if (index >= this->methodCnt)
	{
		return false;
	}
	this->AppendCodeMethod(sb, index, lev, disasm, disasm, nullptr, nullptr);
	return true;
}

void IO::Java::JavaClass::DecompileFile(NN<Text::StringBuilderUTF8> sb)
{
	Text::StringBuilderUTF8 sbTmp;
	if (!this->GetClassNameFull(sbTmp))
	{
		return;
	}
	UnsafeArrayOpt<const UTF8Char> packageName = nullptr;
	Data::ArrayListStringNN importList;
	UIntOS i = sbTmp.LastIndexOf('.');
	UIntOS j;
	if (i != INVALID_INDEX)
	{
		sb->AppendC(UTF8STRC("package "));
		sb->AppendC(sbTmp.ToString(), i);
		sb->AppendC(UTF8STRC(";\r\n"));
		packageName = Text::StrCopyNewC(sbTmp.ToString(), i).Ptr();
	}
	sb->AppendC(UTF8STRC("\r\n"));

	Text::StringBuilderUTF8 sbClass;
	this->AppendCodeClassContent(sbClass, 0, sbTmp.ToString() + i + 1, importList, packageName);

	if (importList.GetCount() > 0)
	{
		i = 0;
		j = importList.GetCount();
		while (i < j)
		{
			sb->AppendC(UTF8STRC("import "));
			sb->Append(importList.GetItemNoCheck(i));
			sb->AppendC(UTF8STRC(";\r\n"));
			i++;
		}
		sb->AppendC(UTF8STRC("\r\n"));
	}
	sb->AppendC(sbClass.ToString(), sbClass.GetLength());

	importList.FreeAll();
	SDEL_TEXT(packageName);
}

IO::Java::JavaClass::EndType IO::Java::JavaClass::DecompileCode(UnsafeArray<const UInt8> codePtr, UnsafeArray<const UInt8> codeEnd, NN<IO::Java::JavaClass::DecompileEnv> env, UIntOS lev, NN<Text::StringBuilderUTF8> sb) const
{
	Text::StringBuilderUTF8 sbTmp;
	Text::StringBuilderUTF8 sbTmp2;
	Text::StringBuilderUTF8 sbTmp3;
	UInt16 classIndex;
	UInt16 val;
	UTF8Char sbuff[512];
	UnsafeArray<UTF8Char> sptr;
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> constPoolVal;
	NN<Text::String> s;
	UTF8Char typeBuff[128];
	while (codePtr < codeEnd)
	{
		if (env->stacks->GetCount() != env->stackTypes->GetCount())
		{
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("// stack and type count mismatch: "));
			sb->AppendUIntOS(env->stacks->GetCount());
			sb->AppendC(UTF8STRC(" vs "));
			sb->AppendUIntOS(env->stackTypes->GetCount());
			sb->AppendC(UTF8STRC(", next code = "));
			sb->AppendHex8(codePtr[0]);
			sb->AppendC(UTF8STRC("\r\n"));
			return EndType::Error;
		}
#ifdef VERBOSE
		sb->Append(CSTR("// "));
		sb->AppendHex8(codePtr[0]);
		sb->Append(CSTR(": stacks: "));
		{
			UIntOS i = 0;
			UIntOS j = env->stacks->GetCount();
			while (i < j)
			{
				if (i > 0)
				{
					sb->Append(CSTR(" | "));
				}
				sb->Append(env->stackTypes->GetItemNoCheck(i));
				sb->AppendUTF8Char(' ');
				sb->Append(env->stacks->GetItemNoCheck(i));
				i++;
			}
		}
		sb->Append(CSTR("\r\n"));
#endif		
		UIntOS codeOfst = (UIntOS)(codePtr - env->codeStart);
		UIntOS codeEndOfst = (UIntOS)(codeEnd - env->codeStart);
		UIntOS blockIdx = 0;
		UIntOS blockCnt = env->decompiledExHdlrBlocks.GetCount();
		Bool skippedHandlerBlock = false;
		while (blockIdx < blockCnt)
		{
			UInt32 blockKey = env->decompiledExHdlrBlocks.GetItem(blockIdx);
			if ((blockKey >> 16) == codeOfst)
			{
				UIntOS blockEnd = blockKey & 0xFFFF;
				if (blockEnd > codeEndOfst)
				{
					blockEnd = codeEndOfst;
				}
				codePtr = env->codeStart + blockEnd;
				skippedHandlerBlock = true;
				break;
			}
			blockIdx++;
		}
		if (skippedHandlerBlock)
		{
			continue;
		}
		if (codePtr >= codeEnd)
		{
			env->endPtr = codePtr;
			return EndType::CodeEnd;
		}
		UInt16 exEndPC = 0;
		Bool hasExRange = false;
		UIntOS exIdx = 0;
		UIntOS exCnt = env->method->exHdlrList.GetCount();
		while (exIdx < exCnt)
		{
			NN<ExceptionHdlrInfo> exHdlr = env->method->exHdlrList.GetItemNoCheck(exIdx);
			if (exHdlr->startPC == codeOfst && exHdlr->endPC > codeOfst && exHdlr->endPC <= codeEndOfst)
			{
				UInt32 rangeKey = ((UInt32)exHdlr->startPC << 16) | exHdlr->endPC;
				UIntOS activeIdx = 0;
				UIntOS activeCnt = env->activeExHdlrRanges.GetCount();
				Bool active = false;
				while (activeIdx < activeCnt)
				{
					if (env->activeExHdlrRanges.GetItem(activeIdx) == rangeKey)
					{
						active = true;
						break;
					}
					activeIdx++;
				}
				if (!active && (!hasExRange || exHdlr->endPC > exEndPC))
				{
					exEndPC = exHdlr->endPC;
					hasExRange = true;
				}
			}
			exIdx++;
		}
		if (hasExRange)
		{
			UInt32 rangeKey = ((UInt32)codeOfst << 16) | exEndPC;
			UIntOS stackCnt = env->stacks->GetCount();
			UnsafeArray<const UInt8> tryEnd = env->codeStart + exEndPC;
			Text::StringBuilderUTF8 tryBody;
			env->activeExHdlrRanges.Add(rangeKey);
			EndType tryEt = this->DecompileCode(codePtr, tryEnd, env, lev + 1, tryBody);
			env->activeExHdlrRanges.RemoveAt(env->activeExHdlrRanges.GetCount() - 1);
			if (tryEt == EndType::Error)
			{
				sb->AppendC(tryBody.ToString(), tryBody.GetLength());
				return tryEt;
			}
			if (env->stacks->GetCount() != env->stackTypes->GetCount() || env->stacks->GetCount() < stackCnt || env->stackTypes->GetCount() < stackCnt)
			{
				sb->AppendC(tryBody.ToString(), tryBody.GetLength());
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// Exception handler stack mismatch\r\n"));
				return EndType::Error;
			}
			while (env->stacks->GetCount() > stackCnt)
			{
				env->stacks->RemoveAndReleaseLast();
			}
			while (env->stackTypes->GetCount() > stackCnt)
			{
				env->stackTypes->RemoveAndReleaseLast();
			}
			if (env->stacks->GetCount() != stackCnt || env->stackTypes->GetCount() != stackCnt)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// Exception handler stack mismatch\r\n"));
				return EndType::Error;
			}

			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("try\r\n"));
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("{\r\n"));
			sb->AppendC(tryBody.ToString(), tryBody.GetLength());
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("}\r\n"));

			UnsafeArray<const UInt8> tryResumePtr = env->endPtr;
			UIntOS hdlrIdx = 0;
			while (hdlrIdx < exCnt)
			{
				NN<ExceptionHdlrInfo> exHdlr = env->method->exHdlrList.GetItemNoCheck(hdlrIdx);
				if (exHdlr->startPC == codeOfst && exHdlr->endPC == exEndPC)
				{
					Bool handlerSeen = false;
					UIntOS checkIdx = 0;
					while (checkIdx < hdlrIdx)
					{
						NN<ExceptionHdlrInfo> prevHdlr = env->method->exHdlrList.GetItemNoCheck(checkIdx);
						if (prevHdlr->startPC == codeOfst && prevHdlr->endPC == exEndPC && prevHdlr->handlerPC == exHdlr->handlerPC)
						{
							handlerSeen = true;
							break;
						}
						checkIdx++;
					}
					if (!handlerSeen)
					{
						UInt16 handlerPC = exHdlr->handlerPC;
						if (handlerPC >= env->method->codeLen)
						{
							AppendIndent(sb, lev);
							sb->AppendC(UTF8STRC("// Exception handler offset out of range\r\n"));
							return EndType::Error;
						}
						UInt16 handlerEndPC = (UInt16)env->method->codeLen;
						UIntOS nextIdx = 0;
						while (nextIdx < exCnt)
						{
							NN<ExceptionHdlrInfo> nextHdlr = env->method->exHdlrList.GetItemNoCheck(nextIdx);
							if (nextHdlr->handlerPC > handlerPC && nextHdlr->handlerPC < handlerEndPC)
							{
								handlerEndPC = nextHdlr->handlerPC;
							}
							nextIdx++;
						}

						UInt16 catchLocal = 0;
						UIntOS storeLen = 0;
						UnsafeArray<const UInt8> handlerStart = env->codeStart + handlerPC;
						if (handlerPC + 1 < handlerEndPC && handlerStart[0] == 0x3A)
						{
							catchLocal = handlerStart[1];
							storeLen = 2;
						}
						else if (handlerStart[0] >= 0x4B && handlerStart[0] <= 0x4E)
						{
							catchLocal = (UInt16)(handlerStart[0] - 0x4B);
							storeLen = 1;
						}

						UTF8Char catchVar[256];
						UnsafeArray<UTF8Char> catchVarEnd;
						if (storeLen > 0)
						{
							catchVarEnd = this->GetLVName(catchVar, catchLocal, env->method, handlerPC + storeLen);
						}
						else
						{
							catchVarEnd = Text::StrConcatC(catchVar, UTF8STRC("exception"));
						}

						AppendIndent(sb, lev);
						sb->AppendC(UTF8STRC("catch ("));
						Text::StringBuilderUTF8 catchTypes;
						Bool firstCatchType = true;
						UIntOS typeIdx = 0;
						while (typeIdx < exCnt)
						{
							NN<ExceptionHdlrInfo> typeHdlr = env->method->exHdlrList.GetItemNoCheck(typeIdx);
							if (typeHdlr->startPC == codeOfst && typeHdlr->endPC == exEndPC && typeHdlr->handlerPC == handlerPC)
							{
								Bool typeSeen = false;
								UIntOS prevIdx = 0;
								while (prevIdx < typeIdx)
								{
									NN<ExceptionHdlrInfo> prevHdlr = env->method->exHdlrList.GetItemNoCheck(prevIdx);
									if (prevHdlr->startPC == codeOfst && prevHdlr->endPC == exEndPC && prevHdlr->handlerPC == handlerPC && prevHdlr->catchType == typeHdlr->catchType)
									{
										typeSeen = true;
										break;
									}
									prevIdx++;
								}
								if (!typeSeen)
								{
									Text::StringBuilderUTF8 catchType;
									if (typeHdlr->catchType == 0)
									{
										catchType.AppendC(UTF8STRC("java.lang.Throwable"));
									}
									else if (!this->ClassNameString(typeHdlr->catchType, catchType))
									{
										AppendIndent(sb, lev);
										sb->AppendC(UTF8STRC("// Invalid exception type in exception table\r\n"));
										return EndType::Error;
									}
									if (!firstCatchType)
									{
										catchTypes.AppendC(UTF8STRC(" | "));
									}
									this->AppendCodeClassName(catchTypes, catchType.ToString(), env->importList, env->packageName);
									firstCatchType = false;
								}
							}
							typeIdx++;
						}
						sb->AppendC(catchTypes.ToString(), catchTypes.GetLength());
						sb->AppendUTF8Char(' ');
						sb->AppendC(catchVar, (UIntOS)(catchVarEnd - catchVar));
						sb->AppendC(UTF8STRC(")\r\n"));
						AppendIndent(sb, lev);
						sb->AppendC(UTF8STRC("{\r\n"));

						Optional<Text::String> oldLocalType = nullptr;
						if (storeLen > 0 && catchLocal < env->method->maxLocals)
						{
							oldLocalType = env->localTypes[catchLocal];
							Text::StringBuilderUTF8 localType;
							UnsafeArray<UTF8Char> localTypeEnd = this->GetLVType(catchVar, catchLocal, env->method, handlerPC + storeLen, env->importList, env->packageName);
							if (localTypeEnd == catchVar)
							{
								typeIdx = 0;
								while (typeIdx < exCnt)
								{
									NN<ExceptionHdlrInfo> typeHdlr = env->method->exHdlrList.GetItemNoCheck(typeIdx);
									if (typeHdlr->startPC == codeOfst && typeHdlr->endPC == exEndPC && typeHdlr->handlerPC == handlerPC)
									{
										if (typeHdlr->catchType == 0)
										{
											localType.AppendC(UTF8STRC("java.lang.Throwable"));
										}
										else
										{
											this->ClassNameString(typeHdlr->catchType, localType);
										}
										break;
									}
									typeIdx++;
								}
							}
							else
							{
								localType.AppendC(catchVar, (UIntOS)(localTypeEnd - catchVar));
							}
							env->localTypes[catchLocal] = Text::String::New(localType.ToString(), localType.GetLength()).Ptr();
						}
						else
						{
							env->stacks->Add(Text::String::NewP(catchVar, catchVarEnd));
							env->stackTypes->Add(Text::String::New(UTF8STRC("java.lang.Throwable")));
						}

						Text::StringBuilderUTF8 catchBody;
						EndType catchEt = this->DecompileCode(handlerStart + storeLen, env->codeStart + handlerEndPC, env, lev + 1, catchBody);
						sb->AppendC(catchBody.ToString(), catchBody.GetLength());
						AppendIndent(sb, lev);
						sb->AppendC(UTF8STRC("}\r\n"));
						Bool stackMismatch = env->stacks->GetCount() != env->stackTypes->GetCount() || env->stacks->GetCount() < stackCnt || env->stackTypes->GetCount() < stackCnt;
						if (storeLen > 0 && catchLocal < env->method->maxLocals)
						{
							if (env->localTypes[catchLocal].SetTo(s))
							{
								s->Release();
							}
							env->localTypes[catchLocal] = oldLocalType;
						}
						while (env->stacks->GetCount() > stackCnt)
						{
							env->stacks->RemoveAndReleaseLast();
						}
						while (env->stackTypes->GetCount() > stackCnt)
						{
							env->stackTypes->RemoveAndReleaseLast();
						}
						if (catchEt == EndType::Error || stackMismatch || env->stacks->GetCount() != stackCnt || env->stackTypes->GetCount() != stackCnt)
						{
							if (catchEt != EndType::Error)
							{
								AppendIndent(sb, lev);
								sb->AppendC(UTF8STRC("// Exception handler stack mismatch\r\n"));
							}
							return EndType::Error;
						}
						env->decompiledExHdlrBlocks.Add(((UInt32)handlerPC << 16) | handlerEndPC);
					}
				}
				hdlrIdx++;
			}

			if (tryEt == EndType::Goto)
			{
				if (tryResumePtr <= codePtr || tryResumePtr > codeEnd)
				{
					env->endPtr = tryResumePtr;
					return EndType::Goto;
				}
				codePtr = tryResumePtr;
			}
			else if (tryEt == EndType::Return || tryEt == EndType::Throw)
			{
				env->endPtr = tryResumePtr;
				return tryEt;
			}
			else
			{
				codePtr = tryEnd;
			}
			continue;
		}
		switch (codePtr[0])
		{
		case 0x00: //nop
			codePtr++;
			break;
		case 0x01: //aconst_null
			env->stacks->Add(Text::String::New(UTF8STRC("null")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("Object")));
			codePtr++;
			break;
		case 0x02: //iconst_m1
			env->stacks->Add(Text::String::New(UTF8STRC("-1")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
			codePtr++;
			break;
		case 0x03: //iconst_0
			env->stacks->Add(Text::String::New(UTF8STRC("0")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
			codePtr++;
			break;
		case 0x04: //iconst_1
			env->stacks->Add(Text::String::New(UTF8STRC("1")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
			codePtr++;
			break;
		case 0x05: //iconst_2
			env->stacks->Add(Text::String::New(UTF8STRC("2")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
			codePtr++;
			break;
		case 0x06: //iconst_3
			env->stacks->Add(Text::String::New(UTF8STRC("3")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
			codePtr++;
			break;
		case 0x07: //iconst_4
			env->stacks->Add(Text::String::New(UTF8STRC("4")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
			codePtr++;
			break;
		case 0x08: //iconst_5
			env->stacks->Add(Text::String::New(UTF8STRC("5")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
			codePtr++;
			break;
		case 0x09: //lconst_0
			env->stacks->Add(Text::String::New(UTF8STRC("0")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("long")));
			codePtr++;
			break;
		case 0x0A: //lconst_1
			env->stacks->Add(Text::String::New(UTF8STRC("1")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("long")));
			codePtr++;
			break;
		case 0x0B: //fconst_0
			env->stacks->Add(Text::String::New(UTF8STRC("0.0f")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("float")));
			codePtr++;
			break;
		case 0x0C: //fconst_1
			env->stacks->Add(Text::String::New(UTF8STRC("1.0f")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("float")));
			codePtr++;
			break;
		case 0x0D: //fconst_2
			env->stacks->Add(Text::String::New(UTF8STRC("2.0f")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("float")));
			codePtr++;
			break;
		case 0x0E: //dconst_0
			env->stacks->Add(Text::String::New(UTF8STRC("0.0")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("double")));
			codePtr++;
			break;
		case 0x0F: //dconst_1
			env->stacks->Add(Text::String::New(UTF8STRC("1.0")));
			env->stackTypes->Add(Text::String::New(UTF8STRC("double")));
			codePtr++;
			break;
		case 0x10: //bipush
			sbTmp.ClearStr();
			sbTmp.AppendU16(codePtr[1]);
			env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
			codePtr += 2;
			break;
		case 0x11: //sipush
			sbTmp.ClearStr();
			sbTmp.AppendI16(ReadMInt16(&codePtr[1]));
			env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
			codePtr += 3;
			break;
		case 0x12: //ldc
			this->DecompileLDC(codePtr[1], env);
			codePtr += 2;
			break;
		case 0x13: //ldc_w
			this->DecompileLDC(ReadMUInt16(&codePtr[1]), env);
			codePtr += 3;
			break;
		case 0x14: //ldc2_w
			this->DecompileLDC(ReadMUInt16(&codePtr[1]), env);
			codePtr += 3;
			break;
		case 0x15: //iload
			sptr = this->GetLVName(sbuff, codePtr[1], env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			env->stackTypes->Add(Text::String::OrEmpty(env->localTypes[codePtr[1]])->Clone());
			codePtr += 2;
			break;
		case 0x16: //lload
			sptr = this->GetLVName(sbuff, codePtr[1], env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			env->stackTypes->Add(Text::String::OrEmpty(env->localTypes[codePtr[1]])->Clone());
			codePtr += 2;
			break;
		case 0x17: //fload
			sptr = this->GetLVName(sbuff, codePtr[1], env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			env->stackTypes->Add(Text::String::OrEmpty(env->localTypes[codePtr[1]])->Clone());
			codePtr += 2;
			break;
		case 0x18: //dload
			sptr = this->GetLVName(sbuff, codePtr[1], env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			env->stackTypes->Add(Text::String::OrEmpty(env->localTypes[codePtr[1]])->Clone());
			codePtr += 2;
			break;
		case 0x19: //aload
			sptr = this->GetLVName(sbuff, codePtr[1], env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			env->stackTypes->Add(Text::String::OrEmpty(env->localTypes[codePtr[1]])->Clone());
			codePtr += 2;
			break;
		case 0x1A: //iload_0
			if ((env->method->accessFlags & 8) != 0)
			{
				sptr = this->GetLVName(sbuff, 0, env->method, (UIntOS)(codePtr - env->codeStart));
				env->stacks->Add(Text::String::NewP(sbuff, sptr));
			}
			else
			{
				env->stacks->Add(Text::String::New(UTF8STRC("this")));
			}
			sptr = this->GetLVType(sbuff, 0, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x1B: //iload_1
			sptr = this->GetLVName(sbuff, 1, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 1, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x1C: //iload_2
			sptr = this->GetLVName(sbuff, 2, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 2, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x1D: //iload_3
			sptr = this->GetLVName(sbuff, 3, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 3, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x1E: //lload_0
			if ((env->method->accessFlags & 8) != 0)
			{
				sptr = this->GetLVName(sbuff, 0, env->method, (UIntOS)(codePtr - env->codeStart));
				env->stacks->Add(Text::String::NewP(sbuff, sptr));
			}
			else
			{
				env->stacks->Add(Text::String::New(UTF8STRC("this")));
			}
			sptr = this->GetLVType(sbuff, 0, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x1F: //lload_1
			sptr = this->GetLVName(sbuff, 1, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 1, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x20: //lload_2
			sptr = this->GetLVName(sbuff, 2, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 2, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x21: //lload_3
			sptr = this->GetLVName(sbuff, 3, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 3, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x22: //fload_0
			if ((env->method->accessFlags & 8) != 0)
			{
				sptr = this->GetLVName(sbuff, 0, env->method, (UIntOS)(codePtr - env->codeStart));
				env->stacks->Add(Text::String::NewP(sbuff, sptr));
			}
			else
			{
				env->stacks->Add(Text::String::New(UTF8STRC("this")));
			}
			sptr = this->GetLVType(sbuff, 0, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x23: //fload_1
			sptr = this->GetLVName(sbuff, 1, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 1, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x24: //fload_2
			sptr = this->GetLVName(sbuff, 2, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 2, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x25: //fload_3
			sptr = this->GetLVName(sbuff, 3, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 3, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x26: //dload_0
			if ((env->method->accessFlags & 8) != 0)
			{
				sptr = this->GetLVName(sbuff, 0, env->method, (UIntOS)(codePtr - env->codeStart));
				env->stacks->Add(Text::String::NewP(sbuff, sptr));
			}
			else
			{
				env->stacks->Add(Text::String::New(UTF8STRC("this")));
			}
			sptr = this->GetLVType(sbuff, 0, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x27: //dload_1
			sptr = this->GetLVName(sbuff, 1, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 1, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x28: //dload_2
			sptr = this->GetLVName(sbuff, 2, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 2, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x29: //dload_3
			sptr = this->GetLVName(sbuff, 3, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 3, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x2A: //aload_0
			if ((env->method->accessFlags & 8) != 0)
			{
				sptr = this->GetLVName(sbuff, 0, env->method, (UIntOS)(codePtr - env->codeStart));
				env->stacks->Add(Text::String::NewP(sbuff, sptr));
			}
			else
			{
				env->stacks->Add(Text::String::New(UTF8STRC("this")));
			}
			sptr = this->GetLVType(sbuff, 0, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x2B: //aload_1
			sptr = this->GetLVName(sbuff, 1, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 1, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x2C: //aload_2
			sptr = this->GetLVName(sbuff, 2, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 2, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x2D: //aload_3
			sptr = this->GetLVName(sbuff, 3, env->method, (UIntOS)(codePtr - env->codeStart));
			env->stacks->Add(Text::String::NewP(sbuff, sptr));
			sptr = this->GetLVType(sbuff, 3, env->method, (UIntOS)(codePtr - env->codeStart), env->importList, env->packageName);
			env->stackTypes->Add(Text::String::NewP(sbuff, sptr));
			codePtr++;
			break;
		case 0x2E: //iaload
			if (env->stacks->GetCount() < 2)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// iaload stack invalid: count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			sbTmp.ClearStr();
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 2));
			sbTmp.AppendUTF8Char('[');
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sbTmp.AppendUTF8Char(']');
			env->stacks->RemoveAndReleaseLast();
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
			codePtr++;
			break;
		case 0x2F: //laload
			if (env->stacks->GetCount() < 2)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// laload stack invalid: count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			sbTmp.ClearStr();
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 2));
			sbTmp.AppendUTF8Char('[');
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sbTmp.AppendUTF8Char(']');
			env->stacks->RemoveAndReleaseLast();
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			env->stackTypes->Add(Text::String::New(UTF8STRC("long")));
			codePtr++;
			break;
		case 0x30: //faload
			if (env->stacks->GetCount() < 2)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// faload stack invalid: count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			sbTmp.ClearStr();
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 2));
			sbTmp.AppendUTF8Char('[');
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sbTmp.AppendUTF8Char(']');
			env->stacks->RemoveAndReleaseLast();
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			env->stackTypes->Add(Text::String::New(UTF8STRC("float")));
			codePtr++;
			break;
		case 0x31: //daload
			if (env->stacks->GetCount() < 2)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// daload stack invalid: count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			sbTmp.ClearStr();
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 2));
			sbTmp.AppendUTF8Char('[');
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sbTmp.AppendUTF8Char(']');
			env->stacks->RemoveAndReleaseLast();
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			env->stackTypes->Add(Text::String::New(UTF8STRC("double")));
			codePtr++;
			break;
		case 0x32: //aaload
			if (env->stacks->GetCount() < 2)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// aaload stack invalid: count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			sbTmp2.ClearStr();
			sbTmp2.AppendOpt(env->stackTypes->GetItem(env->stackTypes->GetCount() - 2));
			if (!sbTmp2.EndsWith(UTF8STRC("[]")))
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// aaload stack not array type: "));
				sb->AppendOpt(env->stackTypes->GetItem(env->stackTypes->GetCount() - 2));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			sbTmp2.RemoveChars(2);
			sbTmp.ClearStr();
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 2));
			sbTmp.AppendUTF8Char('[');
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sbTmp.AppendUTF8Char(']');
			env->stacks->RemoveAndReleaseLast();
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			env->stackTypes->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
			codePtr++;
			break;
		case 0x33: //baload
			if (env->stacks->GetCount() < 2)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// baload stack invalid: count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			sbTmp.ClearStr();
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 2));
			sbTmp.AppendUTF8Char('[');
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sbTmp.AppendUTF8Char(']');
			env->stacks->RemoveAndReleaseLast();
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			env->stackTypes->Add(Text::String::New(UTF8STRC("byte")));
			codePtr++;
			break;
		case 0x34: //caload
			if (env->stacks->GetCount() < 2)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// caload stack invalid: count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			sbTmp.ClearStr();
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 2));
			sbTmp.AppendUTF8Char('[');
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sbTmp.AppendUTF8Char(']');
			env->stacks->RemoveAndReleaseLast();
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			env->stackTypes->Add(Text::String::New(UTF8STRC("char")));
			codePtr++;
			break;
		case 0x35: //saload
			if (env->stacks->GetCount() < 2)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// saload stack invalid: count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			sbTmp.ClearStr();
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 2));
			sbTmp.AppendUTF8Char('[');
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sbTmp.AppendUTF8Char(']');
			env->stacks->RemoveAndReleaseLast();
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			env->stackTypes->Add(Text::String::New(UTF8STRC("short")));
			codePtr++;
			break;
		case 0x36: //istore
			this->DecompileStore(codePtr[1], env, lev, sb, (UIntOS)(codePtr - env->codeStart + 2));
			codePtr += 2;
			break;
		case 0x37: //lstore
			this->DecompileStore(codePtr[1], env, lev, sb, (UIntOS)(codePtr - env->codeStart + 2));
			codePtr += 2;
			break;
		case 0x38: //fstore
			this->DecompileStore(codePtr[1], env, lev, sb, (UIntOS)(codePtr - env->codeStart + 2));
			codePtr += 2;
			break;
		case 0x39: //dstore
			this->DecompileStore(codePtr[1], env, lev, sb, (UIntOS)(codePtr - env->codeStart + 2));
			codePtr += 2;
			break;
		case 0x3A: //astore
			this->DecompileStore(codePtr[1], env, lev, sb, (UIntOS)(codePtr - env->codeStart + 2));
			codePtr += 2;
			break;
		case 0x3B: //istore_0
			this->DecompileStore(0, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x3C: //istore_1
			this->DecompileStore(1, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x3D: //istore_2
			this->DecompileStore(2, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x3E: //istore_3
			this->DecompileStore(3, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x3F: //lstore_0
			this->DecompileStore(0, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x40: //lstore_1
			this->DecompileStore(1, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x41: //lstore_2
			this->DecompileStore(2, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x42: //lstore_3
			this->DecompileStore(3, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x43: //fstore_0
			this->DecompileStore(0, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x44: //fstore_1
			this->DecompileStore(1, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x45: //fstore_2
			this->DecompileStore(2, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x46: //fstore_3
			this->DecompileStore(3, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x47: //dstore_0
			this->DecompileStore(0, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x48: //dstore_1
			this->DecompileStore(1, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x49: //dstore_2
			this->DecompileStore(2, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x4A: //dstore_3
			this->DecompileStore(3, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x4B: //astore_0
			this->DecompileStore(0, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x4C: //astore_1
			this->DecompileStore(1, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x4D: //astore_2
			this->DecompileStore(2, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x4E: //astore_3
			this->DecompileStore(3, env, lev, sb, (UIntOS)(codePtr - env->codeStart + 1));
			codePtr++;
			break;
		case 0x4F: //iastore
			if (env->stacks->GetCount() < 3)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// iastore stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				Optional<Text::String> nameStr = env->stacks->GetItem(env->stacks->GetCount() - 3);
				Optional<Text::String> indexStr = env->stacks->GetItem(env->stacks->GetCount() - 2);
				Optional<Text::String> valueStr = env->stacks->GetItem(env->stacks->GetCount() - 1);
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stacks->Pop();
				env->stacks->Pop();
				env->stacks->Pop();

				AppendIndent(sb, lev);
				sb->AppendOpt(nameStr);
				sb->AppendUTF8Char('[');
				sb->AppendOpt(indexStr);
				sb->AppendC(UTF8STRC("] = "));
				sb->AppendOpt(valueStr);
				sb->AppendC(UTF8STRC(";"));
				AppendLineNum(sb, env, codePtr);
				sb->AppendC(UTF8STRC("\r\n"));
				OPTSTR_DEL(nameStr);
				OPTSTR_DEL(indexStr);
				OPTSTR_DEL(valueStr);
			}
			
			codePtr++;
			break;
		case 0x52: //dastore
			if (env->stacks->GetCount() < 3)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// dastore stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				NN<Text::String> nameStr = Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 3));
				NN<Text::String> indexStr = Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 2));
				NN<Text::String> valueStr = Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 1));
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stacks->Pop();
				env->stacks->Pop();
				env->stacks->Pop();

				AppendIndent(sb, lev);
				sb->Append(nameStr);
				sb->AppendUTF8Char('[');
				sb->Append(indexStr);
				sb->AppendC(UTF8STRC("] = "));
				sb->Append(valueStr);
				sb->AppendC(UTF8STRC(";"));
				AppendLineNum(sb, env, codePtr);
				sb->AppendC(UTF8STRC("\r\n"));
				nameStr->Release();
				indexStr->Release();
				valueStr->Release();
			}
			
			codePtr++;
			break;
		case 0x53: //aastore
			if (env->stacks->GetCount() < 3)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// aastore stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				NN<Text::String> nameStr = Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 3));
				NN<Text::String> indexStr = Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 2));
				NN<Text::String> valueStr = Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 1));
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stacks->Pop();
				env->stacks->Pop();
				env->stacks->Pop();

				if (nameStr->StartsWith(UTF8STRC("new ")) && env->stacks->GetCount() > 0 && Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount()- 1))->StartsWith(nameStr->ToCString()))
				{
					NN<Text::String> arrStr;
					sbTmp.ClearStr();
					if (env->stacks->RemoveAt(env->stacks->GetCount()- 1).SetTo(arrStr))
					{
						sbTmp.Append(arrStr);
						arrStr->Release();
					}
					if (sbTmp.ToString()[sbTmp.GetLength() - 1] == '}')
					{
						sbTmp.RemoveChars(1);
						sbTmp.AppendC(UTF8STRC(", "));
						sbTmp.Append(valueStr);
						sbTmp.AppendUTF8Char('}');
					}
					else
					{
						if (sbTmp.ToString()[sbTmp.GetLength() - 1] == ']')
						{
							UIntOS tmpI = sbTmp.LastIndexOf('[');
							if (tmpI != INVALID_INDEX)
							{
								sbTmp.TrimToLength(tmpI + 1);
								sbTmp.AppendUTF8Char(']');
							}
						}
						sbTmp.AppendC(UTF8STRC(" {"));
						sbTmp.Append(valueStr);
						sbTmp.AppendUTF8Char('}');
					}
					env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				}
				else
				{
					AppendIndent(sb, lev);
					sb->Append(nameStr);
					sb->AppendUTF8Char('[');
					sb->Append(indexStr);
					sb->AppendC(UTF8STRC("] = "));
					sb->Append(valueStr);
					sb->AppendC(UTF8STRC(";"));
					AppendLineNum(sb, env, codePtr);
					sb->AppendC(UTF8STRC("\r\n"));
				}
				nameStr->Release();
				indexStr->Release();
				valueStr->Release();
			}
			
			codePtr++;
			break;
		case 0x54: //bastore
			if (env->stacks->GetCount() < 3)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// bastore stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				NN<Text::String> nameStr = Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 3));
				NN<Text::String> indexStr = Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 2));
				NN<Text::String> valueStr = Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 1));
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stacks->Pop();
				env->stacks->Pop();
				env->stacks->Pop();

				if (nameStr->StartsWith(UTF8STRC("new ")) && env->stacks->GetCount() > 0 && Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount()- 1))->StartsWith(nameStr->ToCString()))
				{
					NN<Text::String> arrStr;
					sbTmp.ClearStr();
					if (env->stacks->RemoveAt(env->stacks->GetCount()- 1).SetTo(arrStr))
					{
						sbTmp.Append(arrStr);
						arrStr->Release();
					}
					if (sbTmp.ToString()[sbTmp.GetLength() - 1] == '}')
					{
						sbTmp.RemoveChars(1);
						sbTmp.AppendC(UTF8STRC(", "));
						sbTmp.Append(valueStr);
						sbTmp.AppendUTF8Char('}');
					}
					else
					{
						sbTmp.AppendC(UTF8STRC(" {"));
						sbTmp.Append(valueStr);
						sbTmp.AppendUTF8Char('}');
					}
					env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				}
				else
				{
					AppendIndent(sb, lev);
					sb->Append(nameStr);
					sb->AppendUTF8Char('[');
					sb->Append(indexStr);
					sb->AppendC(UTF8STRC("] = "));
					sb->Append(valueStr);
					sb->AppendC(UTF8STRC(";"));
					AppendLineNum(sb, env, codePtr);
					sb->AppendC(UTF8STRC("\r\n"));
				}
				nameStr->Release();
				indexStr->Release();
				valueStr->Release();
			}
			
			codePtr++;
			break;
		case 0x57: //pop
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// pop stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			AppendIndent(sb, lev);
			sb->AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sb->AppendC(UTF8STRC(";"));
			AppendLineNum(sb, env, codePtr);
			sb->AppendC(UTF8STRC("\r\n"));
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			codePtr++;
			break;
		case 0x59: //dup
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// dup stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			env->stacks->Add(Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 1))->Clone());
			env->stackTypes->Add(Text::String::OrEmpty(env->stackTypes->GetItem(env->stackTypes->GetCount() - 1))->Clone());
			codePtr++;
			break;
		case 0x5A: //dup_x1
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// dup_x1 stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				UIntOS cnt = env->stacks->GetCount();
				env->stacks->Insert(cnt - 2, Text::String::OrEmpty(env->stacks->GetItem(cnt - 1))->Clone());
				env->stackTypes->Insert(cnt - 2, Text::String::OrEmpty(env->stackTypes->GetItem(cnt - 1))->Clone());
				codePtr++;
			}
			break;
		case 0x60: //iadd
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// iadd stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				sbTmp.ClearStr();
				NN<Text::String> s;
				if (env->stacks->RemoveAt(env->stacks->GetCount() - 2).SetTo(s))
				{
					if (s->ContainChars((const UTF8Char*)"<>?"))
					{
						sbTmp.AppendUTF8Char('(');
						sbTmp.Append(s);
						sbTmp.AppendUTF8Char(')');
					}
					else
					{
						sbTmp.Append(s);
					}
					s->Release();
				}
				sbTmp.AppendC(UTF8STRC(" + "));
				if (env->stacks->Pop().SetTo(s))
				{
					if (s->ContainChars((const UTF8Char*)"<>?"))
					{
						sbTmp.AppendUTF8Char('(');
						sbTmp.Append(s);
						sbTmp.AppendUTF8Char(')');
					}
					else
					{
						sbTmp.Append(s);
					}
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				codePtr++;
			}
			break;
		case 0x61: //ladd
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// ladd stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				NN<Text::String> s;
				sbTmp.ClearStr();
				if (env->stacks->RemoveAt(env->stacks->GetCount() - 2).SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				sbTmp.AppendC(UTF8STRC(" + "));
				if (env->stacks->Pop().SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				codePtr++;
			}
			break;
		case 0x62: //fadd
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// fadd stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				NN<Text::String> s;
				sbTmp.ClearStr();
				if (env->stacks->RemoveAt(env->stacks->GetCount() - 2).SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				sbTmp.AppendC(UTF8STRC(" + "));
				if (env->stacks->Pop().SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				codePtr++;
			}
			break;
		case 0x63: //dadd
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// dadd stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				NN<Text::String> s;
				sbTmp.ClearStr();
				if (env->stacks->RemoveAt(env->stacks->GetCount() - 2).SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				sbTmp.AppendC(UTF8STRC(" + "));
				if (env->stacks->Pop().SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				codePtr++;
			}
			break;
		case 0x64: //isub
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// isub stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				NN<Text::String> s;
				sbTmp.ClearStr();
				if (env->stacks->RemoveAt(env->stacks->GetCount() - 2).SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				sbTmp.AppendC(UTF8STRC(" - "));
				if (env->stacks->Pop().SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				codePtr++;
			}
			break;
		case 0x65: //lsub
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// lsub stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				NN<Text::String> s;
				sbTmp.ClearStr();
				if (env->stacks->RemoveAt(env->stacks->GetCount() - 2).SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				sbTmp.AppendC(UTF8STRC(" - "));
				if (env->stacks->Pop().SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				codePtr++;
			}
			break;
		case 0x66: //fsub
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// fsub stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				NN<Text::String> s;
				sbTmp.ClearStr();
				if (env->stacks->RemoveAt(env->stacks->GetCount() - 2).SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				sbTmp.AppendC(UTF8STRC(" - "));
				if (env->stacks->Pop().SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				codePtr++;
			}
			break;
		case 0x67: //dsub
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// dsub stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				NN<Text::String> s;
				sbTmp.ClearStr();
				if (env->stacks->RemoveAt(env->stacks->GetCount() - 2).SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				sbTmp.AppendC(UTF8STRC(" - "));
				if (env->stacks->Pop().SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				codePtr++;
			}
			break;
		case 0x68: //imul
		case 0x69: //lmul
		case 0x6A: //fmul
		case 0x6B: //dmul
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// mul stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				NN<Text::String> s;
				sbTmp.ClearStr();
				if (env->stacks->RemoveAt(env->stacks->GetCount() - 2).SetTo(s))
				{
					if (s->ContainChars((const UTF8Char*)"+-"))
					{
						sbTmp.AppendUTF8Char('(');
						sbTmp.Append(s);
						sbTmp.AppendUTF8Char(')');
					}
					else
					{
						sbTmp.Append(s);
					}
					s->Release();
				}
				sbTmp.AppendC(UTF8STRC(" * "));
				if (env->stacks->Pop().SetTo(s))
				{
					if (s->ContainChars((const UTF8Char*)"+-"))
					{
						sbTmp.AppendUTF8Char('(');
						sbTmp.Append(s);
						sbTmp.AppendUTF8Char(')');
					}
					else
					{
						sbTmp.Append(s);
					}
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				codePtr++;
			}
			break;
		case 0x6C: //idiv
		case 0x6D: //ldiv
		case 0x6E: //fdiv
		case 0x6F: //ddiv
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// div stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				NN<Text::String> s;
				sbTmp.ClearStr();
				if (env->stacks->RemoveAt(env->stacks->GetCount() - 2).SetTo(s))
				{
					if (s->ContainChars((const UTF8Char*)"+-"))
					{
						sbTmp.AppendUTF8Char('(');
						sbTmp.Append(s);
						sbTmp.AppendUTF8Char(')');
					}
					else
					{
						sbTmp.Append(s);
					}
					s->Release();
				}
				sbTmp.AppendC(UTF8STRC(" * "));
				if (env->stacks->Pop().SetTo(s))
				{
					if (s->ContainChars((const UTF8Char*)"+-"))
					{
						sbTmp.AppendUTF8Char('(');
						sbTmp.Append(s);
						sbTmp.AppendUTF8Char(')');
					}
					else
					{
						sbTmp.Append(s);
					}
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				codePtr++;
			}
			break;
		case 0x70: //irem
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// irem stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				NN<Text::String> s;
				sbTmp.ClearStr();
				if (env->stacks->RemoveAt(env->stacks->GetCount() - 2).SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				sbTmp.AppendC(UTF8STRC(" % "));
				if (env->stacks->Pop().SetTo(s))
				{
					sbTmp.Append(s);
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				codePtr++;
			}
			break;
		case 0x77: //dneg
			{
				if (env->stacks->GetCount() <= 0)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// dneg stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				sbTmp.ClearStr();
				NN<Text::String> s;
				if (env->stacks->Pop().SetTo(s))
				{
					sbTmp.AppendUTF8Char('-');
					if (s->ContainChars((const UTF8Char*)"+-*/"))
					{
						sbTmp.AppendUTF8Char('(');
						sbTmp.Append(s);
						s->Release();
						sbTmp.AppendUTF8Char(')');
					}
					else
					{
						sbTmp.Append(s);
						s->Release();
					}
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				codePtr++;
			}
			break;
		case 0x78: //ishl
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// ishl stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				NN<Text::String> s;
				NN<Text::String> s2;
				sbTmp.ClearStr();
				if (env->stacks->Pop().SetTo(s))
				{
					if (env->stacks->Pop().SetTo(s2))
					{
						if (s2->ContainChars((const UTF8Char*)"+-*/"))
						{
							sbTmp.AppendUTF8Char('(');
							sbTmp.Append(s2);
							s2->Release();
							sbTmp.AppendUTF8Char(')');
						}
						else
						{
							sbTmp.Append(s2);
							s2->Release();
						}
					}
					sbTmp.AppendC(UTF8STRC(" << "));
					sbTmp.Append(s);
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
				codePtr++;
			}
			break;
		case 0x7C: //iushr
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// iushr stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				NN<Text::String> s;
				NN<Text::String> s2;
				sbTmp.ClearStr();
				if (env->stacks->Pop().SetTo(s))
				{
					if (env->stacks->Pop().SetTo(s2))
					{
						if (s2->ContainChars((const UTF8Char*)"+-*/"))
						{
							sbTmp.AppendUTF8Char('(');
							sbTmp.Append(s2);
							s2->Release();
							sbTmp.AppendUTF8Char(')');
						}
						else
						{
							sbTmp.Append(s2);
							s2->Release();
						}
					}
					sbTmp.AppendC(UTF8STRC(" >> "));
					sbTmp.Append(s);
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
				codePtr++;
			}
			break;
		case 0x7E: //iand
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// iand stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				sbTmp.ClearStr();
				NN<Text::String> s;
				NN<Text::String> s2;
				if (env->stacks->Pop().SetTo(s))
				{
					if (env->stacks->Pop().SetTo(s2))
					{
						if (s2->ContainChars((const UTF8Char*)"+-*/><"))
						{
							sbTmp.AppendUTF8Char('(');
							sbTmp.Append(s2);
							s2->Release();
							sbTmp.AppendUTF8Char(')');
						}
						else
						{
							sbTmp.Append(s2);
							s2->Release();
						}
					}
					sbTmp.AppendC(UTF8STRC(" & "));
					if (s->ContainChars((const UTF8Char*)"+-*/><"))
					{
						sbTmp.AppendUTF8Char('(');
						sbTmp.Append(s);
						s->Release();
						sbTmp.AppendUTF8Char(')');
					}
					else
					{
						sbTmp.Append(s);
						s->Release();
					}
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
				codePtr++;
			}
			break;
		case 0x80: //ior
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// ior stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				sbTmp.ClearStr();
				NN<Text::String> s;
				NN<Text::String> s2;
				if (env->stacks->Pop().SetTo(s))
				{
					if (env->stacks->Pop().SetTo(s2))
					{
						if (s2->ContainChars((const UTF8Char*)"+-*/><"))
						{
							sbTmp.AppendUTF8Char('(');
							sbTmp.Append(s2);
							s2->Release();
							sbTmp.AppendUTF8Char(')');
						}
						else
						{
							sbTmp.Append(s2);
							s2->Release();
						}
					}
					sbTmp.AppendC(UTF8STRC(" | "));
					if (s->ContainChars((const UTF8Char*)"+-*/><"))
					{
						sbTmp.AppendUTF8Char('(');
						sbTmp.Append(s);
						s->Release();
						sbTmp.AppendUTF8Char(')');
					}
					else
					{
						sbTmp.Append(s);
						s->Release();
					}
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
				codePtr++;
			}
			break;
		case 0x82: //ixor
			{
				if (env->stacks->GetCount() <= 1)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// ixor stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				NN<Text::String> s;
				sbTmp.ClearStr();
				if (env->stacks->RemoveAt(env->stacks->GetCount() - 2).SetTo(s))
				{
					if (Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 1))->Equals(UTF8STRC("-1")))
					{
						sbTmp.AppendUTF8Char('~');
						sbTmp.Append(s);
						s->Release();
						env->stacks->RemoveAndReleaseLast();
					}
					else
					{
						sbTmp.Append(s);
						s->Release();
						sbTmp.AppendC(UTF8STRC(" % "));
						if (env->stacks->Pop().SetTo(s))
						{
							sbTmp.Append(s);
							s->Release();
						}
					}
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				env->stackTypes->RemoveAndReleaseLast();
				codePtr++;
			}
			break;
		case 0x84: //iinc
			AppendIndent(sb, lev);
			sptr = this->GetLVName(sbuff, codePtr[1], env->method, (UIntOS)(codePtr - env->codeStart));
			sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
			sb->AppendC(UTF8STRC(" += "));
			sb->AppendI16((Int16)codePtr[2]);
			sb->AppendC(UTF8STRC(";"));
			AppendLineNum(sb, env, codePtr);
			sb->AppendC(UTF8STRC("\r\n"));
			codePtr += 3;
			break;
		case 0x85: //i2l
			env->stackTypes->RemoveAndReleaseLast();
			env->stackTypes->Add(Text::String::New(UTF8STRC("long")));
			codePtr += 1;
			break;
		case 0x91: //i2b
			{
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->Add(Text::String::New(UTF8STRC("byte")));
				sbTmp.ClearStr();
				sbTmp.AppendC(UTF8STRC("(byte)"));
				NN<Text::String> s;
				if (env->stacks->Pop().SetTo(s))
				{
					if (s->ContainChars((const UTF8Char*)"+-*/<>?|&"))
					{
						sbTmp.AppendUTF8Char('(');
						sbTmp.Append(s);
						sbTmp.AppendUTF8Char(')');
					}
					else
					{
						sbTmp.Append(s);
					}
					s->Release();
				}
				env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
				codePtr += 1;
				break;
			}
		case 0x94: //lcmp
			if (env->stacks->GetCount() <= 1)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// lcmp stack invalid: "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				CondType ct;
				switch (codePtr[1])
				{
				case 0x99: //ifeq
					ct = CondType::EQ;
					break;
				case 0x9A: //ifne
					ct = CondType::NE;
					break;
				case 0x9B: //iflt
					ct = CondType::LT;
					break;
				case 0x9C: //ifge
					ct = CondType::GE;
					break;
				case 0x9D: //ifgt
					ct = CondType::GT;
					break;
				case 0x9E: //ifle
					ct = CondType::LE;
					break;
				default:
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// lcmp next opcode invalid: "));
					sb->AppendHex8(codePtr[1]);
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				EndType et = this->DecompileCondBranch(codePtr + 4, codePtr + ReadMInt16(&codePtr[2]) + 1, ct, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0x97: //dcmpl
		case 0x98: //dcmpg
			if (env->stacks->GetCount() <= 1)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// lcmpl stack invalid: "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				CondType ct;
				switch (codePtr[1])
				{
				case 0x99: //ifeq
					ct = CondType::EQ;
					break;
				case 0x9A: //ifne
					ct = CondType::NE;
					break;
				case 0x9B: //iflt
					ct = CondType::LT;
					break;
				case 0x9C: //ifge
					ct = CondType::GE;
					break;
				case 0x9D: //ifgt
					ct = CondType::GT;
					break;
				case 0x9E: //ifle
					ct = CondType::LE;
					break;
				default:
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// lcmpl next opcode invalid: "));
					sb->AppendHex8(codePtr[1]);
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				EndType et = this->DecompileCondBranch(codePtr + 4, codePtr + ReadMInt16(&codePtr[2]) + 1, ct, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0x99: //ifeq
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// ifeq stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				Int16 codeOfst = ReadMInt16(&codePtr[1]);
				env->stacks->Add(Text::String::New(UTF8STRC("0")));
				env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
				if (codeOfst == 5 && codePtr + 7 <= codeEnd && codePtr[3] == 0x04 && codePtr[4] == 0xAC && codePtr[5] == 0x03 && codePtr[6] == 0xAC)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("return "));
					AppendCond(sb, env, env->stacks->GetCount() - 2, CondType::EQ, true);
					sb->AppendC(UTF8STRC(";"));
					AppendLineNum(sb, env, codePtr);
					sb->AppendC(UTF8STRC("\r\n"));
					env->stacks->RemoveAndReleaseLast();
					env->stacks->RemoveAndReleaseLast();
					env->stackTypes->RemoveAndReleaseLast();
					env->stackTypes->RemoveAndReleaseLast();
					env->endPtr = codePtr + 7;
					return EndType::Return;
				}
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + codeOfst, CondType::EQ, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0x9A: //ifne
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// ifne stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				Int16 codeOfst = ReadMInt16(&codePtr[1]);
				env->stacks->Add(Text::String::New(UTF8STRC("0")));
				env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
				if (codeOfst == 5 && codePtr + 7 <= codeEnd && codePtr[3] == 0x04 && codePtr[4] == 0xAC && codePtr[5] == 0x03 && codePtr[6] == 0xAC)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("return "));
					AppendCond(sb, env, env->stacks->GetCount() - 2, CondType::NE, true);
					sb->AppendC(UTF8STRC(";"));
					AppendLineNum(sb, env, codePtr);
					sb->AppendC(UTF8STRC("\r\n"));
					env->stacks->RemoveAndReleaseLast();
					env->stacks->RemoveAndReleaseLast();
					env->stackTypes->RemoveAndReleaseLast();
					env->stackTypes->RemoveAndReleaseLast();
					env->endPtr = codePtr + 7;
					return EndType::Return;
				}
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + codeOfst, CondType::NE, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0x9B: //iflt
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// iflt stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				Int16 codeOfst = ReadMInt16(&codePtr[1]);
				env->stacks->Add(Text::String::New(UTF8STRC("0")));
				env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
				if (codeOfst == 5 && codePtr + 7 <= codeEnd && codePtr[3] == 0x04 && codePtr[4] == 0xAC && codePtr[5] == 0x03 && codePtr[6] == 0xAC)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("return "));
					AppendCond(sb, env, env->stacks->GetCount() - 2, CondType::LT, true);
					sb->AppendC(UTF8STRC(";"));
					AppendLineNum(sb, env, codePtr);
					sb->AppendC(UTF8STRC("\r\n"));
					env->stacks->RemoveAndReleaseLast();
					env->stacks->RemoveAndReleaseLast();
					env->stackTypes->RemoveAndReleaseLast();
					env->stackTypes->RemoveAndReleaseLast();
					env->endPtr = codePtr + 7;
					return EndType::Return;
				}
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + codeOfst, CondType::LT, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0x9C: //ifge
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// ifge stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				Int16 codeOfst = ReadMInt16(&codePtr[1]);
				env->stacks->Add(Text::String::New(UTF8STRC("0")));
				env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
				if (codeOfst == 5 && codePtr + 7 <= codeEnd && codePtr[3] == 0x04 && codePtr[4] == 0xAC && codePtr[5] == 0x03 && codePtr[6] == 0xAC)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("return "));
					AppendCond(sb, env, env->stacks->GetCount() - 2, CondType::GE, true);
					sb->AppendC(UTF8STRC(";"));
					AppendLineNum(sb, env, codePtr);
					sb->AppendC(UTF8STRC("\r\n"));
					env->stacks->RemoveAndReleaseLast();
					env->stacks->RemoveAndReleaseLast();
					env->stackTypes->RemoveAndReleaseLast();
					env->stackTypes->RemoveAndReleaseLast();
					env->endPtr = codePtr + 7;
					return EndType::Return;
				}
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + codeOfst, CondType::GE, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0x9D: //ifgt
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// ifgt stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				Int16 codeOfst = ReadMInt16(&codePtr[1]);
				env->stacks->Add(Text::String::New(UTF8STRC("0")));
				env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
				if (codeOfst == 5 && codePtr + 7 <= codeEnd && codePtr[3] == 0x04 && codePtr[4] == 0xAC && codePtr[5] == 0x03 && codePtr[6] == 0xAC)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("return "));
					AppendCond(sb, env, env->stacks->GetCount() - 2, CondType::GT, true);
					sb->AppendC(UTF8STRC(";"));
					AppendLineNum(sb, env, codePtr);
					sb->AppendC(UTF8STRC("\r\n"));
					env->stacks->RemoveAndReleaseLast();
					env->stacks->RemoveAndReleaseLast();
					env->stackTypes->RemoveAndReleaseLast();
					env->stackTypes->RemoveAndReleaseLast();
					env->endPtr = codePtr + 7;
					return EndType::Return;
				}
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + codeOfst, CondType::GT, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0x9E: //ifle
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// ifle stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				Int16 codeOfst = ReadMInt16(&codePtr[1]);
				env->stacks->Add(Text::String::New(UTF8STRC("0")));
				env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
				if (codeOfst == 5 && codePtr + 7 <= codeEnd && codePtr[3] == 0x04 && codePtr[4] == 0xAC && codePtr[5] == 0x03 && codePtr[6] == 0xAC)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("return "));
					AppendCond(sb, env, env->stacks->GetCount() - 2, CondType::LE, true);
					sb->AppendC(UTF8STRC(";"));
					AppendLineNum(sb, env, codePtr);
					sb->AppendC(UTF8STRC("\r\n"));
					env->stacks->RemoveAndReleaseLast();
					env->stacks->RemoveAndReleaseLast();
					env->stackTypes->RemoveAndReleaseLast();
					env->stackTypes->RemoveAndReleaseLast();
					env->endPtr = codePtr + 7;
					return EndType::Return;
				}
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + codeOfst, CondType::LE, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0x9F: //if_icmpeq
			if (env->stacks->GetCount() <= 1)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// if_icmpge stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + ReadMInt16(&codePtr[1]), CondType::EQ, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0xA0: //if_icmpne
			if (env->stacks->GetCount() <= 1)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// if_icmpge stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + ReadMInt16(&codePtr[1]), CondType::NE, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0xA1: //if_icmplt
			if (env->stacks->GetCount() <= 1)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// if_icmpge stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + ReadMInt16(&codePtr[1]), CondType::LT, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0xA2: //if_icmpge
			if (env->stacks->GetCount() <= 1)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// if_icmpge stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + ReadMInt16(&codePtr[1]), CondType::GE, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0xA3: //if_icmpgt
			if (env->stacks->GetCount() <= 1)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// if_icmpgt stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + ReadMInt16(&codePtr[1]), CondType::GT, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0xA4: //if_icmple
			if (env->stacks->GetCount() <= 1)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// if_icmple stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + ReadMInt16(&codePtr[1]), CondType::LE, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0xA5: //if_acmpeq
			if (env->stacks->GetCount() <= 1)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// if_acmpeq stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + ReadMInt16(&codePtr[1]), CondType::EQ, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0xA6: //if_acmpne
			if (env->stacks->GetCount() <= 1)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// if_acmpne stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + ReadMInt16(&codePtr[1]), CondType::NE, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0xA7: //goto
			{
				Int16 i = ReadMInt16(&codePtr[1]);
				if (i < 0)
				{
					env->endPtr = codePtr + i;
					return EndType::Goto;
				}
				if (codePtr + i >= codeEnd)
				{
					env->endPtr = codePtr + i;
					return EndType::Goto;
				}
				sbTmp.ClearStr();
				UIntOS stackCnt = env->stacks->GetCount();
				EndType et = EndType::CodeEnd;//this->DecompileCode(codePtr + 3, codePtr + i, env, lev + 1, &sbTmp);
				if (et == EndType::Error)
				{
					sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
					return et;
				}
				if (stackCnt == env->stacks->GetCount() && (et == EndType::CodeEnd || et == EndType::Throw || et == EndType::Return))
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("if (false)\r\n"));
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("{\r\n"));
					sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("}\r\n"));
					codePtr = codePtr + i;
				}
				else
				{
					env->endPtr = codePtr + i;
					return EndType::Goto;
				}
			}
			break;
		case 0xAC: //ireturn
			{
				if (env->stacks->GetCount() <= 0)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// ireturn stack invalid"));
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("return "));
				NN<Text::String> s = Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 1));
				NN<Text::String> returnType;
				if (env->returnType.SetTo(returnType) && returnType->Equals(UTF8STRC("boolean")))
				{
					if (s->Equals(UTF8STRC("0")))
					{
						sb->AppendC(UTF8STRC("false"));
					}
					else if (s->Equals(UTF8STRC("1")))
					{
						sb->AppendC(UTF8STRC("true"));
					}
					else if (s->EndsWith(UTF8STRC("?1:0")))
					{
						sb->AppendC(s->v, s->leng - 4);
					}
					else
					{
						sb->Append(s);
					}
				}
				else
				{
					sb->Append(s);
				}
				sb->AppendC(UTF8STRC(";"));
				AppendLineNum(sb, env, codePtr);
				sb->AppendC(UTF8STRC("\r\n"));
				env->stacks->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				codePtr++;
				env->endPtr = codePtr;
				return EndType::Return;
			}
		case 0xAD: //lreturn
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// lreturn stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("return "));
			sb->AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sb->AppendC(UTF8STRC(";"));
			AppendLineNum(sb, env, codePtr);
			sb->AppendC(UTF8STRC("\r\n"));
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			codePtr++;
			env->endPtr = codePtr;
			return EndType::Return;
		case 0xAE: //freturn
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// freturn stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("return "));
			sb->AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sb->AppendC(UTF8STRC(";"));
			AppendLineNum(sb, env, codePtr);
			sb->AppendC(UTF8STRC("\r\n"));
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			codePtr++;
			env->endPtr = codePtr;
			return EndType::Return;
		case 0xAF: //dreturn
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// dreturn stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("return "));
			sb->AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sb->AppendC(UTF8STRC(";"));
			AppendLineNum(sb, env, codePtr);
			sb->AppendC(UTF8STRC("\r\n"));
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			codePtr++;
			env->endPtr = codePtr;
			return EndType::Return;
		case 0xB0: //areturn
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// areturn stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("return "));
			sb->AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sb->AppendC(UTF8STRC(";"));
			AppendLineNum(sb, env, codePtr);
			sb->AppendC(UTF8STRC("\r\n"));
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			codePtr++;
			env->endPtr = codePtr;
			return EndType::Return;
		case 0xB1: //return
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("return;"));
			AppendLineNum(sb, env, codePtr);
			sb->AppendC(UTF8STRC("\r\n"));
			codePtr++;
			env->endPtr = codePtr;
			return EndType::Return;
		case 0xB2: //getstatic
			val = ReadMUInt16(&codePtr[1]);
			if (val == 0 || val >= this->constPoolCnt || !this->constPool.SetTo(constPool))
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// getstatic index invalid:"));
				sb->AppendU16(val);
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			if (!constPool[val].SetTo(constPoolVal) || constPoolVal[0] != 9)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// getstatic const pool not fieldref:"));
				sb->AppendU16(val);
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				UInt16 classIndex = ReadMUInt16(&constPoolVal[1]);
				UInt16 nameTypeIndex = ReadMUInt16(&constPoolVal[3]);
				sbTmp.ClearStr();
				this->ClassNameString(classIndex, sbTmp);
				UnsafeArray<UInt8> ptr;
				if (!constPool[nameTypeIndex].SetTo(ptr) || ptr[0] != 12)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// getstatic const pool not nameAndType:"));
					sb->AppendU16(nameTypeIndex);
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				classIndex = ReadMUInt16(&ptr[1]);
				nameTypeIndex = ReadMUInt16(&ptr[3]);
				sbTmp2.ClearStr();
				this->AppendCodeClassName(sbTmp2, sbTmp.ToString(), env->importList, env->packageName);
				sbTmp2.AppendUTF8Char('.');
				sptr = this->GetConstUTF8(sbuff, classIndex).Or(sbuff);
				sbTmp2.AppendC(sbuff, (UIntOS)(sptr - sbuff));
				this->GetConstUTF8(sbuff, nameTypeIndex);
				sbTmp.ClearStr();
				JavaUtil::TypeString(sbTmp, sbuff, nullptr, nullptr);
				env->stacks->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
				env->stackTypes->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			}
			codePtr += 3;
			break;
		case 0xB3: //putstatic
			val = ReadMUInt16(&codePtr[1]);
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// putstatic stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			if (val == 0 || val >= this->constPoolCnt || !this->constPool.SetTo(constPool))
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// putstatic index invalid:"));
				sb->AppendU16(val);
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			if (!constPool[val].SetTo(constPoolVal) || constPoolVal[0] != 9)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// putstatic const pool not fieldref:"));
				sb->AppendU16(val);
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				UInt16 classIndex = ReadMUInt16(&constPoolVal[1]);
				UInt16 nameTypeIndex = ReadMUInt16(&constPoolVal[3]);
				sbTmp.ClearStr();
				this->ClassNameString(classIndex, sbTmp);
				UnsafeArray<UInt8> ptr;
				if (!constPool[nameTypeIndex].SetTo(ptr) || ptr[0] != 12)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// putstatic const pool not nameAndType:"));
					sb->AppendU16(nameTypeIndex);
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				classIndex = ReadMUInt16(&ptr[1]);
				nameTypeIndex = ReadMUInt16(&ptr[3]);
				AppendIndent(sb, lev);
				this->AppendCodeClassName(sb, sbTmp.ToString(), env->importList, env->packageName);
				sb->AppendUTF8Char('.');
				sptr = this->GetConstUTF8(sbuff, classIndex).Or(sbuff);
				sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
				sb->AppendC(UTF8STRC(" = "));
				sb->AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
				sb->AppendC(UTF8STRC(";"));
				AppendLineNum(sb, env, codePtr);
				sb->AppendC(UTF8STRC("\r\n"));
				env->stacks->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
			}
			codePtr += 3;
			break;
		case 0xB4: //getfield
			val = ReadMUInt16(&codePtr[1]);
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// getfield stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			if (val == 0 || val >= this->constPoolCnt || !this->constPool.SetTo(constPool))
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// getfield index invalid:"));
				sb->AppendU16(val);
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			if (!constPool[val].SetTo(constPoolVal) || constPoolVal[0] != 9)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// getfield const pool not fieldref:"));
				sb->AppendU16(val);
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				UInt16 classIndex;
				UInt16 nameTypeIndex = ReadMUInt16(&constPoolVal[3]);
				UnsafeArray<UInt8> ptr;
				if (!constPool[nameTypeIndex].SetTo(ptr) || ptr[0] != 12)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// getfield const pool not nameAndType:"));
					sb->AppendU16(nameTypeIndex);
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				classIndex = ReadMUInt16(&ptr[1]);
				nameTypeIndex = ReadMUInt16(&ptr[3]);
				sbTmp2.ClearStr();
				sbTmp2.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
				sbTmp2.AppendUTF8Char('.');
				sptr = this->GetConstUTF8(sbuff, classIndex).Or(sbuff);
				sbTmp2.AppendC(sbuff, (UIntOS)(sptr - sbuff));
				this->GetConstUTF8(sbuff, nameTypeIndex);
				sbTmp.ClearStr();
				JavaUtil::TypeString(sbTmp, sbuff, nullptr, nullptr);
				env->stacks->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stacks->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
				env->stackTypes->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			}
			codePtr += 3;
			break;
		case 0xB5: //putfield
			val = ReadMUInt16(&codePtr[1]);
			if (env->stacks->GetCount() <= 1)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// putfield stack invalid: "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			if (val == 0 || val >= this->constPoolCnt || !this->constPool.SetTo(constPool))
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// putfield index invalid:"));
				sb->AppendU16(val);
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			if (!constPool[val].SetTo(constPoolVal) || constPoolVal[0] != 9)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// putfield const pool not fieldref:"));
				sb->AppendU16(val);
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				UInt16 classIndex;
				UInt16 nameTypeIndex = ReadMUInt16(&constPoolVal[3]);
				UnsafeArray<UInt8> ptr;
				if (!constPool[nameTypeIndex].SetTo(ptr) || ptr[0] != 12)
				{
					AppendIndent(sb, lev);
					sb->AppendC(UTF8STRC("// putfield const pool not nameAndType:"));
					sb->AppendU16(nameTypeIndex);
					sb->AppendC(UTF8STRC("\r\n"));
					return EndType::Error;
				}
				classIndex = ReadMUInt16(&ptr[1]);
				nameTypeIndex = ReadMUInt16(&ptr[3]);
				AppendIndent(sb, lev);
				sb->AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 2));
				sb->AppendUTF8Char('.');
				sptr = this->GetConstUTF8(sbuff, classIndex).Or(sbuff);
				sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
				sb->AppendC(UTF8STRC(" = "));
				NN<Text::String> s = Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 1));
				this->GetConstUTF8(sbuff, nameTypeIndex);
				if (sbuff[0] == 'Z') //boolean
				{
					if (s->Equals(UTF8STRC("0")))
					{
						sb->AppendC(UTF8STRC("false"));
					}
					else if (s->Equals(UTF8STRC("1")))
					{
						sb->AppendC(UTF8STRC("true"));
					}
					else
					{
						sb->Append(s);
					}
				}
				else
				{
					sb->Append(s);
				}
				sb->AppendC(UTF8STRC(";"));
				AppendLineNum(sb, env, codePtr);
				sb->AppendC(UTF8STRC("\r\n"));
				env->stacks->RemoveAndReleaseLast();
				env->stacks->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
			}
			codePtr += 3;
			break;
		case 0xB6: //invokevirtual
			val = ReadMUInt16(&codePtr[1]);
			sbTmp.ClearStr();
			typeBuff[0] = 0;
			if (!this->DecompileMethod(val, sbuff, classIndex, typeBuff, env, sbTmp).SetTo(sptr))
			{
				AppendIndent(sb, lev);
				sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
				return EndType::Error;
			}
			if (env->stacks->GetCount() == 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// invokevirtual Stack error: stack count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				sbTmp2.ClearStr();
				sbTmp2.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
				sbTmp2.AppendUTF8Char('.');
				sbTmp2.AppendC(sbuff, (UIntOS)(sptr - sbuff));
				sbTmp2.AppendC(sbTmp.ToString(), sbTmp.GetLength());
				env->stacks->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				if (typeBuff[0])
				{
					env->stacks->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
					env->stackTypes->Add(Text::String::NewNotNullSlow(typeBuff));
				}
				else
				{
					AppendIndent(sb, lev);
					sb->AppendC(sbTmp2.ToString(), sbTmp2.GetLength());
					sb->AppendC(UTF8STRC(";"));
					AppendLineNum(sb, env, codePtr);
					sb->AppendC(UTF8STRC("\r\n"));
				}
			}
			codePtr += 3;
			break;
		case 0xB7: //invokespecial
			val = ReadMUInt16(&codePtr[1]);
			sbTmp.ClearStr();
			typeBuff[0] = 0;
			if (!this->DecompileMethod(val, sbuff, classIndex, typeBuff, env, sbTmp).SetTo(sptr))
			{
				AppendIndent(sb, lev);
				sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
				return EndType::Error;
			}
			if (env->stacks->GetCount() == 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// invokespecial Stack error: stack count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				NN<Text::String> nns;
				Bool isInit = false;
				sbTmp2.ClearStr();
				if (Text::StrEqualsC(sbuff, (UIntOS)(sptr - sbuff), UTF8STRC("<init>")))
				{
					isInit = true;
					if (Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 1))->Equals(UTF8STRC("this")))
					{
						if (classIndex == this->thisClass)
						{
							sbTmp2.AppendC(UTF8STRC("this"));
						}
						else
						{
							sbTmp2.AppendC(UTF8STRC("super"));
						}
					}
					else
					{
						sbTmp2.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
					}
				}
				else
				{
					if (Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 1))->Equals(UTF8STRC("this")))
					{
						if (classIndex == this->thisClass)
						{
							sbTmp2.AppendC(UTF8STRC("this."));
						}
						else
						{
							sbTmp2.AppendC(UTF8STRC("super."));
						}
					}
					else
					{
						sbTmp2.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
						sbTmp2.AppendUTF8Char('.');
					}
					sbTmp2.AppendC(sbuff, (UIntOS)(sptr - sbuff));
				}
				sbTmp2.AppendC(sbTmp.ToString(), sbTmp.GetLength());
				env->stacks->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				if (typeBuff[0])
				{
					env->stacks->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
					env->stackTypes->Add(Text::String::NewNotNullSlow(typeBuff));
				}
				else if (isInit && env->stacks->GetLast().SetTo(nns) && sbTmp2.StartsWith(nns))
				{
					env->stacks->RemoveAndReleaseLast();
					env->stacks->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
				}
				else
				{
					AppendIndent(sb, lev);
					sb->AppendC(sbTmp2.ToString(), sbTmp2.GetLength());
					sb->AppendC(UTF8STRC(";"));
					AppendLineNum(sb, env, codePtr);
					sb->AppendC(UTF8STRC("\r\n"));
				}
			}
			codePtr += 3;
			break;
		case 0xB8: //invokestatic
			val = ReadMUInt16(&codePtr[1]);
			sbTmp.ClearStr();
			typeBuff[0] = 0;
			if (!this->DecompileMethod(val, sbuff, classIndex, typeBuff, env, sbTmp).SetTo(sptr))
			{
				AppendIndent(sb, lev);
				sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
				return EndType::Error;
			}
			sbTmp2.ClearStr();
			sbTmp3.ClearStr();
			this->ClassNameString(classIndex, sbTmp3);
			this->AppendCodeClassName(sbTmp2, sbTmp3.ToString(), env->importList, env->packageName);
			sbTmp2.AppendUTF8Char('.');
			sbTmp2.AppendC(sbuff, (UIntOS)(sptr - sbuff));
			sbTmp2.AppendC(sbTmp.ToString(), sbTmp.GetLength());
			if (typeBuff[0])
			{
				env->stacks->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
				env->stackTypes->Add(Text::String::NewNotNullSlow(typeBuff));
			}
			else
			{
				AppendIndent(sb, lev);
				sb->AppendC(sbTmp2.ToString(), sbTmp2.GetLength());
				sb->AppendC(UTF8STRC(";"));
				AppendLineNum(sb, env, codePtr);
				sb->AppendC(UTF8STRC("\r\n"));
			}
			codePtr += 3;
			break;
		case 0xB9: //invokeinterface
			val = ReadMUInt16(&codePtr[1]);
			sbTmp.ClearStr();
			typeBuff[0] = 0;
			if (!this->DecompileMethod(val, sbuff, classIndex, typeBuff, env, sbTmp).SetTo(sptr))
			{
				AppendIndent(sb, lev);
				sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
				return EndType::Error;
			}
			if (env->stacks->GetCount() == 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// invokeinterface Stack error: stack count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				sbTmp2.ClearStr();
				sbTmp2.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
				sbTmp2.AppendUTF8Char('.');
				sbTmp2.AppendC(sbuff, (UIntOS)(sptr - sbuff));
				sbTmp2.AppendC(sbTmp.ToString(), sbTmp.GetLength());
				env->stacks->RemoveAndReleaseLast();
				env->stackTypes->RemoveAndReleaseLast();
				if (typeBuff[0])
				{
					env->stacks->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
					env->stackTypes->Add(Text::String::NewNotNullSlow(typeBuff));
				}
				else
				{
					AppendIndent(sb, lev);
					sb->AppendC(sbTmp2.ToString(), sbTmp2.GetLength());
					sb->AppendC(UTF8STRC(";"));
					AppendLineNum(sb, env, codePtr);
					sb->AppendC(UTF8STRC("\r\n"));
				}
			}
			codePtr += 5;
			break;
		case 0xBB: //new
			val = ReadMUInt16(&codePtr[1]);
			sbTmp.ClearStr();
			this->ClassNameString(val, sbTmp);
			sbTmp2.ClearStr();
			sbTmp2.AppendC(UTF8STRC("new "));
			this->AppendCodeClassName(sbTmp2, sbTmp.ToString(), env->importList, env->packageName);
			env->stacks->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
			env->stackTypes->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			codePtr += 3;
			break;
		case 0xBC: //newarray
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// newarray stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			sbTmp2.ClearStr();
			sbTmp.ClearStr();
			sbTmp.AppendC(UTF8STRC("new "));
			switch (codePtr[1])
			{
			case 4: //T_BOOLEAN
				sbTmp.AppendC(UTF8STRC("boolean["));
				sbTmp2.AppendC(UTF8STRC("boolean[]"));
				break;
			case 5: //T_CHAR
				sbTmp.AppendC(UTF8STRC("char["));
				sbTmp2.AppendC(UTF8STRC("char[]"));
				break;
			case 6: //T_FLOAT
				sbTmp.AppendC(UTF8STRC("float["));
				sbTmp2.AppendC(UTF8STRC("float[]"));
				break;
			case 7: //T_DOUBLE
				sbTmp.AppendC(UTF8STRC("double["));
				sbTmp2.AppendC(UTF8STRC("double[]"));
				break;
			case 8: //T_BYTE
				sbTmp.AppendC(UTF8STRC("byte["));
				sbTmp2.AppendC(UTF8STRC("byte[]"));
				break;
			case 9: //T_SHORT
				sbTmp.AppendC(UTF8STRC("short["));
				sbTmp2.AppendC(UTF8STRC("short[]"));
				break;
			case 10: //T_INT
				sbTmp.AppendC(UTF8STRC("int["));
				sbTmp2.AppendC(UTF8STRC("int[]"));
				break;
			case 11: //T_LONG
				sbTmp.AppendC(UTF8STRC("long["));
				sbTmp2.AppendC(UTF8STRC("long[]"));
				break;
			default:
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// newarray invalid type: "));
				sb->AppendU16(codePtr[1]);
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			sbTmp.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sbTmp.AppendUTF8Char(']');
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			env->stackTypes->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
			codePtr += 2;
			break;
		case 0xBD: //anewarray
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// anewarray stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			val = ReadMUInt16(&codePtr[1]);
			sbTmp.ClearStr();
			this->ClassNameString(val, sbTmp);
			sbTmp2.ClearStr();
			sbTmp2.AppendC(UTF8STRC("new "));
			this->AppendCodeClassName(sbTmp2, sbTmp.ToString(), env->importList, env->packageName);
			sbTmp.AppendC(UTF8STRC("[]"));
			sbTmp2.AppendUTF8Char('[');
			sbTmp2.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sbTmp2.AppendUTF8Char(']');
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stacks->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
			env->stackTypes->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			codePtr += 3;
			break;
		case 0xBE: //arraylength
			if (env->stacks->GetCount() == 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// arraylength Stack error: stack count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			sbTmp2.ClearStr();
			sbTmp2.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sbTmp2.AppendC(UTF8STRC(".length"));
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stacks->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
			env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
			codePtr++;
			break;
		case 0xBF: //athrow
			if (env->stacks->GetCount() == 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// athrow Stack error: stack count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("throw "));
			sb->AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sb->AppendC(UTF8STRC(";"));
			AppendLineNum(sb, env, codePtr);
			sb->AppendC(UTF8STRC("\r\n"));
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->endPtr = codePtr + 1;
			return EndType::Throw;
		case 0xC0: //checkcast
			if (env->stacks->GetCount() == 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// checkcast Stack error: stack count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			val = ReadMUInt16(&codePtr[1]);
			sbTmp.ClearStr();
			this->ClassNameString(val, sbTmp);
			sbTmp2.ClearStr();
			sbTmp2.AppendUTF8Char('(');
			this->AppendCodeClassName(sbTmp2, sbTmp.ToString(), env->importList, env->packageName);
			sbTmp2.AppendUTF8Char(')');
			sbTmp2.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stacks->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
			env->stackTypes->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			codePtr += 3;
			break;
		case 0xC1: //instanceof
			val = ReadMUInt16(&codePtr[1]);
			sbTmp.ClearStr();
			this->ClassNameString(val, sbTmp);
			sbTmp2.ClearStr();
			sbTmp2.AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sbTmp2.AppendC(UTF8STRC(" instanceof "));
			this->AppendCodeClassName(sbTmp2, sbTmp.ToString(), env->importList, env->packageName);
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stacks->Add(Text::String::New(sbTmp2.ToString(), sbTmp2.GetLength()));
			env->stackTypes->Add(Text::String::New(UTF8STRC("boolean")));
			codePtr += 3;
			break;
		case 0xC2: //monitorenter
			if (env->stacks->GetCount() == 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// monitorenter Stack error: stack count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("synchronized ("));
			sb->AppendOpt(env->stacks->GetItem(env->stacks->GetCount() - 1));
			sb->AppendC(UTF8STRC(")\r\n"));
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("{\r\n"));
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			lev++;
			codePtr++;
			break;
		case 0xC3: //monitorexit
			if (env->stacks->GetCount() == 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// monitorexit Stack error: stack count = "));
				sb->AppendUIntOS(env->stacks->GetCount());
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			lev--;
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("}\r\n"));
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			codePtr++;
			break;
		case 0xC6: //ifnull
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// ifnull stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				env->stacks->Add(Text::String::New(UTF8STRC("null")));
				env->stackTypes->Add(Text::String::New(UTF8STRC("java.lang.Object")));
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + ReadMInt16(&codePtr[1]), CondType::EQ, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0xC7: //ifnonnull
			if (env->stacks->GetCount() <= 0)
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("// ifnonnull stack invalid"));
				sb->AppendC(UTF8STRC("\r\n"));
				return EndType::Error;
			}
			else
			{
				env->stacks->Add(Text::String::New(UTF8STRC("null")));
				env->stackTypes->Add(Text::String::New(UTF8STRC("java.lang.Object")));
				EndType et = this->DecompileCondBranch(codePtr + 3, codePtr + ReadMInt16(&codePtr[1]), CondType::NE, env, lev, sb);
				if (et == EndType::Error)
				{
					return et;
				}
				codePtr = env->endPtr;
			}
			break;
		case 0xC8: //goto_w
			env->endPtr = codePtr + ReadMInt32(&codePtr[1]);
			return EndType::Goto;
		default:
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("// Unsupported opcode "));
			sb->AppendHex8(codePtr[0]);
			sb->AppendC(UTF8STRC("\r\n"));
			return EndType::Error;
		}
	}
	env->endPtr = codePtr;
	return EndType::CodeEnd;
}

void IO::Java::JavaClass::DecompileLDC(UInt16 index, NN<IO::Java::JavaClass::DecompileEnv> env) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	UnsafeArray<UInt8> ptr;
	if (index == 0 || index >= this->constPoolCnt || !this->constPool.SetTo(constPool) || !constPool[index].SetTo(ptr))
	{
		return;
	}
	Text::StringBuilderUTF8 sb;
	if (ptr[0] == 3)
	{
		sb.AppendU32(ReadMUInt32(&ptr[1]));
		env->stacks->Add(Text::String::New(sb.ToString(), sb.GetLength()));
		env->stackTypes->Add(Text::String::New(UTF8STRC("int")));
	}
	else if (ptr[0] == 4)
	{
		Text::SBAppendF32(sb, ReadMFloat(&ptr[1]));
		env->stacks->Add(Text::String::New(sb.ToString(), sb.GetLength()));
		env->stackTypes->Add(Text::String::New(UTF8STRC("float")));
	}
	else if (ptr[0] == 5)
	{
		sb.AppendU64(ReadMUInt64(&ptr[1]));
		env->stacks->Add(Text::String::New(sb.ToString(), sb.GetLength()));
		env->stackTypes->Add(Text::String::New(UTF8STRC("long")));
	}
	else if (ptr[0] == 6)
	{
		sb.AppendDouble(ReadMDouble(&ptr[1]));
		env->stacks->Add(Text::String::New(sb.ToString(), sb.GetLength()));
		env->stackTypes->Add(Text::String::New(UTF8STRC("double")));
	}
	else if (ptr[0] == 7) //Class
	{
		UInt16 sindex = ReadMUInt16(&ptr[1]);
		UInt16 strLen;
		if (constPool[sindex].SetTo(ptr) && ptr[0] == 1)
		{
			strLen = ReadMUInt16(&ptr[1]);
			Text::StringBuilderUTF8 sbTmp;
			sbTmp.AppendC(ptr + 3, strLen);
			sbTmp.Replace('/', '.');
			this->AppendCodeClassName(sb, sbTmp.ToString(), env->importList, env->packageName);
			sb.AppendC(UTF8STRC(".class"));
			env->stacks->Add(Text::String::New(sb.ToString(), sb.GetLength()));
			env->stackTypes->Add(Text::String::New(UTF8STRC("java.lang.Class")));
		}
	}
	else if (ptr[0] == 8) //String
	{
		UInt16 sindex = ReadMUInt16(&ptr[1]);
		UInt16 strLen;
		if (constPool[sindex].SetTo(ptr) && ptr[0] == 1)
		{
			strLen = ReadMUInt16(&ptr[1]);
			sb.AppendC(ptr + 3, strLen);
			env->stacks->Add(Text::JSText::ToNewJSTextDQuote(sb.ToString()));
			env->stackTypes->Add(Text::String::New(UTF8STRC("java.lang.String")));
		}
	}
}

void IO::Java::JavaClass::DecompileStore(UInt16 index, NN<IO::Java::JavaClass::DecompileEnv> env, UIntOS lev, NN<Text::StringBuilderUTF8> sb, UIntOS codeOfst) const
{
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	AppendIndent(sb, lev);
	if (env->stacks->GetCount() <= 0)
	{
		sb->AppendC(UTF8STRC("// Store stack is empty\r\n"));
		return;
	}
	NN<Text::String> st;
	if (!env->localTypes[index].SetTo(st))
	{
		sptr = this->GetLVType(sbuff, index, env->method, codeOfst, env->importList, env->packageName);
		env->localTypes[index] = st = Text::String::NewP(sbuff, sptr);
		this->AppendCodeClassName(sb, st->v, env->importList, env->packageName);
		sb->AppendUTF8Char(' ');
	}
	sptr = this->GetLVName(sbuff, index, env->method, codeOfst);
	sb->AppendC(sbuff, (UIntOS)(sptr - sbuff));
	sb->AppendC(UTF8STRC(" = "));
	NN<Text::String> s = Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - 1));
	if (st->Equals(UTF8STRC("boolean")))
	{
		if (s->Equals(UTF8STRC("0")))
		{
			sb->AppendC(UTF8STRC("false"));
		}
		else if (s->Equals(UTF8STRC("1")))
		{
			sb->AppendC(UTF8STRC("true"));
		}
		else
		{
			sb->Append(s);
		}
	}
	else
	{
		sb->Append(s);
	}
	sb->AppendC(UTF8STRC(";"));
	AppendLineNum(sb, env, env->codeStart + codeOfst - 1);
	sb->AppendC(UTF8STRC("\r\n"));
	env->stackTypes->RemoveAndReleaseLast();
	env->stacks->RemoveAndReleaseLast();
}

IO::Java::JavaClass::EndType IO::Java::JavaClass::DecompileCondBranch(UnsafeArray<const UInt8> codePtr, UnsafeArray<const UInt8> codeEnd, CondType ct, NN<IO::Java::JavaClass::DecompileEnv> env, UIntOS lev, NN<Text::StringBuilderUTF8> sb) const
{
	if (codePtr > codeEnd)
	{
		Text::StringBuilderUTF8 sbTmp;
		UIntOS initStackCnt = env->stacks->GetCount();
		if (initStackCnt > env->method->maxStacks)
		{
			sb->AppendC(UTF8STRC("//Stack overflow\r\n"));
			return EndType::Error;
		}
		EndType et = DecompileCode(codeEnd, codePtr - 3, env, lev + 1, sbTmp);
		if (et == EndType::Error)
		{
			sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
			return et;
		}
		if (initStackCnt + 1 == env->stacks->GetCount() && (et == EndType::Return || et == EndType::Throw || et == EndType::CodeEnd))
		{
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("while ("));
			AppendCond(sb, env, env->stacks->GetCount() - 2, ct, false);
			sb->AppendC(UTF8STRC(")\r\n"));
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("{\r\n"));
			sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("}\r\n"));
			env->stacks->RemoveAndReleaseLast();
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->endPtr = codePtr;
			return et;
		}
		else if (initStackCnt + 2 == env->stacks->GetCount() && (et == EndType::CodeEnd))
		{
			env->stacks->RemoveAndReleaseLast();
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("while ("));
			AppendCond(sb, env, env->stacks->GetCount() - 2, ct, false);
			sb->AppendC(UTF8STRC(")\r\n"));
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("{\r\n"));
			sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("}\r\n"));
			env->stacks->RemoveAndReleaseLast();
			env->stacks->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->stackTypes->RemoveAndReleaseLast();
			env->endPtr = codePtr;
			return et;
		}
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("// CondBranch: unknown type2: Stacks = "));
		sb->AppendUIntOS(initStackCnt);
		sb->AppendC(UTF8STRC(", "));
		sb->AppendUIntOS(env->stacks->GetCount());
		sb->AppendC(UTF8STRC(", et = "));
		sb->Append(EndTypeGetName(et));
		sb->AppendC(UTF8STRC("\r\n"));
		sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
		return EndType::Error;
	}
	else if (codePtr == codeEnd)
	{
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("if ("));
		AppendCond(sb, env, env->stacks->GetCount() - 2, ct, true);
		sb->AppendC(UTF8STRC(")\r\n"));
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("{\r\n"));
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("}\r\n"));
		env->stacks->RemoveAndReleaseLast();
		env->stacks->RemoveAndReleaseLast();
		env->stackTypes->RemoveAndReleaseLast();
		env->stackTypes->RemoveAndReleaseLast();
		env->endPtr = codePtr;
		return EndType::CodeEnd;
	}
	Text::StringBuilderUTF8 sbTmp;
	UIntOS initStackCnt = env->stacks->GetCount();
	EndType et = DecompileCode(codePtr, codeEnd, env, lev + 1, sbTmp);
	if (et == EndType::Error)
	{
		sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
		return et;
	}
	if (initStackCnt + 1 == env->stacks->GetCount() && et == EndType::Goto && sbTmp.GetLength() == 0)
	{
		et = DecompileCode(codeEnd, env->endPtr, env, lev + 1, sbTmp);
		if (et == EndType::Error)
		{
			sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
			return et;
		}
		else if (et == EndType::CodeEnd && initStackCnt + 2 == env->stacks->GetCount() && sbTmp.GetLength() == 0)
		{
			sbTmp.ClearStr();
			sbTmp.AppendUTF8Char('(');
			AppendCond(sbTmp, env, initStackCnt - 2, ct, true);
			sbTmp.AppendUTF8Char(')');
			sbTmp.AppendUTF8Char('?');
			sbTmp.AppendOpt(env->stacks->GetItem(initStackCnt + 0));
			sbTmp.AppendUTF8Char(':');
			sbTmp.AppendOpt(env->stacks->GetItem(initStackCnt + 1));
			OPTSTR_DEL(env->stacks->RemoveAt(initStackCnt + 1));
			OPTSTR_DEL(env->stacks->RemoveAt(initStackCnt + 0));
			OPTSTR_DEL(env->stacks->RemoveAt(initStackCnt - 1));
			OPTSTR_DEL(env->stacks->RemoveAt(initStackCnt - 2));
			OPTSTR_DEL(env->stackTypes->RemoveAt(initStackCnt + 0));
			OPTSTR_DEL(env->stackTypes->RemoveAt(initStackCnt - 1));
			OPTSTR_DEL(env->stackTypes->RemoveAt(initStackCnt - 2));
			env->stacks->Add(Text::String::New(sbTmp.ToString(), sbTmp.GetLength()));
			return EndType::CodeEnd;
		}
	}
	else if (initStackCnt == env->stacks->GetCount() && et == EndType::Goto)
	{
		if (env->endPtr < codePtr)
		{
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("while ("));
			AppendCond(sb, env, env->stacks->GetCount() - 2, ct, true);
			sb->AppendC(UTF8STRC(")\r\n"));
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("{\r\n"));
			sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
			AppendIndent(sb, lev);
			sb->AppendC(UTF8STRC("}\r\n"));
			OPTSTR_DEL(env->stacks->RemoveAt(initStackCnt - 1));
			OPTSTR_DEL(env->stacks->RemoveAt(initStackCnt - 2));
			OPTSTR_DEL(env->stackTypes->RemoveAt(initStackCnt - 1));
			OPTSTR_DEL(env->stackTypes->RemoveAt(initStackCnt - 2));
			env->endPtr = codeEnd;
			return EndType::CodeEnd;
		}
		else
		{
			Text::StringBuilderUTF8 sbTmp2;
			et = DecompileCode(codeEnd, env->endPtr, env, lev + 1, sbTmp2);
			if (et == EndType::Error)
			{
				sb->AppendC(sbTmp2.ToString(), sbTmp2.GetLength());
				return et;
			}
			else if (et == EndType::CodeEnd && initStackCnt == env->stacks->GetCount())
			{
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("if ("));
				AppendCond(sb, env, env->stacks->GetCount() - 2, ct, true);
				sb->AppendC(UTF8STRC(")\r\n"));
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("{\r\n"));
				sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("}\r\n"));
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("else\r\n"));
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("{\r\n"));
				sb->AppendC(sbTmp2.ToString(), sbTmp2.GetLength());
				AppendIndent(sb, lev);
				sb->AppendC(UTF8STRC("}\r\n"));
				OPTSTR_DEL(env->stacks->RemoveAt(initStackCnt - 1));
				OPTSTR_DEL(env->stacks->RemoveAt(initStackCnt - 2));
				OPTSTR_DEL(env->stackTypes->RemoveAt(initStackCnt - 1));
				OPTSTR_DEL(env->stackTypes->RemoveAt(initStackCnt - 2));
				return EndType::CodeEnd;
			}
		}
	}
	else if (initStackCnt == env->stacks->GetCount() && (et == EndType::Return || et == EndType::Throw || et == EndType::CodeEnd))
	{
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("if ("));
		AppendCond(sb, env, env->stacks->GetCount() - 2, ct, true);
		sb->AppendC(UTF8STRC(")\r\n"));
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("{\r\n"));
		sb->AppendC(sbTmp.ToString(), sbTmp.GetLength());
		AppendIndent(sb, lev);
		sb->AppendC(UTF8STRC("}\r\n"));
		env->stacks->RemoveAndReleaseLast();
		env->stacks->RemoveAndReleaseLast();
		env->stackTypes->RemoveAndReleaseLast();
		env->stackTypes->RemoveAndReleaseLast();
		env->endPtr = codeEnd;
		return et;
	}

	AppendIndent(sb, lev);
	sb->AppendC(UTF8STRC("// CondBranch: unknown type: Stacks = "));
	sb->AppendUIntOS(initStackCnt);
	sb->AppendC(UTF8STRC(", "));
	sb->AppendUIntOS(env->stacks->GetCount());
	sb->AppendC(UTF8STRC(", et = "));
	sb->Append(EndTypeGetName(et));
	sb->AppendC(UTF8STRC("\r\n"));
	return EndType::Error;
}

UnsafeArrayOpt<UTF8Char> IO::Java::JavaClass::DecompileMethod(UInt16 methodIndex, UnsafeArray<UTF8Char> nameBuff, OutParam<UInt16> classIndex, UnsafeArray<UTF8Char> retType, NN<IO::Java::JavaClass::DecompileEnv> env, NN<Text::StringBuilderUTF8> sb) const
{
	UnsafeArray<UnsafeArrayOpt<UInt8>> constPool;
	if (methodIndex == 0 || methodIndex >= this->constPoolCnt || !this->constPool.SetTo(constPool))
	{
		sb->AppendC(UTF8STRC("// method index out of range: "));
		sb->AppendU16(methodIndex);
		sb->AppendC(UTF8STRC("\r\n"));
		return nullptr;
	}
	UnsafeArray<UInt8> constPtr;
	if (!constPool[methodIndex].SetTo(constPtr))
	{
		sb->AppendC(UTF8STRC("// method constPool is not used: "));
		sb->AppendU16(methodIndex);
		sb->AppendC(UTF8STRC("\r\n"));
		return nullptr;
	}
	else if (constPtr[0] == 10) //methodRef
	{
	}
	else if (constPtr[0] == 11) //interfaceMethodRef
	{
	}
	else
	{
		sb->AppendC(UTF8STRC("// method constPool is not supported: "));
		sb->AppendU16(methodIndex);
		sb->AppendC(UTF8STRC("\r\n"));
		return nullptr;
	}

	classIndex.Set(ReadMUInt16(&constPtr[1]));
	UInt16 nameTypeIndex = ReadMUInt16(&constPtr[3]);
	if (!constPool[nameTypeIndex].SetTo(constPtr) || constPtr[0] != 12)
	{
		sb->AppendC(UTF8STRC("// method constPool is not nameAndType: "));
		sb->AppendU16(constPtr[0]);
		sb->AppendC(UTF8STRC("\r\n"));
		return nullptr;
	}

	retType[0] = 0;
	UIntOS paramCnt = 0;
	UInt8 c;
	UnsafeArray<UTF8Char> sptr;
	UTF8Char params[32];
	this->GetConstUTF8(nameBuff, ReadMUInt16(&constPtr[3]));
	sptr = nameBuff;
	if (sptr[0] != '(')
	{
		sb->AppendC(UTF8STRC("// method type is not valid: "));
		sb->AppendU16(ReadMUInt16(&constPtr[3]));
		sb->AppendC(UTF8STRC("\r\n"));
		return nullptr;
	}

	sptr++;
	while (true)
	{
		c = *sptr++;
		if (c == 0)
		{
			break;
		}
		else if (c == ')')
		{
			c = *sptr;
			if (c != 'V' && c != 0)
			{
				Text::StringBuilderUTF8 sbTmp;
				JavaUtil::TypeString(sbTmp, sptr, nullptr, nullptr);
				Text::StrConcatC(retType, sbTmp.ToString(), sbTmp.GetLength());
			}
			break;
		}
		else if (c == 'L')
		{
			params[paramCnt] = c;
			paramCnt++;
			while (true)
			{
				c = *sptr++;
				if (c == 0)
				{
					sptr--;
					break;
				}
				else if (c == ';')
				{
					break;
				}
			}
		}
		else if (c == '[')
		{

		}
		else
		{
			params[paramCnt] = c;
			paramCnt++;
		}
	}
	
	if (paramCnt > env->stacks->GetCount())
	{
		sb->AppendC(UTF8STRC("// invokespecial Stack error: paramCnt = "));
		sb->AppendUIntOS(paramCnt);
		sb->AppendC(UTF8STRC(", stack count = "));
		sb->AppendUIntOS(env->stacks->GetCount());
		sb->AppendC(UTF8STRC("\r\n"));
		return nullptr;
	}

	UIntOS i;
	NN<Text::String> paramStr;
	sb->AppendUTF8Char('(');
	i = 0;
	while (i < paramCnt)
	{
		if (i > 0)
		{
			sb->AppendC(UTF8STRC(", "));
		}
		paramStr = Text::String::OrEmpty(env->stacks->GetItem(env->stacks->GetCount() - paramCnt + i));
		if (params[i] == 'Z') //boolean
		{
			if (paramStr->Equals(UTF8STRC("1")))
			{
				sb->AppendC(UTF8STRC("true"));
			}
			else if (paramStr->Equals(UTF8STRC("0")))
			{
				sb->AppendC(UTF8STRC("false"));
			}
			else
			{
				sb->Append(paramStr);
			}
		}
		else if (params[i] == 'C') //char
		{
			UTF8Char sbuff[32];
			UTF8Char sbuff2[32];
			UnsafeArray<UTF8Char> sptr;
			UInt32 c;
			if (paramStr->ToUInt32(c))
			{
				Text::StrWriteChar(sbuff, (UTF32Char)c)[0] = 0;
				sptr = Text::JSText::ToJSText(sbuff2, sbuff);
				sb->AppendC(sbuff2, (UIntOS)(sptr - sbuff2));
			}
			else
			{
				sb->Append(paramStr);
			}
		}
		else
		{
			sb->Append(paramStr);
		}
		i++;
	}
	sb->AppendUTF8Char(')');
	i = env->stacks->GetCount() - paramCnt;
	while (env->stacks->GetCount() > i)
	{
		env->stacks->RemoveAndReleaseLast();
		env->stackTypes->RemoveAndReleaseLast();
	}
	return this->GetConstUTF8(nameBuff, ReadMUInt16(&constPtr[1]));
}

Optional<IO::Java::JavaClass> IO::Java::JavaClass::ParseFile(Text::CStringNN fileName)
{
	Optional<IO::Java::JavaClass> cls = nullptr;
	UInt64 fileLen;
	IO::FileStream fs(fileName, IO::FileMode::ReadOnly, IO::FileShare::DenyNone, IO::FileStream::BufferType::Normal);
	fileLen = fs.GetLength();
	if (fileLen >= 26 && fileLen <= 1048576)
	{
		Data::ByteBuffer buff((UIntOS)fileLen);
		if (fs.Read(buff) == fileLen)
		{
			cls = ParseBuff(fileName, buff);
		}
	}
	return cls;
}

Optional<IO::Java::JavaClass> IO::Java::JavaClass::ParseBuff(NN<Text::String> sourceName, Data::ByteArrayR buff)
{
	if (buff.GetSize() < 26)
	{
		return nullptr;
	}
	if (ReadMUInt32(&buff[0]) != 0xCAFEBABE)
	{
		return nullptr;
	}
	NN<IO::Java::JavaClass> cls;
	NEW_CLASSNN(cls, IO::Java::JavaClass(sourceName, buff));
	return cls;
}

Optional<IO::Java::JavaClass> IO::Java::JavaClass::ParseBuff(Text::CStringNN sourceName, Data::ByteArrayR buff)
{
	if (buff.GetSize() < 26)
	{
		return nullptr;
	}
	if (ReadMUInt32(&buff[0]) != 0xCAFEBABE)
	{
		return nullptr;
	}
	NN<IO::Java::JavaClass> cls;
	NEW_CLASSNN(cls, IO::Java::JavaClass(sourceName, buff));
	return cls;
}

Text::CStringNN IO::Java::JavaClass::EndTypeGetName(EndType et)
{
	switch (et)
	{
	case EndType::Error:
		return CSTR("Error");
	case EndType::CodeEnd:
		return CSTR("CodeEnd");
	case EndType::Return:
		return CSTR("Return");
	case EndType::Goto:
		return CSTR("Goto");
	case EndType::Throw:
		return CSTR("Throw");
	default:
		return CSTR("Unknown");
	}
}
