#include "Stdafx.h"
#include "MyMemory.h"
#include "DB/DBReader.h"
#include "DB/DBTool.h"
#include "DB/SQLBuilder.h"
#include "Math/GeoJSONWriter.h"
#include "Math/Geometry/Point.h"
#include "Math/Geometry/Polygon.h"
#include "Net/WebServer/RESTfulHandler.h"
#include "Text/JSONBuilder.h"

void Net::WebServer::RESTfulHandler::BuildJSON(NN<Text::JSONBuilder> json, NN<DB::DBRow> row)
{
	Text::StringBuilderUTF8 sb;
	NN<DB::ColDef> col;
	Data::Timestamp ts;
	UTF8Char sbuff[64];
	UnsafeArray<UTF8Char> sptr;
	DB::DBRow::DataType dtype;
	NN<Math::Geometry::Vector2D> vec;
	NN<DB::TableDef> table = row->GetTableDef();
	Data::ArrayIterator<NN<DB::ColDef>> it = table->ColIterator();
	while (it.HasNext())
	{
		col = it.Next();
		dtype = row->GetFieldDataType(col->GetColName()->ToCString());
		sb.ClearStr();
		row->AppendVarNameForm(sb, col->GetColName()->v);
		switch (dtype)
		{
		case DB::DBRow::DT_STRING:
			json->ObjectAddStrOpt(sb.ToCString(), row->GetValueStr(col->GetColName()->ToCString()));
			break;
		case DB::DBRow::DT_DOUBLE:
			json->ObjectAddFloat64(sb.ToCString(), row->GetValueDouble(col->GetColName()->ToCString()));
			break;
		case DB::DBRow::DT_INT64:
			json->ObjectAddInt64(sb.ToCString(), row->GetValueInt64(col->GetColName()->ToCString()));
			break;
		case DB::DBRow::DT_DATETIME:
			ts = row->GetValueDate(col->GetColName()->ToCString());
			if (!ts.IsNull())
			{
				sptr = ts.ToString(sbuff, "yyyy-MM-ddTHH:mm:ss.fffzzzz");
				json->ObjectAddStr(sb.ToCString(), CSTRZP(sbuff, sptr));
			}
			else
			{
				json->ObjectAddStrOpt(sb.ToCString(), nullptr);
			}
			break;
		case DB::DBRow::DT_VECTOR:
			if (row->GetValueVector(col->GetColName()->ToCString()).SetTo(vec))
				this->AppendVector(json, sb.ToCString(), vec);
			else
				json->ObjectAddNull(sb.ToCString());
			break;
		case DB::DBRow::DT_BINARY:
		case DB::DBRow::DT_UNKNOWN:
			json->ObjectAddStr(sb.ToCString(), CSTR("?"));
			break;
		}
	}
}

void Net::WebServer::RESTfulHandler::AppendVector(NN<Text::JSONBuilder> json, Text::CStringNN name, NN<Math::Geometry::Vector2D> vec)
{
	Math::GeoJSONWriter writer;
	json->ObjectBeginObject(name);
	if (!writer.ToGeometry(json, vec))
	{
		json->ObjectAddStr(CSTR("UnsupportedType"), Math::Geometry::Vector2D::VectorTypeGetName(vec->GetVectorType()));
	}
	json->ObjectEnd();
}

Net::WebServer::RESTfulHandler::RESTfulHandler(NN<DB::DBCache> dbCache)
{
	this->dbCache = dbCache;
	this->noLinks = false;
}

Net::WebServer::RESTfulHandler::~RESTfulHandler()
{
}

