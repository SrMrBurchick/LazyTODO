#pragma once
#include <string>
#include <vector>
#include "App/Base/SubTask.h"

class Task {
public:
	Task();
	~Task();

private:
	int Id = -1;
	int ProjectId = -1;
	std::string Name;
	std::string Description;

	std::vector<SubTask> SubTasks;
};
