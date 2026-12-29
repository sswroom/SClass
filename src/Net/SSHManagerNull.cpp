#include "Stdafx.h"
#include "Net/SSHManager.h"

Net::SSHManager::SSHManager(NN<Net::SocketFactory> sockf)
{
	this->sockf = sockf;
	this->error = 1;
}

Net::SSHManager::~SSHManager()
{
}

Bool Net::SSHManager::IsError() const
{
	return true;
}

Optional<Net::SSHClient> Net::SSHManager::CreateClient(Text::CStringNZ host, UInt16 port, Text::CStringNZ userName, Text::CStringNZ password)
{
	return nullptr;
}

Optional<Net::SSHConn> Net::SSHManager::CreateConn(Text::CStringNZ host, UInt16 port, Data::Duration timeout)
{
	return nullptr;
}

Text::CStringZ Net::SSHManager::ErrorGetName(Int32 errorCode)
{
	switch (errorCode)
	{
	case 0:
		return CSTR("Success");
	default:
		return CSTR("Unknown");
	}
}
