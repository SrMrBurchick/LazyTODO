#pragma once
#include <string>
#include <vector>
#include "App/Base/Project.h"
#include "App/Base/Task.h"
#include "App/Base/Entity.h"
#include <variant>

struct DatabaseConnectionParams {
public:
	std::string Path;
};

class IDatabase {
public:
	virtual ~IDatabase() {}
	virtual bool Connect(const DatabaseConnectionParams& Params) = 0;
	virtual void Disconnect() = 0;

	/** App */
	virtual Project GetProject(int Id) const = 0;
	virtual std::vector<Project> GetProjects() const = 0;
	virtual std::vector<Task> GetTasks(int ProjectId) const = 0;
	virtual Task GetTask(int Id, int ProjectId = -1) const = 0;
	virtual std::vector<SubTask> GetSubTasks(int ParentTaskId) const = 0;
	virtual SubTask GetSubTask(int Id, int ParentTaskId) const = 0;
	virtual std::vector<Task> GetStandaloneTasks() const = 0;

	virtual bool Update(const Entity& InEntity) = 0;
	virtual bool Add(const Entity& InEntity) = 0;
	virtual bool Delete(const Entity& InEntity) = 0;

	/** ~App */
};
