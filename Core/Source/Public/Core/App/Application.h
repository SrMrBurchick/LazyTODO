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
    TResult<void> AddProject(CProject& Project);
    TResult<void> AddTask(CTask& Task);
    TResult<void> AddSubTask(CSubTask& SubTask);
	TResult<void> Delete(SEntityRef& Ref);

protected:
	virtual TResult<void> InitializePlatform() = 0;

protected:
	CWorkspace Workspace;
	CConnectionsManager ConnectionsManager;
	CDatabaseManager DatabaseManager;
	CConfig Config;
};
