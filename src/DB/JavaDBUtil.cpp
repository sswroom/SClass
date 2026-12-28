#include "Stdafx.h"
#include "Data/StringMapNative.hpp"
#include "DB/DBReader.h"
#include "DB/JavaDBUtil.h"
#include "DB/MSSQLConn.h"
#include "DB/PostgreSQLTCPConn.h"
#include "DB/SQLiteFile.h"
#include "Net/MySQLTCPClient.h"
#include "Net/SocketUtil.h"
#include "Text/JavaText.h"
#include "Text/JSText.h"

#define LOGPREFIX CSTR("DB:")

NN<Text::String> DB::JavaDBUtil::AppendFieldAnno(NN<Text::StringBuilderUTF8> sb, NN<DB::ColDef> colDef, NN<Data::StringMapNative<Bool>> importMap)
{
	if (colDef->IsPK())
	{
		importMap->Put(CSTR("jakarta.persistence.Id"), true);
		sb->AppendC(UTF8STRC("\t@Id\r\n"));
		if (colDef->IsAutoInc())
		{
			sb->AppendC(UTF8STRC("\t@GeneratedValue(strategy = GenerationType.IDENTITY)\r\n"));
			importMap->Put(CSTR("jakarta.persistence.GeneratedValue"), true);
			importMap->Put(CSTR("jakarta.persistence.GenerationType"), true);
		}
	}
	if (colDef->GetColName()->HasUpperCase())
	{
		importMap->Put(CSTR("jakarta.persistence.Column"), true);
		sb->AppendC(UTF8STRC("\t@Column(name="));
		NN<Text::String> s = Text::JSText::ToNewJSTextDQuote(colDef->GetColName()->ToCString());
		sb->Append(s);
		s->Release();
		sb->AppendC(UTF8STRC(")\r\n"));
		return colDef->GetColName()->ToNewLower();
	}
	else
	{
		return colDef->GetColName()->Clone();
	}
}

void DB::JavaDBUtil::AppendFieldDef(NN<Text::StringBuilderUTF8> sb, NN<DB::ColDef> col, NN<Text::String> colName, NN<Data::StringMapNative<Bool>> importMap)
{
	sb->AppendC(UTF8STRC("\tprivate "));
	DB::DBUtil::ColType colType = col->GetColType();
	if (colType == DB::DBUtil::ColType::CT_Vector)
	{
		importMap->Put(CSTR("org.locationtech.jts.geom.Geometry"), true);
	}
	else if (colType == DB::DBUtil::ColType::CT_DateTime || colType == DB::DBUtil::ColType::CT_DateTimeTZ)
	{
		importMap->Put(CSTR("java.sql.Timestamp"), true);
	}
	else if (colType == DB::DBUtil::ColType::CT_Date)
	{
		importMap->Put(CSTR("java.sql.Date"), true);
	}
	sb->Append(Text::JavaText::GetJavaTypeName(colType, col->IsNotNull()));
	sb->AppendUTF8Char(' ');
	Text::JavaText::ToJavaName(sb, colName->v, false);
	sb->AppendC(UTF8STRC(";\r\n"));
}

void DB::JavaDBUtil::AppendConstrHdr(NN<Text::StringBuilderUTF8> sb, NN<DB::ColDef> col, NN<Text::String> colName, Bool isLast)
{
	sb->Append(Text::JavaText::GetJavaTypeName(col->GetColType(), col->IsNotNull()));
	sb->AppendUTF8Char(' ');
	Text::JavaText::ToJavaName(sb, colName->v, false);
	if (!isLast)
	{
		sb->AppendC(UTF8STRC(", "));
	}
}

void DB::JavaDBUtil::AppendConstrItem(NN<Text::StringBuilderUTF8> sb, NN<Text::String> colName)
{
	sb->AppendC(UTF8STRC("\t\tthis."));
	Text::JavaText::ToJavaName(sb, colName->v, false);
	sb->AppendC(UTF8STRC(" = "));
	Text::JavaText::ToJavaName(sb, colName->v, false);
	sb->AppendC(UTF8STRC(";\r\n"));
}