Bool Net::WebServer::RESTfulHandler::ProcessRequest(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringNN subReq)
{
	UTF8Char sbuff[256];
	UnsafeArray<UTF8Char> sptr;
	if (this->DoRequest(req, resp, subReq))
	{
		return true;
	}

	if (req->GetReqMethod() == Net::WebUtil::RequestMethod::HTTP_GET)
	{
		subReq = subReq.Substring(1);
		UIntOS i = subReq.IndexOf('/');
		if (i != INVALID_INDEX)
		{
			NN<DB::DBRow> row;
			NN<Text::String> tableName;
			Int64 ikey;
			if (!Text::StrToInt64(&subReq.v[1 + i], ikey))
			{
				resp->ResponseError(req, Net::WebStatus::SC_NOT_FOUND);
				return true;
			}
			tableName = Text::String::New(subReq.v, (UIntOS)i);
			if (!this->dbCache->GetTableItem(tableName->ToCString(), ikey).SetTo(row))
			{
				tableName->Release();
				resp->SetStatusCode(Net::WebStatus::SC_NOT_FOUND);
				this->AddResponseHeaders(req, resp);
				resp->AddCacheControl(0);
				resp->AddContentLength(0);
				return true;
			}
			tableName->Release();

			Text::StringBuilderUTF8 sbURI;
			Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
			this->BuildJSON(json, row);
			if (!this->noLinks)
			{
				sbURI.ClearStr();
				req->GetRequestURLBase(sbURI);
				sptr = req->GetRequestPath(sbuff, sizeof(sbuff));
				sbURI.AppendP(sbuff, sptr);
				json.ObjectBeginObject(CSTR("_links"));
				json.ObjectBeginObject(CSTR("self"));
				json.ObjectAddStr(CSTR("href"), sbURI.ToCString());
				json.ObjectEnd();
				json.ObjectEnd();
			}
			json.ObjectEnd();
			this->dbCache->FreeTableItem(row);
			this->ResponseJSONStr(req, resp, 0, json.Build());
			return true;
		}
		else
		{
			if (!this->dbCache->IsTableExist(subReq))
			{
				resp->SetStatusCode(Net::WebStatus::SC_NOT_FOUND);
				this->AddResponseHeaders(req, resp);
				resp->AddCacheControl(0);
				resp->AddContentLength(0);
				return true;
			}
			else
			{
				Text::StringBuilderUTF8 sbURI;
				Text::StringBuilderUTF8 sb;
				NN<DB::PageRequest> page = ParsePageReq(req);
				Text::JSONBuilder json(Text::JSONBuilder::OT_OBJECT);
				Data::ArrayListNN<DB::DBRow> rows;
				NN<DB::DBRow> row;
				Int64 ikey;
				this->dbCache->QueryTableData(rows, subReq, page);
				json.ObjectBeginObject(CSTR("_embedded"));
				json.ObjectBeginArray(subReq);
				Data::ArrayIterator<NN<DB::DBRow>> it = rows.Iterator();
				while (it.HasNext())
				{
					row = it.Next();
					json.ArrayBeginObject();
					this->BuildJSON(json, row);
					if (!this->noLinks && row->GetSinglePKI64(ikey))
					{
						sbURI.ClearStr();
						req->GetRequestURLBase(sbURI);
						sptr = req->GetRequestPath(sbuff, sizeof(sbuff));
						sbURI.AppendP(sbuff, sptr);
						if (!sbURI.EndsWith('/'))
						{
							sbURI.AppendUTF8Char('/');
						}
						sbURI.AppendI64(ikey);
						json.ObjectBeginObject(CSTR("_links"));
						json.ObjectBeginObject(CSTR("self"));
						json.ObjectAddStr(CSTR("href"), sbURI.ToCString());
						json.ObjectEnd();
						json.ObjectEnd();
					}
					json.ObjectEnd();
				}
				this->dbCache->FreeTableData(rows);
				json.ArrayEnd();
				json.ObjectEnd();

				IntOS cnt = this->dbCache->GetRowCount(subReq);
				if (cnt < 0)
				{
					cnt = 0;
				}
				UIntOS pageCnt = (UIntOS)cnt / page->GetPageSize();
				if (pageCnt * page->GetPageSize() < (UIntOS)cnt)
				{
					pageCnt++;
				}

				if (!this->noLinks)
				{
					sptr = req->GetRequestPath(sbuff, sizeof(sbuff));
					json.ObjectBeginObject(CSTR("_links"));
					sbURI.ClearStr();
					req->GetRequestURLBase(sbURI);
					sbURI.AppendP(sbuff, sptr);
					sbURI.AppendC(UTF8STRC("?page=0&size="));
					sbURI.AppendUIntOS(page->GetPageSize());
					json.ObjectBeginObject(CSTR("first"));
					json.ObjectAddStr(CSTR("href"), sbURI.ToCString());
					json.ObjectEnd();
					sbURI.ClearStr();
					req->GetRequestURLBase(sbURI);
					sbURI.Append(req->GetRequestURI());
					json.ObjectBeginObject(CSTR("self"));
					json.ObjectAddStr(CSTR("href"), sbURI.ToCString());
					json.ObjectEnd();
					if (page->GetPageNum() + 1 < pageCnt)
					{
						sbURI.ClearStr();
						req->GetRequestURLBase(sbURI);
						sbURI.AppendP(sbuff, sptr);
						sbURI.AppendC(UTF8STRC("?page="));
						sbURI.AppendUIntOS(page->GetPageNum() + 1);
						sbURI.AppendC(UTF8STRC("&size="));
						sbURI.AppendUIntOS(page->GetPageSize());
						json.ObjectBeginObject(CSTR("next"));
						json.ObjectAddStr(CSTR("href"), sbURI.ToCString());
						json.ObjectEnd();
					}
					sbURI.ClearStr();
					req->GetRequestURLBase(sbURI);
					sbURI.AppendP(sbuff, sptr);
					sbURI.AppendC(UTF8STRC("?page="));
					sbURI.AppendUIntOS(pageCnt - 1);
					sbURI.AppendC(UTF8STRC("&size="));
					sbURI.AppendUIntOS(page->GetPageSize());
					json.ObjectBeginObject(CSTR("last"));
					json.ObjectAddStr(CSTR("href"), sbURI.ToCString());
					json.ObjectEnd();
					json.ObjectEnd();
				}

				json.ObjectBeginObject(CSTR("page"));
				json.ObjectAddUInt64(CSTR("size"), page->GetPageSize());
				json.ObjectAddInt64(CSTR("totalElements"), cnt);
				json.ObjectAddUInt64(CSTR("totalPages"), pageCnt);
				json.ObjectAddUInt64(CSTR("number"), page->GetPageNum());
				json.ObjectEnd();

				json.ObjectEnd();
				page.Delete();
				return this->ResponseJSONStr(req, resp, 0, json.Build());
			}
		}
	}
	else if (req->GetReqMethod() == Net::WebUtil::RequestMethod::HTTP_POST)
	{

	}
	else if (req->GetReqMethod() == Net::WebUtil::RequestMethod::HTTP_PUT)
	{

	}
	else if (req->GetReqMethod() == Net::WebUtil::RequestMethod::HTTP_PATCH)
	{

	}
	else if (req->GetReqMethod() == Net::WebUtil::RequestMethod::HTTP_DELETE)
	{

	}
	else
	{
		return false;
	}
	return false;
}

