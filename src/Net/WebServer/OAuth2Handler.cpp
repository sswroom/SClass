#include "Stdafx.h"
#include "Net/WebServer/OAuth2Handler.h"

Bool __stdcall Net::WebServer::OAuth2Handler::AuthHandler(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringZ subReq, NN<WebServiceHandler> me)
{
	return false;
}

Bool __stdcall Net::WebServer::OAuth2Handler::TokenHandler(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringZ subReq, NN<WebServiceHandler> me)
{
	return false;
}

Bool __stdcall Net::WebServer::OAuth2Handler::UserInfoHandler(NN<Net::WebServer::WebRequest> req, NN<Net::WebServer::WebResponse> resp, Text::CStringZ subReq, NN<WebServiceHandler> me)
{
	return false;
}

Net::WebServer::OAuth2Handler::OAuth2Handler(Text::CStringNZ authPath, Text::CStringNZ tokenPath, Text::CStringNZ userinfoPath)
{
	this->AddService(authPath, Net::WebUtil::RequestMethod::HTTP_POST, AuthHandler);
	this->AddService(tokenPath, Net::WebUtil::RequestMethod::HTTP_POST, TokenHandler);
	this->AddService(userinfoPath, Net::WebUtil::RequestMethod::HTTP_POST, UserInfoHandler);
}

Net::WebServer::OAuth2Handler::~OAuth2Handler()
{
}