void DB::JavaDBUtil::AppendGetterSetter(NN<Text::StringBuilderUTF8> sb, NN<DB::ColDef> col, NN<Text::String> colName)
{
	sb->AppendC(UTF8STRC("\r\n"));
	sb->AppendC(UTF8STRC("\tpublic "));
	sb->Append(Text::JavaText::GetJavaTypeName(col->GetColType(), col->IsNotNull()));
	if (col->GetColType() == DB::DBUtil::CT_Bool)
	{
		sb->AppendC(UTF8STRC(" is"));
	}
	else
	{
		sb->AppendC(UTF8STRC(" get"));
	}
	Text::JavaText::ToJavaName(sb, colName->v, true);
	sb->AppendC(UTF8STRC("() {\r\n"));
	sb->AppendC(UTF8STRC("\t\treturn this."));
	Text::JavaText::ToJavaName(sb, colName->v, false);
	sb->AppendC(UTF8STRC(";\r\n"));
	sb->AppendC(UTF8STRC("\t}\r\n"));
	sb->AppendC(UTF8STRC("\r\n"));
	sb->AppendC(UTF8STRC("\tpublic void set"));
	Text::JavaText::ToJavaName(sb, colName->v, true);
	sb->AppendUTF8Char('(');
	sb->Append(Text::JavaText::GetJavaTypeName(col->GetColType(), col->IsNotNull()));
	sb->AppendUTF8Char(' ');
	Text::JavaText::ToJavaName(sb, colName->v, false);
	sb->AppendC(UTF8STRC(") {\r\n"));
	sb->AppendC(UTF8STRC("\t\tthis."));
	Text::JavaText::ToJavaName(sb, colName->v, false);
	sb->AppendC(UTF8STRC(" = "));
	Text::JavaText::ToJavaName(sb, colName->v, false);
	sb->AppendC(UTF8STRC(";\r\n"));
	sb->AppendC(UTF8STRC("\t}\r\n"));
}

void DB::JavaDBUtil::AppendEqualsItem(NN<Text::StringBuilderUTF8> sb, NN<DB::ColDef> col, NN<Text::String> colName, NN<Text::String> clsName, Bool isLast)
{
	Bool isObj = true;
	if (col->IsNotNull())
	{
		switch (col->GetColType())
		{
		case DB::DBUtil::CT_Bool:
		case DB::DBUtil::CT_Byte:
		case DB::DBUtil::CT_Int16:
		case DB::DBUtil::CT_UInt16:
		case DB::DBUtil::CT_UInt32:
		case DB::DBUtil::CT_Int32:
		case DB::DBUtil::CT_Int64:
		case DB::DBUtil::CT_UInt64:
		case DB::DBUtil::CT_Double:
		case DB::DBUtil::CT_Float:
		case DB::DBUtil::CT_Decimal:
			isObj = false;
			break;
		case DB::DBUtil::CT_UTF8Char:
		case DB::DBUtil::CT_UTF16Char:
		case DB::DBUtil::CT_UTF32Char:
		case DB::DBUtil::CT_VarUTF8Char:
		case DB::DBUtil::CT_VarUTF16Char:
		case DB::DBUtil::CT_VarUTF32Char:
		case DB::DBUtil::CT_UUID:
		case DB::DBUtil::CT_Date:
		case DB::DBUtil::CT_DateTime:
		case DB::DBUtil::CT_DateTimeTZ:
		case DB::DBUtil::CT_Binary:
		case DB::DBUtil::CT_Vector:
		case DB::DBUtil::CT_Unknown:
		default:
			break;
		}
	}
	if (isObj)
	{
		sb->AppendC(UTF8STRC("Objects.equals("));
		Text::JavaText::ToJavaName(sb, colName->v, false);
		sb->AppendC(UTF8STRC(", "));
		Text::JavaText::ToJavaName(sb, clsName->v, false);
		sb->AppendUTF8Char('.');
		Text::JavaText::ToJavaName(sb, colName->v, false);
		sb->AppendUTF8Char(')');
	}
	else
	{
		Text::JavaText::ToJavaName(sb, colName->v, false);
		sb->AppendC(UTF8STRC(" == "));
		Text::JavaText::ToJavaName(sb, clsName->v, false);
		sb->AppendUTF8Char('.');
		Text::JavaText::ToJavaName(sb, colName->v, false);
	}
	if (!isLast)
	{
		sb->AppendC(UTF8STRC(" && "));
	}
}

