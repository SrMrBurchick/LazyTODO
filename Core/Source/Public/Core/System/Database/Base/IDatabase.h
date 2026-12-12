#pragma once

#include <vector>
#include "Core/Domain/Project.h"
#include "Core/Domain/Task.h"
#include "Core/Domain/Base/Entity.h"
#include "Core/System/Database/Types.h"
#include "Core/System/Connection/Types.h"

class IDatabase {
public:
	virtual ~IDatabase() {}
	virtual TResult<void> Connect(const SDatabaseConnectionParams& Params) = 0;
	virtual bool IsConnectedTo(const SDatabaseConnectionParams& Params) const = 0;
	virtual TResult<void> Disconnect() = 0;

	/** App */
	virtual CProject GetProject(int Id) const = 0;
	virtual std::vector<CProject> GetProjects() const = 0;
	virtual std::vector<CTask> GetTasks(int ProjectId) const = 0;
	virtual CTask GetTask(int Id, int ProjectId = -1) const = 0;
	virtual std::vector<CSubTask> GetSubTasks(int ParentTaskId) const = 0;
	virtual CSubTask GetSubTask(int Id, int ParentTaskId) const = 0;
	virtual std::vector<CTask> GetStandaloneTasks() const = 0;

	virtual TResult<void> Update(const CEntity& InEntity) = 0;
	virtual TResult<int64_t> Add(const CEntity& InEntity) = 0;
	virtual TResult<void> Delete(const SEntityRef& InEntity) = 0;
	virtual EDatabaseType GetType() const = 0;
	virtual TResult<void> Move(const SEntityRef& EntityRef, const int NewId) = 0;
	/** ~App */
};
