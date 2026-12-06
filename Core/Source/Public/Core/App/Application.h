#pragma once

#include "Core/Domain/Workpace.h"
#include "Core/System/Connection/ConnectionsManager.h"
#include "Core/System/Config.h"
#include "Core/System/Error.h"
#include "Core/System/Database/DatabaseManager.h"

class CApplication {
public:
	CApplication();
	virtual ~CApplication();

	TResult<void> Initialize();

protected:
	virtual TResult<void> InitializePlatform() = 0;

protected:
	CWorkspace Workspace;
	CConnectionsManager ConnectionsManager;
	CDatabaseManager DatabaseManager;
	CConfig Config;
};