NN<DB::PageRequest> Net::WebServer::RESTfulHandler::ParsePageReq(NN<Net::WebServer::WebRequest> req)
{
	UInt32 pageNum = 0;
	UInt32 pageSize = 20;
	req->GetQueryValueU32(CSTR("page"), pageNum);
	req->GetQueryValueU32(CSTR("size"), pageSize);
	if (pageSize <= 0)
	{
		pageSize = 20;
	}
	NN<DB::PageRequest> page;
	NEW_CLASSNN(page, DB::PageRequest(pageNum, pageSize));
	NN<Text::String> sort;
	if (req->GetQueryValue(CSTR("sort")).SetTo(sort))
	{
		Text::StringBuilderUTF8 sb;
		sb.Append(sort);
		Text::PString sarr[2];
		UIntOS i;
		UIntOS j;
		Bool desc;
		sarr[1] = sb;
		while (true)
		{
			i = Text::StrSplitP(sarr, 2, sarr[1], Net::WebServer::WebRequest::PARAM_SEPERATOR);
			j = Text::StrIndexOfChar(sarr[0].v, ',');
			desc = false;
			if (j != INVALID_INDEX)
			{
				sarr[0].v[j] = 0;
				desc = Text::StrEqualsICaseC(&sarr[0].v[j + 1], sarr[0].leng - j - 1, UTF8STRC("DESC"));
			}
			page->Sort(sarr[0].ToCString(), desc);
			if (i != 2)
			{
				break;
			}
		}
	}
	return page;
}