void DB::JavaDBUtil::AppendHashCodeItem(NN<Text::StringBuilderUTF8> sb, NN<Text::String> colName, Bool isLast)
{
	Text::JavaText::ToJavaName(sb, colName->v, false);
	if (!isLast)
	{
		sb->AppendC(UTF8STRC(", "));
	}
}

void DB::JavaDBUtil::AppendFieldOrderItem(NN<Text::StringBuilderUTF8> sb, NN<Text::String> colName, Bool isLast)
{
	sb->AppendC(UTF8STRC("\t\t\""));
	Text::JavaText::ToJavaName(sb, colName->v, false);
	if (isLast)
	{
		sb->AppendC(UTF8STRC("\"\r\n"));
	}
	else
	{
		sb->AppendC(UTF8STRC("\",\r\n"));
	}
}

Optional<DB::DBTool> DB::JavaDBUtil::OpenJDBC(NN<Text::String> url, Optional<Text::String> username, Optional<Text::String> password, NN<IO::LogTool> log, NN<Net::TCPClientFactory> clif)
{
	if (!url->StartsWith(UTF8STRC("jdbc:")))
	{
		return nullptr;
	}
	if (url->StartsWith(5, UTF8STRC("sqlite:")))
	{
		return DB::SQLiteFile::CreateDBTool(url->ToCString().Substring(12), log, LOGPREFIX);
	}
	else if (url->StartsWith(5, UTF8STRC("sqlserver://")))
	{
		Text::StringBuilderUTF8 sb;
		Text::PString sarr[2];
		Text::PString sarr2[2];
		UIntOS scnt;
		UIntOS scnt2;
		Bool encrypt = false;
		UInt16 port = 1433;
		Text::CString dbName = nullptr;
		sb.AppendC(&url->v[17], url->leng - 17);
		sarr[1] = sb;
		scnt = Text::StrSplitP(sarr, 2, sarr[1], ';');
		scnt2 = Text::StrSplitP(sarr2, 2, sarr[0], ':');
		if (scnt2 == 2)
		{
			if (!Text::StrToUInt16(sarr2[1].v, port))
			{
				return nullptr;
			}
		}
		while (scnt == 2)
		{
			scnt = Text::StrSplitP(sarr, 2, sarr[1], ';');
			if (Text::StrStartsWithICaseC(sarr[0].v, sarr[0].leng, UTF8STRC("databaseName=")))
			{
				dbName = sarr[0].ToCString().Substring(13);
			}
			else if (Text::StrStartsWithICaseC(sarr[0].v, sarr[0].leng, UTF8STRC("encrypt=true")))
			{
				encrypt = true;
			}
		}
		return MSSQLConn::CreateDBToolTCP(sarr2[0].ToCString(), port, encrypt, dbName, OPTSTR_CSTR(username), OPTSTR_CSTR(password), log, LOGPREFIX);
	}

	UIntOS prefixLen;
	UInt16 defaultPort;
	Bool isPostgreSQL;
	if (url->StartsWith(5, UTF8STRC("postgresql://")))
	{
		prefixLen = 18;
		defaultPort = 5432;
		isPostgreSQL = true;
	}
	else if (url->StartsWith(5, UTF8STRC("mysql://")))
	{
		prefixLen = 13;
		defaultPort = 3306;
		isPostgreSQL = false;
	}
	else
	{
		return nullptr;
	}

	Text::StringBuilderUTF8 sb;
	Text::PString urlParts[2];
	sb.AppendC(&url->v[prefixLen], url->leng - prefixLen);
	urlParts[1] = sb;
	UIntOS partCnt = Text::StrSplitP(urlParts, 2, urlParts[1], '/');
	Text::PString hostPort = urlParts[0];
	Text::PString databasePart;
	Bool hasDatabase = partCnt == 2;
	if (hasDatabase)
	{
		databasePart = urlParts[1];
		UIntOS queryPos = databasePart.IndexOf('?');
		if (queryPos != INVALID_INDEX)
		{
			databasePart.TrimToLength(queryPos);
		}
	}
	else
	{
		UIntOS queryPos = hostPort.IndexOf('?');
		if (queryPos != INVALID_INDEX)
		{
			hostPort.TrimToLength(queryPos);
		}
	}
	if (hostPort.leng == 0)
	{
		return nullptr;
	}

	UInt16 port = defaultPort;
	Text::PString hostPart;
	if (hostPort.v[0] == '[')
	{
		UIntOS closePos = hostPort.IndexOf(']');
		if (closePos == INVALID_INDEX || closePos == 1)
		{
			return nullptr;
		}
		hostPart = Text::PString(hostPort.v + 1, closePos - 1);
		if (closePos + 1 < hostPort.leng)
		{
			if (hostPort.v[closePos + 1] != ':' || !Text::PString(hostPort.v + closePos + 2, hostPort.leng - closePos - 2).ToUInt16(port) || port == 0)
			{
				return nullptr;
			}
		}
	}
	else
	{
		UIntOS colonPos = hostPort.IndexOf(':');
		if (colonPos != INVALID_INDEX)
		{
			if (hostPort.IndexOf(':', colonPos + 1) != INVALID_INDEX || !Text::PString(hostPort.v + colonPos + 1, hostPort.leng - colonPos - 1).ToUInt16(port) || port == 0)
			{
				return nullptr;
			}
			hostPart = Text::PString(hostPort.v, colonPos);
		}
		else
		{
			hostPart = hostPort;
		}
	}
	if (hostPart.leng == 0)
	{
		return nullptr;
	}

	NN<Text::String> host = Text::String::New(hostPart.v, hostPart.leng);
	Optional<Text::String> database = nullptr;
	if (hasDatabase)
	{
		database = Text::String::New(databasePart.v, databasePart.leng);
	}
	if (isPostgreSQL)
	{
		NN<Text::String> dbName;
		if (!database.SetTo(dbName))
		{
			dbName = Text::String::NewEmpty();
		}
		Optional<DB::DBTool> db = DB::PostgreSQLTCPConn::CreateDBTool(clif, host->ToCString(), port, dbName->ToCString(), OPTSTR_CSTR(username), OPTSTR_CSTR(password), log, LOGPREFIX, false);
		if (database.IsNull())
		{
			dbName->Release();
		}
		host->Release();
		OPTSTR_DEL(database);
		return db;
	}
	else
	{
		NN<Text::String> userName;
		NN<Text::String> pwd;
		if (!username.SetTo(userName) || !password.SetTo(pwd))
		{
			host->Release();
			OPTSTR_DEL(database);
			if (log->HasHandler())
			{
				log->LogMessage(CSTR("DB: MySQL JDBC URL requires a username and password"), IO::LogHandler::LogLevel::Error);
			}
			return nullptr;
		}
		Bool utf8mb4 = false;
		UIntOS i = url->IndexOf(CSTR("characterEncoding="));
		if (i != INVALID_INDEX)
		{
			i += 18;
			if (url->StartsWithICase(i + 18, UTF8STRC("UTF-8")))
			{
				utf8mb4 = true;
			}
		}
		Optional<DB::DBTool> db = Net::MySQLTCPClient::CreateDBTool(clif, nullptr, host, port, database, userName, pwd, log, utf8mb4, LOGPREFIX);
		host->Release();
		OPTSTR_DEL(database);
		return db;
	}

	return nullptr;
}

