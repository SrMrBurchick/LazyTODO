#pragma once

#include "Core/Domain/Workspace.h"
#include "Core/System/Connection/ConnectionsManager.h"
#include "Core/System/Config.h"
#include "Core/System/Error.h"
#include "Core/System/Database/DatabaseManager.h"
#include "Core/Components/SavingComponent.h"
#include "Core/System/Serialization/WorkspaceSerializer.h"

class CApplication {
public:
	CApplication();
	virtual ~CApplication();

	TResult<void> Initialize();

	/** Workspace Interface */
	TResult<void> AddProject(CProject& Project);
	TResult<void> AddTask(CTask& Task);
	TResult<void> AddSubTask(CSubTask& SubTask);
	TResult<void> AddEntity(CEntity* Entity);
	TResult<void> Delete(const SEntityRef& Ref);
	TResult<void> MoveTask(const int TaskId, const int ProjectId);
	TResult<void> MoveSubTask(const int SubTaskId, const int ParentTaskId);

	TResult<void> LoadActiveConnectionWorkspace();
	TResult<void> CheckHealth();

	TResult<void> ExportWorkspace(const char* Path);
	TResult<void> ExportWorkspaceProjects(const char* Path, std::vector<int> Projects);
	TResult<void> ExportEntity(const SEntityRef& Ref, const char* Path);
	TResult<void> ImportWorkspace(CWorkspace& Workspace, const char* Path);

	/** ~Workspace Interface */

	/** Connection Interface */
	TResult<void> AddConnection(const SConnection& NewConnection);
	TResult<void> Connect(const SConnection& NewConnection);
	/** ~Connection Interface */

	TResult<void> Save();

protected:
	virtual TResult<void> InitializePlatform() = 0;

protected:
	CWorkspace Workspace;
	CConnectionsManager ConnectionsManager;
	CDatabaseManager DatabaseManager;
	CConfig Config;
	CSavingComponent SavingComponent;
	std::shared_ptr<CWorkspaceSerializer> WorkspaceSerializer;
};
