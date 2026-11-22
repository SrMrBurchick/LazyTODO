#pragma once
#include <string>
#include <vector>
#include "App/Base/Project.h"
#include "App/Base/Task.h"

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
	virtual std::vector<Project> GetProjects() = 0;
	virtual std::vector<Task> GetStandaloneTasks() = 0;
	/** ~App */


};