Bool DB::JavaDBUtil::ToJavaEntity(NN<Text::StringBuilderUTF8> sb, Optional<Text::String> schemaName, NN<Text::String> tableName, Optional<Text::String> databaseName, NN<DB::ReadingDB> db)
{
	Data::StringMapNative<Bool> importMap;
	Text::StringBuilderUTF8 sbCode;
	Text::StringBuilderUTF8 sbConstrHdr;
	Text::StringBuilderUTF8 sbConstrItem;
	Text::StringBuilderUTF8 sbGetterSetter;
	Text::StringBuilderUTF8 sbEquals;
	Text::StringBuilderUTF8 sbHashCode;
	Text::StringBuilderUTF8 sbFieldOrder;
	importMap.Put(CSTR("jakarta.persistence.Entity"), true);
	importMap.Put(CSTR("jakarta.persistence.Table"), true);

	sbCode.AppendC(UTF8STRC("@Entity\r\n"));
	sbCode.AppendC(UTF8STRC("@Table(name="));
	Text::JSText::ToJSTextDQuote(sbCode, tableName->ToCString());
	NN<Text::String> s;
	if (schemaName.SetTo(s) && s->leng > 0)
	{
		sbCode.AppendC(UTF8STRC(", schema="));
		Text::JSText::ToJSTextDQuote(sbCode, s->ToCString());
	}
	if (databaseName.SetTo(s) && s->leng > 0)
	{
		sbCode.AppendC(UTF8STRC(", catalog="));
		Text::JSText::ToJSTextDQuote(sbCode, s->ToCString());
	}
	sbCode.AppendC(UTF8STRC(")\r\n"));
	sbCode.AppendC(UTF8STRC("public class "));
	NN<Text::String> clsName;
	if (Text::StrHasUpperCase(tableName->v))
	{
		clsName = Text::String::New(tableName->v, tableName->leng);
		Text::StrToLowerC(clsName->v, clsName->v, clsName->leng);
	}
	else
	{
		clsName = tableName->Clone();
	}
	Text::JavaText::ToJavaName(sbCode, clsName->v, true);
	sbCode.AppendC(UTF8STRC("\r\n"));

	sbConstrHdr.AppendC(UTF8STRC("\r\n"));
	sbConstrHdr.AppendC(UTF8STRC("\tpublic "));
	Text::JavaText::ToJavaName(sbConstrHdr, clsName->v, true);
	sbConstrHdr.AppendC(UTF8STRC("() {\r\n"));
	sbConstrHdr.AppendC(UTF8STRC("\t}\r\n"));
	sbConstrHdr.AppendC(UTF8STRC("\r\n"));
	sbConstrHdr.AppendC(UTF8STRC("\tpublic "));
	Text::JavaText::ToJavaName(sbConstrHdr, clsName->v, true);
	sbConstrHdr.AppendUTF8Char('(');

	sbEquals.AppendC(UTF8STRC("\r\n"));
	sbEquals.AppendC(UTF8STRC("\t@Override\r\n"));
	sbEquals.AppendC(UTF8STRC("\tpublic boolean equals(Object o) {\r\n"));
	sbEquals.AppendC(UTF8STRC("\t\tif (o == this)\r\n"));
	sbEquals.AppendC(UTF8STRC("\t\t\treturn true;\r\n"));
	sbEquals.AppendC(UTF8STRC("\t\tif (!(o instanceof "));
	Text::JavaText::ToJavaName(sbEquals, clsName->v, true);
	sbEquals.AppendC(UTF8STRC(")) {\r\n"));
	sbEquals.AppendC(UTF8STRC("\t\t\treturn false;\r\n"));
	sbEquals.AppendC(UTF8STRC("\t\t}\r\n"));
	sbEquals.AppendC(UTF8STRC("\t\t"));
	Text::JavaText::ToJavaName(sbEquals, clsName->v, true);
	sbEquals.AppendUTF8Char(' ');
	Text::JavaText::ToJavaName(sbEquals, clsName->v, false);
	sbEquals.AppendC(UTF8STRC(" = ("));
	Text::JavaText::ToJavaName(sbEquals, clsName->v, true);
	sbEquals.AppendC(UTF8STRC(") o;\r\n"));
	sbEquals.AppendC(UTF8STRC("\t\treturn "));

	sbHashCode.AppendC(UTF8STRC("\r\n"));
	sbHashCode.AppendC(UTF8STRC("\t@Override\r\n"));
	sbHashCode.AppendC(UTF8STRC("\tpublic int hashCode() {\r\n"));
	sbHashCode.AppendC(UTF8STRC("\t\treturn Objects.hash("));

	sbFieldOrder.AppendC(UTF8STRC("\r\n"));
	sbFieldOrder.AppendC(UTF8STRC("\t@Override\r\n"));
	sbFieldOrder.AppendC(UTF8STRC("\tpublic String toString() {\r\n"));
	sbFieldOrder.AppendC(UTF8STRC("\t\treturn DataTools.toObjectString(this);\r\n"));
	sbFieldOrder.AppendC(UTF8STRC("\t}\r\n"));
	sbFieldOrder.AppendC(UTF8STRC("\r\n"));
	sbFieldOrder.AppendC(UTF8STRC("\tpublic static String[] getFieldOrder() {\r\n"));
	sbFieldOrder.AppendC(UTF8STRC("\t\treturn new String[] {\r\n"));

	sbCode.AppendC(UTF8STRC("{\r\n"));
	NN<DB::TableDef> tableDef;
	NN<Text::String> colName;
	if (db->GetTableDef(OPTSTR_CSTR(schemaName), tableName->ToCString()).SetTo(tableDef))
	{
		NN<DB::ColDef> colDef;
		Data::ArrayIterator<NN<DB::ColDef>> it = tableDef->ColIterator();
		while (it.HasNext())
		{
			colDef = it.Next();
			colName = AppendFieldAnno(sbCode, colDef, importMap);
			AppendFieldDef(sbCode, colDef, colName, importMap);
			AppendConstrHdr(sbConstrHdr, colDef, colName, !it.HasNext());
			AppendConstrItem(sbConstrItem, colName);
			AppendGetterSetter(sbGetterSetter, colDef, colName);
			AppendEqualsItem(sbEquals, colDef, colName, clsName, !it.HasNext());
			AppendHashCodeItem(sbHashCode, colName, !it.HasNext());
			AppendFieldOrderItem(sbFieldOrder, colName, !it.HasNext());
			colName->Release();
		}
		tableDef.Delete();
	}
	else
	{
		NN<DB::DBReader> r;
		if (db->QueryTableData(OPTSTR_CSTR(schemaName), tableName->ToCString(), nullptr, 0, 0, nullptr, nullptr).SetTo(r))
		{
			DB::ColDef colDef(CSTR(""));
			UIntOS j = 0;
			UIntOS k = r->ColCount();
			while (j < k)
			{
				if (r->GetColDef(j, colDef))
				{
					colName = AppendFieldAnno(sbCode, colDef, importMap);
					AppendFieldDef(sbCode, colDef, colName, importMap);
					AppendConstrHdr(sbConstrHdr, colDef, colName, j + 1 == k);
					AppendConstrItem(sbConstrItem, colName);
					AppendGetterSetter(sbGetterSetter, colDef, colName);
					AppendEqualsItem(sbEquals, colDef, colName, clsName, j + 1 == k);
					AppendHashCodeItem(sbHashCode, colName, j + 1 == k);
					AppendFieldOrderItem(sbFieldOrder, colName, j + 1 == k);
					colName->Release();
				}
				j++;
			}
			db->CloseReader(r);
		}
	}

	sbConstrHdr.AppendC(UTF8STRC(") {\r\n"));
	sbConstrItem.AppendC(UTF8STRC("\t}\r\n"));
	sbEquals.AppendC(UTF8STRC(";\r\n"));
	sbEquals.AppendC(UTF8STRC("\t}\r\n"));
	sbHashCode.AppendC(UTF8STRC(");\r\n"));
	sbHashCode.AppendC(UTF8STRC("\t}\r\n"));
	sbFieldOrder.AppendC(UTF8STRC("\t\t};\r\n"));
	sbFieldOrder.AppendC(UTF8STRC("\t}\r\n"));
	importMap.Put(CSTR("org.sswr.util.data.DataTools"), true);
	importMap.Put(CSTR("java.util.Objects"), true);

	UIntOS i = 0;
	UIntOS j = importMap.GetCount();
	while (i < j)
	{
		sb->AppendC(UTF8STRC("import "));
		sb->AppendOpt(importMap.GetKey(i));
		sb->AppendC(UTF8STRC(";\r\n"));
		i++;
	}
	sb->AllocLeng(sbCode.GetLength() + sbConstrHdr.GetLength() + sbConstrItem.GetLength() + sbGetterSetter.GetLength() + sbEquals.GetLength() + sbHashCode.GetLength() + sbFieldOrder.GetLength() + 2);
	sb->AppendC(UTF8STRC("\r\n"));
	sb->Append(sbCode.ToCString());
	sb->Append(sbConstrHdr.ToCString());
	sb->Append(sbConstrItem.ToCString());
	sb->Append(sbGetterSetter.ToCString());
	sb->Append(sbEquals.ToCString());
	sb->Append(sbHashCode.ToCString());
	sb->Append(sbFieldOrder.ToCString());
	sb->AppendC(UTF8STRC("}\r\n"));
	clsName->Release();
	return true;
}
