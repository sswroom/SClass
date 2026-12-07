#include "Stdafx.h"
#include "SSWR/OrganWeb/OrganWebMainController.h"

SSWR::OrganWeb::OrganWebMainController::OrganWebMainController(NN<Net::WebServer::MemoryWebSessionManager> sessMgr, NN<OrganWebEnv> env, UInt32 scnSize) : OrganWebController(sessMgr, env, scnSize)
{
}

SSWR::OrganWeb::OrganWebMainController::~OrganWebMainController()
{
}
